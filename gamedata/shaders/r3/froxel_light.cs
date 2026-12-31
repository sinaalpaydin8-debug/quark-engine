#include "froxel_common.hlsli"

Texture3D<float4> g_Media : register(t0);
Texture3D<float>  g_SunVis : register(t1);
Texture3D<float4> g_SpotAccum : register(t2);
Texture3D<float4> g_History : register(t3);
StructuredBuffer<SFroxelLight> g_Lights : register(t4);

SamplerState g_SmpLinear : register(s0);
RWTexture3D<float4> g_LightOut : register(u0);

[numthreads(8, 8, 4)]
void main(uint3 id : SV_DispatchThreadID)
{
    uint3 dims = uint3(vGridParams.xyz);
    if (any(id >= dims))
        return;

    float4 media = g_Media[id];
    float3 albedo = media.rgb;
    float extinction = media.a;

    float jitter = FroxelIGN(id, vWindAndJitter.w);
    float3 worldPos = FroxelToWorldPos(id, jitter);
    float3 viewDir = normalize(worldPos - vCameraPos.xyz);
    float g = vSunColor.w;

    float3 sunLight = float3(0.0f, 0.0f, 0.0f);
    float3 dynLight = float3(0.0f, 0.0f, 0.0f);

    // 1. Multi-cascade shadowed Sun scattering (god-rays + Oz/Wrenninge dual-octave multi-scattering)
    if (vSunDir.w > 0.5f)
    {
        float sunVis = g_SunVis[id];
        // vSunDir.xyz points from sun toward scene (same direction as photon travel),
        // so forward scatter peaks when viewDir aligns with -vSunDir (looking toward sun)
        float cosTheta = dot(viewDir, -vSunDir.xyz);
        float phase1 = min(PhaseDualHG(cosTheta, g), 2.15f);
        // Second softer scattering octave keeps dense Zone fog & sun shafts rich instead of flat grey
        float phase2 = min(PhaseHG(cosTheta, g * 0.45f), 1.0f);
        float msWeight = vFroxelV2.x * 0.42f;
        float msSunVis = lerp(sunVis, sqrt(saturate(sunVis)), 0.35f);
        float volMult = lerp(1.0f, vFroxelV2.z, 0.5f);
        float sunShaftMod = max(vWindAndJitter.z, 0.5f);
        sunLight = vSunColor.rgb * (sunVis * phase1 * 2.8f + msSunVis * phase2 * msWeight) * (volMult * sunShaftMod);
    }

    // 2. Shadowed spotlights accumulated from the live shadow atlas
    dynLight += g_SpotAccum[id].rgb * 2.1f;

    // 3. Dynamic point lights and unshadowed spotlights (campfires, anomalies, lamps, flashes)
    //    Also injects subtle localized volumetric haze around bright point emitters (campfires/anomalies)
    float localDensityBoost = 0.0f;
    uint numLights = uint(vCascadeAndLights.z);
    [loop]
    for (uint i = 0; i < numLights; ++i)
    {
        SFroxelLight L = g_Lights[i];
        float3 toFroxel = worldPos - L.posRange.xyz;
        float distSq = dot(toFroxel, toFroxel);
        float normDistSq = distSq * L.posRange.w;
        if (normDistSq >= 1.0f)
            continue;

        float dist = sqrt(max(distSq, 1e-4f));
        float3 lightToFroxel = toFroxel / dist;

        float spotAtten = 1.0f;
        if (L.spotParams.z > 0.5f)
        {
            float c = dot(lightToFroxel, L.dirCone.xyz);
            if (c <= L.dirCone.w)
                continue;
            spotAtten = saturate((c - L.dirCone.w) * L.spotParams.x);
            spotAtten *= spotAtten;
        }
        else
        {
            // Campfires / anomalies get localized rising mist/smoke plume density inside their inner core
            float core = saturate(1.0f - normDistSq * 2.5f);
            float plumeNoise = 0.55f + 0.45f * Noise3D(worldPos * 0.65f - float3(0.0f, vAmbientColor.w * 0.9f, 0.0f));
            localDensityBoost += core * core * plumeNoise * 0.0022f;
        }

        float window = saturate(1.0f - normDistSq * normDistSq);
        float distAtten = (window * window) / (1.0f + distSq * 0.45f);
        float phase = (L.spotParams.z > 0.5f)
            ? PhaseSpotDual(viewDir, lightToFroxel, g)
            : (1.0f / (4.0f * FROXEL_PI));

        dynLight += L.colorVol.rgb * (spotAtten * distAtten * phase * L.spotParams.y * 2.0f);
    }

    // 4. Hemisphere / sky / weather-fog equilibrium scattering.
    // Keep shadowed & overcast fog converging toward the weather preset's fog_color (converted cleanly
    // from sRGB-like weather values) instead of attenuating the scene into dark black soot.
    float3 fogLin  = pow(max(vFogColor.rgb, 0.0f), 1.55f);
    float3 hemiLin = pow(max(vHemiColor.rgb, 0.0f), 1.40f);
    float3 ambLin  = pow(max(vAmbientColor.rgb, 0.0f), 1.40f);
    float3 ambientScatter = fogLin * 0.34f + hemiLin * 0.14f + ambLin * 0.08f;
    float3 ambLight = ambientScatter * (1.0f + vFroxelV2.x * 0.14f);

    localDensityBoost *= saturate(vFogColor.w);
    float totalExtinction = extinction + localDensityBoost;

    // Decouple direct sunbeam and 3D dynamic light aerosol scattering from background fog extinction
    // so clear skies stay haze-free while god-rays and flashlight/campfire beams remain visible.
    float camDist = length(worldPos - vCameraPos.xyz);
    float sunNearFade = smoothstep(0.6f, 4.5f, camDist);
    float sunHeightFade = clamp(exp(-max(worldPos.y - (vCameraPos.y - 1.6f), -4.0f) * 0.025f), 0.35f, 1.15f);
    float sunBeamExt = max(totalExtinction, 0.0034f * vFogColor.w * sunHeightFade * sunNearFade);

    float dynNearFade = smoothstep(0.35f, 2.2f, camDist);
    float dynBeamExt = max(totalExtinction, 0.0042f * vFogColor.w * dynNearFade);

    float3 inScatter = (ambLight * totalExtinction + sunLight * sunBeamExt + dynLight * dynBeamExt) * albedo;
    float4 currentVal = float4(inScatter, totalExtinction);
    if (any(isnan(currentVal)) || any(isinf(currentVal)))
        currentVal = float4(0.0f, 0.0f, 0.0f, 0.0f);
    currentVal = clamp(currentVal, float4(0.0f, 0.0f, 0.0f, 0.0f), float4(64.0f, 64.0f, 64.0f, 8.0f));

    // 5. Temporal reprojection using unjittered froxel center to stabilize jittered shadow & noise samples
    float temporalBlend = vInvGridParams.w;
    if (temporalBlend > 0.001f)
    {
        float3 unjitteredWorld = FroxelToWorldPos(id, 0.5f);
        float4 prevClip = mul(float4(unjitteredWorld, 1.0f), mPrevViewProj);
        if (prevClip.w > 0.05f)
        {
            float2 prevNdc = prevClip.xy / prevClip.w;
            float2 prevUv = float2(prevNdc.x * 0.5f + 0.5f, 0.5f - prevNdc.y * 0.5f);
            float prevSlice = LinearDepthToSlice(prevClip.w);

            if (all(prevUv > 0.0f) && all(prevUv < 1.0f) && prevSlice > 0.0f && prevSlice < 1.0f)
            {
                float4 history = g_History.SampleLevel(g_SmpLinear, float3(prevUv, prevSlice), 0.0f);
                if (!any(isnan(history)) && !any(isinf(history)))
                {
                    history = clamp(history, float4(0.0f, 0.0f, 0.0f, 0.0f), float4(64.0f, 64.0f, 64.0f, 8.0f));
                    // Reduce history weight slightly near edges and on sharp brightness changes to avoid ghosting
                    float2 edgeDist = min(prevUv, 1.0f - prevUv);
                    float edgeWeight = saturate(min(edgeDist.x, edgeDist.y) * 16.0f);
                    float blend = temporalBlend * edgeWeight;
                    currentVal = lerp(currentVal, history, blend);
                }
            }
        }
    }

    g_LightOut[id] = clamp(currentVal, float4(0.0f, 0.0f, 0.0f, 0.0f), float4(64.0f, 64.0f, 64.0f, 8.0f));
}
