#include "stdafx.h"

#include "../../xrEngine/render.h"
#include "../../xrEngine/Fmesh.h"
#include "FBasicVisual.h"
#include "ParticleEffect.h"

// pip SVP geometry cull, rejects items outside the SVP frustum before the draw, armed only
// between svp_cull_begin/end around the SVP gbuffer pass
static CFrustum s_svp_cull_frustum;
static bool s_svp_cull_on = false;    // frustum armed for this SVP gbuffer pass
static bool s_svp_cull_world = false; // also reject world geometry, grass culling can arm the frustum alone

// svp stats overlay counters, mirror the r__dsgraph_render extern style
extern int ps_r__svp_stats;
extern u32 svp_stats_cull_reject_ident;
extern u32 svp_ledger_cull_reject;
extern u32 svp_ledger_cull_reject_ident;

void CDSGraphManager::svp_cull_begin(Fmatrix& full_xform, bool cull_world)
{
	s_svp_cull_frustum.CreateFromMatrix(full_xform, FRUSTUM_P_LRTB + FRUSTUM_P_FAR);
	s_svp_cull_on = true;
	s_svp_cull_world = cull_world;
}

void CDSGraphManager::svp_cull_end()
{
	s_svp_cull_on = false;
	s_svp_cull_world = false;
}

bool CDSGraphManager::svp_cull_active()
{
	return s_svp_cull_on;
}

bool CDSGraphManager::svp_cull_reject(dxRender_Visual* V, Fmatrix* M)
{
	if (!s_svp_cull_on || !s_svp_cull_world || !V)
		return false;
	// dynamic vis spheres are rest-pose baked and drop animated parts; only world statics
	// and particle effects (MT_PARTICLE_EFFECT) cull safely. Sorted lists tag world statics
	// with &Fidentity. Note that flRT_XFORM particle effects store vis.sphere in local space
	// (transformed by M), whereas non-xformed particle effects store vis.sphere in world space.
	if (M && M != &Fidentity && V->Type != MT_PARTICLE_EFFECT)
		return false;
	Fvector wc;
	float wr;
	if (V->Type == MT_PARTICLE_EFFECT && M && M != &Fidentity)
	{
		const auto* pe = static_cast<const PS::CParticleEffect*>(V);
		if (pe->m_RT_Flags.is(PS::CParticleEffect::flRT_XFORM))
		{
			M->transform_tiny(wc, V->vis.sphere.P);
			const float maxScaleSq = _max(M->i.square_magnitude(), _max(M->j.square_magnitude(), M->k.square_magnitude()));
			wr = V->vis.sphere.R * (maxScaleSq > EPS_S ? _sqrt(maxScaleSq) : 1.0f);
		}
		else
		{
			wc.set(V->vis.sphere.P);
			wr = V->vis.sphere.R;
		}
	}
	else
	{
		// world static (or world-space particle): vis.sphere is already in world space
		wc.set(V->vis.sphere.P);
		wr = V->vis.sphere.R;
	}
	if (!_valid(wc) || !_valid(wr) || wr <= 0.f)
		return false;
	const bool reject = !s_svp_cull_frustum.testSphere_dirty(wc, wr);
	// count the identity-matrix rejects distinctly, the ledger proof the sorted cull now fires
	if (reject && M == &Fidentity && ps_r__svp_stats)
		++svp_stats_cull_reject_ident;
	if (reject)
	{
		if (!svp_ledger_cull_reject) svp_ledger_cull_reject = 1; // any world-static cone reject
		if (M == &Fidentity && !svp_ledger_cull_reject_ident) svp_ledger_cull_reject_ident = 1;
	}
	return reject;
}
