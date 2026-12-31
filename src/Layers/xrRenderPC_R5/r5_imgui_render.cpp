#include "stdafx.h"
#include "r5_imgui_render.h"
#include "../xrRender/xrRender_console.h"
#include "../xrRenderDX12/dx12_device.h"
#include "../xrRenderDX12/dx12_allocator.h"
#include "../xrRenderDX12/dx12_backend.h"

#include <d3dcompiler.h>
#include <backends/imgui_impl_dx12.h>
#include <algorithm>
#include <cstring>

using Microsoft::WRL::ComPtr;

extern float ps_r4_hdr10_whitepoint_nits;
extern float ps_r4_hdr10_ui_nits;
extern float ps_r4_hdr10_ui_saturation;
extern int   ps_r4_hdr10_colorspace;

namespace
{
	const char* kImGuiHdr10VsSource = R"HLSL(
cbuffer ImGuiVertexCB : register(b0)
{
	float4x4 ProjectionMatrix;
};

struct VS_INPUT
{
	float2 pos : POSITION;
	float4 col : COLOR0;
	float2 uv  : TEXCOORD0;
};

struct PS_INPUT
{
	float4 pos : SV_POSITION;
	float4 col : COLOR0;
	float2 uv  : TEXCOORD0;
};

PS_INPUT main(VS_INPUT input)
{
	PS_INPUT output;
	output.pos = mul(ProjectionMatrix, float4(input.pos.xy, 0.0f, 1.0f));
	output.col = input.col;
	output.uv  = input.uv;
	return output;
}
)HLSL";

	const char* kImGuiHdr10PsSource = R"HLSL(
cbuffer ImGuiHdr10CB : register(b1)
{
	float4 gHdr10P1; // x=paperWhiteNits, y=uiNitsScalar (uiNits/paperWhite), z=1, w=0
	float4 gHdr10P2; // x=colorspace (0=709,1=P3,2=2020), y=0, z=uiSaturation+1, w=0
};

struct PS_INPUT
{
	float4 pos : SV_POSITION;
	float4 col : COLOR0;
	float2 uv  : TEXCOORD0;
};

SamplerState sampler0 : register(s0);
Texture2D    texture0 : register(t0);

float3 UiHdr10Convert(float3 col, float alpha)
{
	col = max(0.0f, col);
	col = (col > 0.0f) ? pow(max(col, 1e-6f), 2.2f) : 0.0f;

	float sat = lerp(gHdr10P2.z, 1.0f, alpha);
	float luma = dot(col, float3(0.2126390f, 0.7151687f, 0.0721923f));
	col = lerp(luma.xxx, col, sat);

	static const float3x3 kRec709ToP3 = {
		{ 0.82246197f, 0.17753803f, 0.00000000f },
		{ 0.03319420f, 0.96680580f, 0.00000000f },
		{ 0.01708263f, 0.07239744f, 0.91051993f }
	};
	static const float3x3 kRec709To2020 = {
		{ 0.62740390f, 0.32928304f, 0.04331307f },
		{ 0.06909729f, 0.91954040f, 0.01136232f },
		{ 0.01639144f, 0.08801331f, 0.89559525f }
	};
	static const float3x3 kP3To2020 = {
		{ 0.75383303f, 0.19859737f, 0.04756960f },
		{ 0.04574385f, 0.94177722f, 0.01247893f },
		{ -0.00121034f, 0.01760172f, 0.98360862f }
	};

	if (gHdr10P2.x == 1.0f)
		col = mul(kP3To2020, saturate(mul(kRec709ToP3, col)));
	else if (gHdr10P2.x == 2.0f)
		col = saturate(mul(kRec709To2020, col));
	else
		col = mul(kRec709To2020, saturate(col));

	float3 norm = max(0.0f, gHdr10P1.x * gHdr10P1.y * col / 10000.0f);
	static const float m1 = 2610.0f / 4096.0f / 4.0f;
	static const float m2 = 2523.0f / 4096.0f * 128.0f;
	static const float c1 = 3424.0f / 4096.0f;
	static const float c2 = 2413.0f / 4096.0f * 32.0f;
	static const float c3 = 2392.0f / 4096.0f * 32.0f;
	float3 cp = (norm > 0.0f) ? pow(max(norm, 1e-10f), m1) : 0.0f;
	return (norm > 0.0f) ? pow(max((c1 + c2 * cp) / (1.0f + c3 * cp), 1e-6f), m2) : 0.0f;
}

float4 main(PS_INPUT input) : SV_Target
{
	float4 out_col = input.col * texture0.Sample(sampler0, input.uv);
	out_col.rgb = UiHdr10Convert(out_col.rgb, out_col.a);
	return out_col;
}
)HLSL";

	struct SImGuiHdr10PsConstants
	{
		float p1[4];
		float p2[4];
	};
}

namespace
{
	void ImGuiSrvAlloc(ImGui_ImplDX12_InitInfo* /*info*/,
		D3D12_CPU_DESCRIPTOR_HANDLE* outCpu,
		D3D12_GPU_DESCRIPTOR_HANDLE* outGpu)
	{
		auto& heap = xrDX12::CDx12Device::Instance().GetSrvUavHeap();
		const xrDX12::SDescriptorIndex idx = heap.Allocate();
		if (idx.IsValid())
		{
			*outCpu = heap.GetCpuHandle(idx.index);
			*outGpu = heap.GetGpuHandle(idx.index);
		}
		else
		{
			outCpu->ptr = 0;
			outGpu->ptr = 0;
		}
	}

	void ImGuiSrvFree(ImGui_ImplDX12_InitInfo* /*info*/,
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
		D3D12_GPU_DESCRIPTOR_HANDLE /*gpuHandle*/)
	{
		auto& dev = xrDX12::CDx12Device::Instance();
		auto& heap = dev.GetSrvUavHeap();
		const uint32_t idx = heap.IndexFromCpuHandle(cpuHandle);
		if (idx != xrDX12::kInvalidDescriptor)
			heap.FreeDeferred({ idx }, dev.GetCurrentFrameFenceTarget());
	}
}

dxImGuiRenderR5::~dxImGuiRenderR5()
{
	ClearCaptured();
}

void dxImGuiRenderR5::Copy(IImGuiRender& _in)
{
	ClearCaptured();
	(void)_in;
}

void dxImGuiRenderR5::Frame()
{
	if (!m_initialized)
		return;

	auto& dev = xrDX12::CDx12Device::Instance();
	const bool formatMismatch = dev.IsCreated() && (dev.GetBackBufferFormat() != m_rtvFormat.load(std::memory_order_acquire));
	if (m_pendingRebuildFormat.exchange(false, std::memory_order_acq_rel) || formatMismatch)
	{
		if (!CRenderThread::IsOnRenderThread())
		{
			Device.FlushRenderThread();
			dev.FlushAllQueues();
			ImGui_ImplDX12_Shutdown();
			m_initialized = InitBackend();
			if (!m_initialized || !ImGui_ImplDX12_CreateDeviceObjects())
				return;
		}
		else
		{
			m_pendingRebuildFormat.store(true, std::memory_order_release);
			return;
		}
	}

	ImGui_ImplDX12_NewFrame();
}

void dxImGuiRenderR5::Render(ImDrawData* data)
{
	if (!m_initialized || !data)
		return;

	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsFrameActive())
		return;

	// Rebuild ImGui DX12 PSO & font atlas if live HDR10 toggle changed backbuffer format.
	// Never shut down / re-init the ImGui backend from the decoupled Render Thread:
	// skip this single transition frame and rebuild safely on the Main Thread in Frame().
	if (dev.GetBackBufferFormat() != m_rtvFormat.load(std::memory_order_acquire))
	{
		if (CRenderThread::IsOnRenderThread())
		{
			m_pendingRebuildFormat.store(true, std::memory_order_release);
			return;
		}
		m_pendingRebuildFormat.store(false, std::memory_order_release);
		const ImTextureID oldTexId = ImGui::GetIO().Fonts ? ImGui::GetIO().Fonts->TexID : 0;
		dev.FlushAllQueues();
		ImGui_ImplDX12_Shutdown();
		m_initialized = InitBackend();
		if (!m_initialized || !ImGui_ImplDX12_CreateDeviceObjects())
			return;
		const ImTextureID newTexId = ImGui::GetIO().Fonts ? ImGui::GetIO().Fonts->TexID : 0;
		if (oldTexId != 0 && newTexId != 0 && oldTexId != newTexId)
		{
			for (int i = 0; i < data->CmdListsCount; ++i)
			{
				if (ImDrawList* dl = data->CmdLists[i])
				{
					for (int c = 0; c < dl->CmdBuffer.Size; ++c)
					{
						if (dl->CmdBuffer[c].TextureId == oldTexId)
							dl->CmdBuffer[c].TextureId = newTexId;
					}
				}
			}
		}
	}

	ID3D12GraphicsCommandList* cmd = dev.GetCommandList();
	if (!cmd)
		return;

	// Ensure backbuffer RTV, barriers, and shader-visible descriptor heaps are bound
	xrDX12::CDx12Backend::Instance().SetBackBufferAsTarget();
	dev.FlushBarriers(cmd);
	ID3D12DescriptorHeap* heaps[2] = { dev.GetSrvUavHeap().GetHeap(), dev.GetSamplerHeap().GetHeap() };
	cmd->SetDescriptorHeaps(2, heaps);

	const bool useHdr10Pq = dev.IsHdr10Active() && (dev.GetBackBufferFormat() == DXGI_FORMAT_R10G10B10A2_UNORM);
	if (!useHdr10Pq || !RenderHdr10(data, cmd))
		ImGui_ImplDX12_RenderDrawData(data, cmd);
	xrDX12::CDx12Backend::Instance().InvalidateBoundPipeline();
}

bool dxImGuiRenderR5::EnsureHdr10Pipeline()
{
	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsCreated() || !dev.GetDevice())
		return false;

	const DXGI_FORMAT dsvFmt = dev.GetDepthFormat();
	if (m_hdr10Pso && m_hdr10RootSig && m_hdr10PsoDsvFmt == dsvFmt)
		return true;
	if (m_hdr10PsoFailed)
		return false;

	DestroyHdr10Pipeline();

	// Root signature:
	//  [0] 16 32-bit constants at b0 (VS ProjectionMatrix)
	//  [1] 8  32-bit constants at b1 (PS HDR10 UI params)
	//  [2] 1  SRV descriptor table at t0 (PS font / user texture)
	//  Static sampler s0 (linear clamp, matching ImGui_ImplDX12)
	D3D12_DESCRIPTOR_RANGE descRange{};
	descRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descRange.NumDescriptors = 1;
	descRange.BaseShaderRegister = 0;
	descRange.RegisterSpace = 0;
	descRange.OffsetInDescriptorsFromTableStart = 0;

	D3D12_ROOT_PARAMETER params[3]{};
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	params[0].Constants.ShaderRegister = 0;
	params[0].Constants.RegisterSpace = 0;
	params[0].Constants.Num32BitValues = 16;
	params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

	params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	params[1].Constants.ShaderRegister = 1;
	params[1].Constants.RegisterSpace = 0;
	params[1].Constants.Num32BitValues = 8;
	params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	params[2].DescriptorTable.NumDescriptorRanges = 1;
	params[2].DescriptorTable.pDescriptorRanges = &descRange;
	params[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	D3D12_STATIC_SAMPLER_DESC staticSampler{};
	staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	staticSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	staticSampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
	staticSampler.ShaderRegister = 0;
	staticSampler.RegisterSpace = 0;
	staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	D3D12_ROOT_SIGNATURE_DESC rsDesc{};
	rsDesc.NumParameters = _countof(params);
	rsDesc.pParameters = params;
	rsDesc.NumStaticSamplers = 1;
	rsDesc.pStaticSamplers = &staticSampler;
	rsDesc.Flags =
		D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
		D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

	ComPtr<ID3DBlob> rsBlob, rsErr;
	if (FAILED(D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rsBlob, &rsErr)) || !rsBlob)
	{
		Msg("! [DX12 ImGui HDR10] SerializeRootSignature failed: %s",
			rsErr ? static_cast<const char*>(rsErr->GetBufferPointer()) : "unknown");
		m_hdr10PsoFailed = true;
		return false;
	}
	if (FAILED(dev.GetDevice()->CreateRootSignature(0, rsBlob->GetBufferPointer(), rsBlob->GetBufferSize(), IID_PPV_ARGS(&m_hdr10RootSig))))
	{
		Msg("! [DX12 ImGui HDR10] CreateRootSignature failed");
		m_hdr10PsoFailed = true;
		return false;
	}

	ComPtr<ID3DBlob> vsBlob, psBlob, errBlob;
	if (FAILED(D3DCompile(kImGuiHdr10VsSource, strlen(kImGuiHdr10VsSource), "xrDX12_ImGuiHDR10_VS.hlsl",
		nullptr, nullptr, "main", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vsBlob, &errBlob)) || !vsBlob)
	{
		Msg("! [DX12 ImGui HDR10] VS compile failed: %s",
			errBlob ? static_cast<const char*>(errBlob->GetBufferPointer()) : "unknown");
		DestroyHdr10Pipeline();
		m_hdr10PsoFailed = true;
		return false;
	}
	errBlob.Reset();
	if (FAILED(D3DCompile(kImGuiHdr10PsSource, strlen(kImGuiHdr10PsSource), "xrDX12_ImGuiHDR10_PS.hlsl",
		nullptr, nullptr, "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psBlob, &errBlob)) || !psBlob)
	{
		Msg("! [DX12 ImGui HDR10] PS compile failed: %s",
			errBlob ? static_cast<const char*>(errBlob->GetBufferPointer()) : "unknown");
		DestroyHdr10Pipeline();
		m_hdr10PsoFailed = true;
		return false;
	}

	static const D3D12_INPUT_ELEMENT_DESC kLayout[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,   0, static_cast<UINT>(offsetof(ImDrawVert, pos)), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,   0, static_cast<UINT>(offsetof(ImDrawVert, uv)),  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, static_cast<UINT>(offsetof(ImDrawVert, col)), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
	};

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = m_hdr10RootSig.Get();
	psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
	psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
	psoDesc.InputLayout = { kLayout, _countof(kLayout) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.SampleMask = UINT_MAX;
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R10G10B10A2_UNORM;
	psoDesc.DSVFormat = dsvFmt;
	psoDesc.SampleDesc.Count = 1;

	psoDesc.BlendState.AlphaToCoverageEnable = FALSE;
	psoDesc.BlendState.RenderTarget[0].BlendEnable = TRUE;
	psoDesc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
	psoDesc.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	psoDesc.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
	psoDesc.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
	psoDesc.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
	psoDesc.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	psoDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	psoDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	psoDesc.RasterizerState.FrontCounterClockwise = FALSE;
	psoDesc.RasterizerState.DepthClipEnable = TRUE;

	psoDesc.DepthStencilState.DepthEnable = FALSE;
	psoDesc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	psoDesc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	psoDesc.DepthStencilState.StencilEnable = FALSE;

	if (FAILED(dev.GetDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&m_hdr10Pso))))
	{
		Msg("! [DX12 ImGui HDR10] CreateGraphicsPipelineState failed");
		DestroyHdr10Pipeline();
		m_hdr10PsoFailed = true;
		return false;
	}

	m_hdr10PsoDsvFmt = dsvFmt;
	return true;
}

void dxImGuiRenderR5::DestroyHdr10Pipeline()
{
	m_hdr10Pso.Reset();
	m_hdr10RootSig.Reset();
	m_hdr10PsoDsvFmt = DXGI_FORMAT_UNKNOWN;
	m_hdr10PsoFailed = false;
}

bool dxImGuiRenderR5::RenderHdr10(ImDrawData* data, ID3D12GraphicsCommandList* cmd)
{
	if (!data || !cmd || data->DisplaySize.x <= 0.0f || data->DisplaySize.y <= 0.0f)
		return true;
	const ImVec2 clipScale = data->FramebufferScale;
	const float fbWidth  = data->DisplaySize.x * clipScale.x;
	const float fbHeight = data->DisplaySize.y * clipScale.y;
	if (fbWidth <= 0.0f || fbHeight <= 0.0f)
		return true;
	if (data->TotalVtxCount <= 0 || data->TotalIdxCount <= 0)
		return true;
	if (!EnsureHdr10Pipeline())
		return false;

	auto& dev = xrDX12::CDx12Device::Instance();
	const uint32_t frameSlot = dev.GetFrameIndex();
	const uint64_t vtxBytes = static_cast<uint64_t>(data->TotalVtxCount) * sizeof(ImDrawVert);
	const uint64_t idxBytes = static_cast<uint64_t>(data->TotalIdxCount) * sizeof(ImDrawIdx);

	auto& alloc = xrDX12::CDx12Allocator::Instance();
	const xrDX12::SUploadSlice vbSlice = alloc.AllocateUpload(frameSlot, vtxBytes, 16);
	const xrDX12::SUploadSlice ibSlice = alloc.AllocateUpload(frameSlot, idxBytes, 16);
	if (!vbSlice.IsValid() || !ibSlice.IsValid())
		return false;

	ImDrawVert* vtxDst = static_cast<ImDrawVert*>(vbSlice.cpuPtr);
	ImDrawIdx*  idxDst = static_cast<ImDrawIdx*>(ibSlice.cpuPtr);
	for (int n = 0; n < data->CmdListsCount; ++n)
	{
		const ImDrawList* dl = data->CmdLists[n];
		if (!dl) continue;
		if (dl->VtxBuffer.Size > 0)
		{
			memcpy(vtxDst, dl->VtxBuffer.Data, static_cast<size_t>(dl->VtxBuffer.Size) * sizeof(ImDrawVert));
			vtxDst += dl->VtxBuffer.Size;
		}
		if (dl->IdxBuffer.Size > 0)
		{
			memcpy(idxDst, dl->IdxBuffer.Data, static_cast<size_t>(dl->IdxBuffer.Size) * sizeof(ImDrawIdx));
			idxDst += dl->IdxBuffer.Size;
		}
	}

	const float L = data->DisplayPos.x;
	const float R = data->DisplayPos.x + data->DisplaySize.x;
	const float T = data->DisplayPos.y;
	const float B = data->DisplayPos.y + data->DisplaySize.y;
	const float mvp[4][4] = {
		{ 2.0f / (R - L),    0.0f,              0.0f, 0.0f },
		{ 0.0f,              2.0f / (T - B),    0.0f, 0.0f },
		{ 0.0f,              0.0f,              0.5f, 0.0f },
		{ (R + L) / (L - R), (T + B) / (B - T), 0.5f, 1.0f },
	};

	const float paperWhite = std::max(ps_r4_hdr10_whitepoint_nits, 1.0f);
	const float uiNits = std::max(ps_r4_hdr10_ui_nits, 10.0f);
	SImGuiHdr10PsConstants psConst{};
	psConst.p1[0] = paperWhite;
	psConst.p1[1] = uiNits / paperWhite;
	psConst.p1[2] = 1.0f;
	psConst.p1[3] = 0.0f;
	psConst.p2[0] = static_cast<float>(ps_r4_hdr10_colorspace);
	psConst.p2[1] = 0.0f;
	psConst.p2[2] = ps_r4_hdr10_ui_saturation + 1.0f;
	psConst.p2[3] = 0.0f;

	auto setupState = [&]()
	{
		D3D12_VIEWPORT vp{};
		vp.Width = fbWidth;
		vp.Height = fbHeight;
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;
		cmd->RSSetViewports(1, &vp);

		D3D12_VERTEX_BUFFER_VIEW vbv{};
		vbv.BufferLocation = vbSlice.gpuAddr;
		vbv.SizeInBytes = static_cast<UINT>(vtxBytes);
		vbv.StrideInBytes = sizeof(ImDrawVert);
		cmd->IASetVertexBuffers(0, 1, &vbv);

		D3D12_INDEX_BUFFER_VIEW ibv{};
		ibv.BufferLocation = ibSlice.gpuAddr;
		ibv.SizeInBytes = static_cast<UINT>(idxBytes);
		ibv.Format = (sizeof(ImDrawIdx) == 2) ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
		cmd->IASetIndexBuffer(&ibv);
		cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		cmd->SetPipelineState(m_hdr10Pso.Get());
		cmd->SetGraphicsRootSignature(m_hdr10RootSig.Get());
		cmd->SetGraphicsRoot32BitConstants(0, 16, mvp, 0);
		cmd->SetGraphicsRoot32BitConstants(1, 8, &psConst, 0);

		const float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		cmd->OMSetBlendFactor(blendFactor);
	};

	setupState();

	const bool onMainThread = !CRenderThread::IsOnRenderThread();
	ImGuiPlatformIO* platformIo = (onMainThread && ImGui::GetCurrentContext()) ? &ImGui::GetPlatformIO() : nullptr;
	ImGui_ImplDX12_RenderState renderState{};
	renderState.Device = dev.GetDevice();
	renderState.CommandList = cmd;
	if (platformIo)
		platformIo->Renderer_RenderState = &renderState;

	int globalVtxOffset = 0;
	int globalIdxOffset = 0;
	const ImVec2 clipOff = data->DisplayPos;
	for (int n = 0; n < data->CmdListsCount; ++n)
	{
		const ImDrawList* dl = data->CmdLists[n];
		if (!dl) continue;
		for (int cmdI = 0; cmdI < dl->CmdBuffer.Size; ++cmdI)
		{
			const ImDrawCmd* pcmd = &dl->CmdBuffer[cmdI];
			if (pcmd->UserCallback != nullptr)
			{
				if (pcmd->UserCallback == ImDrawCallback_ResetRenderState)
					setupState();
				else
					pcmd->UserCallback(dl, pcmd);
			}
			else
			{
				const float clipMinX = std::clamp((pcmd->ClipRect.x - clipOff.x) * clipScale.x, 0.0f, fbWidth);
				const float clipMinY = std::clamp((pcmd->ClipRect.y - clipOff.y) * clipScale.y, 0.0f, fbHeight);
				const float clipMaxX = std::clamp((pcmd->ClipRect.z - clipOff.x) * clipScale.x, 0.0f, fbWidth);
				const float clipMaxY = std::clamp((pcmd->ClipRect.w - clipOff.y) * clipScale.y, 0.0f, fbHeight);
				if (clipMaxX <= clipMinX || clipMaxY <= clipMinY)
					continue;

				const D3D12_RECT r{
					static_cast<LONG>(clipMinX),
					static_cast<LONG>(clipMinY),
					static_cast<LONG>(clipMaxX),
					static_cast<LONG>(clipMaxY)
				};
				if (r.right <= r.left || r.bottom <= r.top)
					continue;
				cmd->RSSetScissorRects(1, &r);

				D3D12_GPU_DESCRIPTOR_HANDLE texHandle{};
				texHandle.ptr = static_cast<UINT64>(pcmd->GetTexID());
				if (texHandle.ptr == 0)
					continue;
				cmd->SetGraphicsRootDescriptorTable(2, texHandle);
				cmd->DrawIndexedInstanced(
					pcmd->ElemCount, 1,
					pcmd->IdxOffset + globalIdxOffset,
					pcmd->VtxOffset + globalVtxOffset, 0);
			}
		}
		globalIdxOffset += dl->IdxBuffer.Size;
		globalVtxOffset += dl->VtxBuffer.Size;
	}

	if (platformIo)
		platformIo->Renderer_RenderState = nullptr;
	return true;
}

void dxImGuiRenderR5::ClearCaptured()
{
	for (ImDrawList* list : m_capturedLists)
		IM_DELETE(list);
	m_capturedLists.clear();
	m_capturedData.Clear();
}

void dxImGuiRenderR5::CaptureDrawData(ImDrawData* data)
{
	ClearCaptured();
	if (!data || !data->Valid || data->CmdListsCount <= 0)
		return;

	m_capturedData.Valid = true;
	m_capturedData.DisplayPos = data->DisplayPos;
	m_capturedData.DisplaySize = data->DisplaySize;
	m_capturedData.FramebufferScale = data->FramebufferScale;

	m_capturedLists.reserve(data->CmdListsCount);
	for (int i = 0; i < data->CmdListsCount; ++i)
	{
		if (ImDrawList* src = data->CmdLists[i])
		{
			ImDrawList* cloned = src->CloneOutput();
			m_capturedLists.push_back(cloned);
			m_capturedData.AddDrawList(cloned);
		}
	}
}

void dxImGuiRenderR5::RenderCaptured()
{
	if (!m_capturedData.Valid || m_capturedData.CmdListsCount <= 0)
		return;
	Render(&m_capturedData);
}

bool dxImGuiRenderR5::InitBackend()
{
	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsCreated())
		return false;

	ImGui_ImplDX12_InitInfo initInfo{};
	initInfo.Device = dev.GetDevice();
	initInfo.CommandQueue = dev.GetQueue(xrDX12::EQueueType::Direct);
	initInfo.NumFramesInFlight = static_cast<int>(xrDX12::kMaxFramesInFlight);
	initInfo.RTVFormat = dev.GetBackBufferFormat();
	initInfo.DSVFormat = dev.GetDepthFormat();
	initInfo.SrvDescriptorHeap = dev.GetSrvUavHeap().GetHeap();
	initInfo.SrvDescriptorAllocFn = ImGuiSrvAlloc;
	initInfo.SrvDescriptorFreeFn = ImGuiSrvFree;

	const bool ok = ImGui_ImplDX12_Init(&initInfo);
	m_rtvFormat.store(ok ? initInfo.RTVFormat : DXGI_FORMAT_UNKNOWN, std::memory_order_release);
	return ok;
}

void dxImGuiRenderR5::OnDeviceCreate(ImGuiContext* context)
{
	ImGui::SetAllocatorFunctions(
		[](size_t size, void* /*user_data*/) { return xr_malloc(size); },
		[](void* ptr, void* /*user_data*/) { xr_free(ptr); });
	ImGui::SetCurrentContext(context);

	m_pendingRebuildFormat.store(false, std::memory_order_release);
	m_initialized = InitBackend();
}

void dxImGuiRenderR5::OnDeviceDestroy()
{
	ClearCaptured();
	m_pendingRebuildFormat.store(false, std::memory_order_release);
	if (m_initialized)
	{
		xrDX12::CDx12Device::Instance().FlushAllQueues();
		DestroyHdr10Pipeline();
		ImGui_ImplDX12_Shutdown();
		m_initialized = false;
		m_rtvFormat.store(DXGI_FORMAT_UNKNOWN, std::memory_order_release);
	}
	else
	{
		DestroyHdr10Pipeline();
	}
}

void dxImGuiRenderR5::OnDeviceResetBegin()
{
	ClearCaptured();
	if (m_initialized)
	{
		xrDX12::CDx12Device::Instance().FlushAllQueues();
		DestroyHdr10Pipeline();
		ImGui_ImplDX12_InvalidateDeviceObjects();
	}
	else
	{
		DestroyHdr10Pipeline();
	}
}

void dxImGuiRenderR5::OnDeviceResetEnd()
{
	if (!m_initialized)
		return;
	m_pendingRebuildFormat.store(false, std::memory_order_release);
	auto& dev = xrDX12::CDx12Device::Instance();
	if (dev.GetBackBufferFormat() != m_rtvFormat.load(std::memory_order_acquire))
	{
		ImGui_ImplDX12_Shutdown();
		m_initialized = InitBackend();
		if (m_initialized)
			ImGui_ImplDX12_CreateDeviceObjects();
	}
	else
	{
		ImGui_ImplDX12_CreateDeviceObjects();
	}
}
