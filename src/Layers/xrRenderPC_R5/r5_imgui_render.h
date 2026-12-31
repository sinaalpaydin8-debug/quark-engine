#pragma once

#include "../../Include/xrRender/ImGuiRender.h"

#include <d3d12.h>
#include <wrl/client.h>
#include <imgui.h>
#include <atomic>
#include <vector>

class dxImGuiRenderR5 : public IImGuiRender
{
public:
	dxImGuiRenderR5() = default;
	~dxImGuiRenderR5() override;

	void Copy(IImGuiRender& _in) override;
	void Frame() override;
	void Render(ImDrawData* data) override;
	void CaptureDrawData(ImDrawData* data) override;
	void RenderCaptured() override;
	void ClearCaptured() override;

	void OnDeviceCreate(ImGuiContext* context) override;
	void OnDeviceDestroy() override;
	void OnDeviceResetBegin() override;
	void OnDeviceResetEnd() override;

private:
	bool                     InitBackend();
	bool                     EnsureHdr10Pipeline();
	void                     DestroyHdr10Pipeline();
	bool                     RenderHdr10(ImDrawData* data, ID3D12GraphicsCommandList* cmd);

	bool                     m_initialized = false;
	std::atomic<DXGI_FORMAT> m_rtvFormat{ DXGI_FORMAT_UNKNOWN };
	std::atomic<bool>        m_pendingRebuildFormat{ false };
	ImDrawData               m_capturedData;
	std::vector<ImDrawList*> m_capturedLists;

	// Custom ST.2084 PQ HDR10 ImGui pipeline (matching UiHdr10Convert in r5_ui_render.cpp)
	Microsoft::WRL::ComPtr<ID3D12RootSignature> m_hdr10RootSig;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> m_hdr10Pso;
	DXGI_FORMAT                                 m_hdr10PsoDsvFmt = DXGI_FORMAT_UNKNOWN;
	bool                                        m_hdr10PsoFailed = false;
};
