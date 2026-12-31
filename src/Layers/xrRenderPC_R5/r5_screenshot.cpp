#include "stdafx.h"
#include "r5.h"
#include "../xrRenderDX12/dx12_device.h"
#include "../xrRenderDX12/dx12_rt.h"

#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")

// ============================================================================
// xrRenderPC_R5 — Native DX12 F12 Screenshots & Savegame Thumbnails
// ============================================================================

extern u32 ps_r_screenshot_token;

namespace
{
	using Microsoft::WRL::ComPtr;

	constexpr u32 kGamesaveSize = 128;
	constexpr u32 kMpSendWidth = 640;
	constexpr u32 kMpSendHeight = 480;

	void BoxResizeRGBA8(const u8* src, u32 srcW, u32 srcH, u8* dst, u32 dstW, u32 dstH)
	{
		if (!src || !dst || srcW == 0 || srcH == 0 || dstW == 0 || dstH == 0)
			return;
		for (u32 y = 0; y < dstH; ++y)
		{
			const u32 sy0 = (y * srcH) / dstH;
			const u32 sy1 = std::max(sy0 + 1u, ((y + 1u) * srcH) / dstH);
			for (u32 x = 0; x < dstW; ++x)
			{
				const u32 sx0 = (x * srcW) / dstW;
				const u32 sx1 = std::max(sx0 + 1u, ((x + 1u) * srcW) / dstW);
				u32 r = 0, g = 0, b = 0, a = 0, cnt = 0;
				for (u32 sy = sy0; sy < sy1 && sy < srcH; ++sy)
				{
					for (u32 sx = sx0; sx < sx1 && sx < srcW; ++sx)
					{
						const u8* p = src + (size_t(sy) * srcW + sx) * 4u;
						r += p[0]; g += p[1]; b += p[2]; a += p[3];
						++cnt;
					}
				}
				if (cnt == 0) cnt = 1;
				u8* o = dst + (size_t(y) * dstW + x) * 4u;
				o[0] = static_cast<u8>(r / cnt);
				o[1] = static_cast<u8>(g / cnt);
				o[2] = static_cast<u8>(b / cnt);
				o[3] = static_cast<u8>(a / cnt);
			}
		}
	}

	bool EncodeWIC(const u8* rgba, u32 width, u32 height, REFGUID containerFormat, std::vector<u8>& outBytes)
	{
		outBytes.clear();
		ComPtr<IWICImagingFactory> factory;
		if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
			return false;

		ComPtr<IStream> stream;
		if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream)))
			return false;

		ComPtr<IWICBitmapEncoder> encoder;
		if (FAILED(factory->CreateEncoder(containerFormat, nullptr, &encoder)))
			return false;
		if (FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)))
			return false;

		ComPtr<IWICBitmapFrameEncode> frame;
		ComPtr<IPropertyBag2> props;
		if (FAILED(encoder->CreateNewFrame(&frame, &props)))
			return false;
		if (containerFormat == GUID_ContainerFormatJpeg && props)
		{
			PROPBAG2 opt{};
			opt.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
			VARIANT val{};
			val.vt = VT_R4;
			val.fltVal = 0.92f;
			props->Write(1, &opt, &val);
		}
		if (FAILED(frame->Initialize(props.Get())))
			return false;
		if (FAILED(frame->SetSize(width, height)))
			return false;

		const bool is24Bit = (containerFormat == GUID_ContainerFormatJpeg || containerFormat == GUID_ContainerFormatBmp) != 0;
		WICPixelFormatGUID pixFmt = is24Bit ? GUID_WICPixelFormat24bppBGR : GUID_WICPixelFormat32bppBGRA;
		if (FAILED(frame->SetPixelFormat(&pixFmt)))
			return false;

		if (IsEqualGUID(pixFmt, GUID_WICPixelFormat24bppBGR))
		{
			// Tight 24-bit BGR rows (required by WIC JPEG encoder; avoids 32->24bpp stride corruption)
			const UINT stride = width * 3u;
			std::vector<u8> bgr(size_t(stride) * height);
			for (size_t i = 0; i < size_t(width) * height; ++i)
			{
				bgr[i * 3 + 0] = rgba[i * 4 + 2];
				bgr[i * 3 + 1] = rgba[i * 4 + 1];
				bgr[i * 3 + 2] = rgba[i * 4 + 0];
			}
			if (FAILED(frame->WritePixels(height, stride, static_cast<UINT>(bgr.size()), bgr.data())))
				return false;
		}
		else if (IsEqualGUID(pixFmt, GUID_WICPixelFormat32bppBGRA) || IsEqualGUID(pixFmt, GUID_WICPixelFormat32bppBGR))
		{
			const UINT stride = width * 4u;
			std::vector<u8> bgra(size_t(stride) * height);
			for (size_t i = 0; i < size_t(width) * height; ++i)
			{
				bgra[i * 4 + 0] = rgba[i * 4 + 2];
				bgra[i * 4 + 1] = rgba[i * 4 + 1];
				bgra[i * 4 + 2] = rgba[i * 4 + 0];
				bgra[i * 4 + 3] = 255u;
			}
			if (FAILED(frame->WritePixels(height, stride, static_cast<UINT>(bgra.size()), bgra.data())))
				return false;
		}
		else
		{
			return false;
		}
		if (FAILED(frame->Commit()) || FAILED(encoder->Commit()))
			return false;

		STATSTG st{};
		if (FAILED(stream->Stat(&st, STATFLAG_NONAME)) || st.cbSize.QuadPart == 0)
			return false;
		LARGE_INTEGER zero{};
		stream->Seek(zero, STREAM_SEEK_SET, nullptr);
		outBytes.resize(static_cast<size_t>(st.cbSize.QuadPart));
		ULONG readBytes = 0;
		return SUCCEEDED(stream->Read(outBytes.data(), static_cast<ULONG>(outBytes.size()), &readBytes));
	}

	bool EncodeDdsRGBA8(const u8* rgba, u32 width, u32 height, std::vector<u8>& outBytes)
	{
		// Minimal valid uncompressed 32-bit BGRA DDS header (128 bytes) + pixel payload
		outBytes.clear();
		outBytes.resize(128 + size_t(width) * height * 4u, 0);
		u8* h = outBytes.data();
		h[0] = 'D'; h[1] = 'D'; h[2] = 'S'; h[3] = ' ';
		auto put32 = [&](size_t off, u32 v) { memcpy(h + off, &v, 4); };
		put32(4, 124);                    // dwSize
		put32(8, 0x0002100Fu);            // DDSD_CAPS|HEIGHT|WIDTH|PIXELFORMAT|PITCH
		put32(12, height);
		put32(16, width);
		put32(20, width * 4u);            // pitch
		put32(28, 1);                     // mipCount
		put32(76, 32);                    // ddspf.dwSize
		put32(80, 0x41u);                 // DDPF_RGB | DDPF_ALPHAPIXELS
		put32(88, 32);                    // dwRGBBitCount
		put32(92, 0x00FF0000u);           // R mask (BGRA)
		put32(96, 0x0000FF00u);           // G mask
		put32(100, 0x000000FFu);          // B mask
		put32(104, 0xFF000000u);          // A mask
		put32(108, 0x1000u);              // DDSCAPS_TEXTURE

		u8* dst = h + 128;
		for (size_t i = 0; i < size_t(width) * height; ++i)
		{
			dst[i * 4 + 0] = rgba[i * 4 + 2];
			dst[i * 4 + 1] = rgba[i * 4 + 1];
			dst[i * 4 + 2] = rgba[i * 4 + 0];
			dst[i * 4 + 3] = 255u;
		}
		return true;
	}

	bool SanitizeScreenshotName(LPCSTR rawName, char* outBuf, size_t outSize)
	{
		if (!rawName || !rawName[0] || !outBuf || outSize < 6)
			return false;
		const char* base = rawName;
		for (const char* p = rawName; *p; ++p)
		{
			if (*p == '/' || *p == '\\' || *p == ':')
				base = p + 1;
		}
		size_t out = 0;
		for (const char* p = base; *p && out + 1 < outSize; ++p)
		{
			const unsigned char c = static_cast<unsigned char>(*p);
			const bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
				(c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
			if (!safe)
				continue;
			if (c == '.' && (out == 0 || outBuf[out - 1] == '.'))
				continue;
			outBuf[out++] = static_cast<char>(c);
		}
		while (out > 0 && outBuf[out - 1] == '.')
			--out;
		outBuf[out] = 0;
		return out > 0;
	}

	// Called on the caller (Main) thread so Render Thread never dereferences g_pGameLevel
	// or touches CLocatorAPI::m_files/bNoRecurse during DrainPendingScreenshots().
	void ResolveScreenshotTarget(IRender_interface::ScreenshotMode mode, LPCSTR rawName,
		xr_string& outPath, bool& outWantPng, bool& outWantBmp)
	{
		outPath.clear();
		outWantPng = false;
		outWantBmp = false;

		if (mode == IRender_interface::SM_FOR_GAMESAVE || mode == IRender_interface::SM_FOR_MPSENDING)
		{
			if (rawName && rawName[0])
				outPath = rawName;
			return;
		}

		string_path buf;
		const char* defaultExt = (ps_r_screenshot_token == 0) ? "jpg" : ((ps_r_screenshot_token == 1) ? "png" : "bmp");
		if (!SanitizeScreenshotName(rawName, buf, sizeof(buf)))
		{
			string64 t_stemp;
			const char* levelName = (!CRenderThread::IsOnRenderThread() && g_pGameLevel)
				? g_pGameLevel->name().c_str()
				: "mainmenu";
			xr_sprintf(buf, sizeof(buf), "ss_%s_%s_(%s).%s",
				Core.UserName, timestamp(t_stemp), levelName, defaultExt);
		}

		const char* ext = strrchr(buf, '.');
		outWantPng = (mode == IRender_interface::SM_FOR_LEVELMAP) || (mode == IRender_interface::SM_FOR_CUBEMAP) ||
			(ext && _stricmp(ext, ".png") == 0) || (!ext && ps_r_screenshot_token == 1);
		outWantBmp = !outWantPng && ((ext && (_stricmp(ext, ".bmp") == 0 || _stricmp(ext, ".tga") == 0)) ||
			(!ext && ps_r_screenshot_token == 2));

		string_path fullPath;
		FS.update_path(fullPath, "$screenshots$", buf);
		outPath = fullPath;
	}

	void EnsureParentDirsAnsi(LPCSTR fullPath)
	{
		if (!fullPath || !fullPath[0])
			return;
		string_path dir;
		xr_strcpy(dir, fullPath);
		char* lastSlash = nullptr;
		for (char* p = dir; *p; ++p)
		{
			if (*p == '\\' || *p == '/')
				lastSlash = p;
		}
		if (!lastSlash || lastSlash == dir)
			return;
		*lastSlash = 0;
		for (char* p = dir; *p; ++p)
		{
			if ((*p == '\\' || *p == '/') && p > dir && *(p - 1) != ':')
			{
				const char saved = *p;
				*p = 0;
				CreateDirectoryA(dir, nullptr);
				*p = saved;
			}
		}
		CreateDirectoryA(dir, nullptr);
	}

	bool WriteScreenshotBytes(LPCSTR fullPath, const void* data, size_t sizeBytes, bool useWin32Writer)
	{
		if (!fullPath || !fullPath[0] || !data || sizeBytes == 0)
			return false;

		if (useWin32Writer)
		{
			HANDLE h = CreateFileA(fullPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_PATH_NOT_FOUND)
			{
				EnsureParentDirsAnsi(fullPath);
				h = CreateFileA(fullPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			}
			if (h == INVALID_HANDLE_VALUE)
				return false;

			bool ok = true;
			const BYTE* ptr = static_cast<const BYTE*>(data);
			size_t remaining = sizeBytes;
			while (remaining > 0)
			{
				const DWORD chunk = static_cast<DWORD>((remaining > 0x10000000u) ? 0x10000000u : remaining);
				DWORD written = 0;
				if (!WriteFile(h, ptr, chunk, &written, nullptr) || written == 0)
				{
					ok = false;
					break;
				}
				ptr += written;
				remaining -= written;
			}
			CloseHandle(h);
			return ok;
		}

		IWriter* fs = FS.w_open(fullPath);
		if (!fs || !fs->valid())
		{
			if (fs)
				FS.w_close(fs);
			return false;
		}
		fs->w(data, static_cast<u32>(sizeBytes));
		FS.w_close(fs);
		return true;
	}
}

void CRender::Screenshot(ScreenshotMode mode, LPCSTR name)
{
	ScreenshotImpl(mode, name, nullptr);
}

void CRender::Screenshot(ScreenshotMode mode, CMemoryWriter& memory_writer)
{
	ScreenshotImpl(mode, nullptr, &memory_writer);
}

void CRender::ScreenshotAsyncBegin()
{
	m_bMakeAsyncSS = true;
}

void CRender::ScreenshotAsyncEnd(CMemoryWriter& memory_writer)
{
	if (!CRenderThread::IsOnRenderThread())
		Device.FlushRenderThread();
	m_bMakeAsyncSS = false;
	ScreenshotImpl(SM_FOR_GAMESAVE, nullptr, &memory_writer);
}

void CRender::ProcessCustomScreenshotRGBA(LPCSTR path, Fvector2 dimensions, DxEncoding /*encoding*/,
	const u8* rgba, u32 w, u32 h, bool useWin32Writer)
{
	if (!path || !path[0] || !rgba || w == 0 || h == 0)
		return;

	const u32 outW = (dimensions.x > 1.0f) ? static_cast<u32>(dimensions.x) : w;
	const u32 outH = (dimensions.y > 1.0f) ? static_cast<u32>(dimensions.y) : h;
	std::vector<u8> resized;
	const u8* srcPtr = rgba;
	if (outW != w || outH != h)
	{
		resized.resize(size_t(outW) * outH * 4u);
		BoxResizeRGBA8(rgba, w, h, resized.data(), outW, outH);
		srcPtr = resized.data();
	}

	std::vector<u8> encoded;
	if (EncodeDdsRGBA8(srcPtr, outW, outH, encoded))
	{
		if (!WriteScreenshotBytes(path, encoded.data(), encoded.size(), useWin32Writer))
			Msg("! [DX12 R5] Failed to save custom screenshot: %s", path);
	}
}

void CRender::ProcessScreenshotRGBA(ScreenshotMode mode, LPCSTR resolvedPath, bool wantPng, bool wantBmp,
	CMemoryWriter* memory_writer, const u8* rgba, u32 w, u32 h, bool useWin32Writer)
{
	if (!rgba || w == 0 || h == 0)
		return;

	if (mode == SM_FOR_GAMESAVE || mode == SM_FOR_MPSENDING)
	{
		const u32 dstW = (mode == SM_FOR_GAMESAVE) ? kGamesaveSize : kMpSendWidth;
		const u32 dstH = (mode == SM_FOR_GAMESAVE) ? kGamesaveSize : kMpSendHeight;
		std::vector<u8> thumb(size_t(dstW) * dstH * 4u);
		BoxResizeRGBA8(rgba, w, h, thumb.data(), dstW, dstH);
		std::vector<u8> dds;
		if (EncodeDdsRGBA8(thumb.data(), dstW, dstH, dds))
		{
			if (memory_writer)
			{
				memory_writer->w(dds.data(), static_cast<u32>(dds.size()));
			}
			else if (resolvedPath && resolvedPath[0])
			{
				if (!WriteScreenshotBytes(resolvedPath, dds.data(), dds.size(), useWin32Writer))
					Msg("! [DX12 R5] Failed to save gamesave thumbnail: %s", resolvedPath);
			}
		}
		return;
	}

	const GUID containerFmt = wantPng ? GUID_ContainerFormatPng
		: (wantBmp ? GUID_ContainerFormatBmp : GUID_ContainerFormatJpeg);

	std::vector<u8> encoded;
	if (EncodeWIC(rgba, w, h, containerFmt, encoded))
	{
		if (memory_writer)
		{
			memory_writer->w(encoded.data(), static_cast<u32>(encoded.size()));
		}
		else if (resolvedPath && resolvedPath[0])
		{
			if (WriteScreenshotBytes(resolvedPath, encoded.data(), encoded.size(), useWin32Writer))
				Msg("* [DX12 R5] Saved screenshot: %s (%ux%u)", resolvedPath, w, h);
			else
				Msg("! [DX12 R5] Failed to save screenshot: %s", resolvedPath);
		}
	}
}

void CRender::DrainPendingScreenshots(bool discardOnly)
{
	if (!m_hasPendingScreenshots.load(std::memory_order_acquire))
		return;

	xr_vector<SPendingScreenshot> pending;
	{
		std::lock_guard<std::mutex> lock(m_pendingScreenshotsLock);
		pending.swap(m_pendingScreenshots);
		m_hasPendingScreenshots.store(false, std::memory_order_release);
	}

	if (pending.empty() || discardOnly)
		return;

	if (!Device.b_is_Ready)
		return;

	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsCreated() || dev.IsFrameActive() || dev.IsDeviceRemoved())
		return;

	ID3D12Resource* bb = dev.GetLastPresentedBackBuffer();
	if (!bb)
		return;

	uint32_t w = 0, h = 0;
	std::vector<uint8_t> rgba;
	if (!xrDX12::CDx12RenderTarget::ReadbackResourceToRGBA8(bb, xrDX12::EResourceState::Present, w, h, rgba))
		return;

	// Use Win32 file I/O directly inside DrainPendingScreenshots so Render Thread never races with
	// Main Thread CLocatorAPI::rescan_path / bNoRecurse.
	for (const SPendingScreenshot& req : pending)
	{
		if (req.isCustomTake)
			ProcessCustomScreenshotRGBA(req.resolvedPath.c_str(), req.customDimensions, req.customEncoding, rgba.data(), w, h, true);
		else
			ProcessScreenshotRGBA(req.mode, req.resolvedPath.empty() ? nullptr : req.resolvedPath.c_str(),
				req.wantPng, req.wantBmp, nullptr, rgba.data(), w, h, true);
	}
}

void CRender::TakeScreenshot(LPCSTR path, Fvector2 dimensions, DxEncoding encoding)
{
	if (!Device.b_is_Ready || !path || !path[0])
		return;

	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsCreated())
		return;

	if (dev.IsFrameActive() || (!CRenderThread::IsOnRenderThread() && Device.IsDecoupledRenderActive()))
	{
		std::lock_guard<std::mutex> lock(m_pendingScreenshotsLock);
		SPendingScreenshot req;
		req.mode = SM_NORMAL;
		req.resolvedPath = path;
		req.isCustomTake = true;
		req.customDimensions = dimensions;
		req.customEncoding = encoding;
		m_pendingScreenshots.push_back(std::move(req));
		m_hasPendingScreenshots.store(true, std::memory_order_release);
		return;
	}

	ID3D12Resource* bb = dev.GetLastPresentedBackBuffer();
	if (!bb)
		return;

	uint32_t w = 0, h = 0;
	std::vector<uint8_t> rgba;
	if (!xrDX12::CDx12RenderTarget::ReadbackResourceToRGBA8(bb, xrDX12::EResourceState::Present, w, h, rgba))
		return;

	ProcessCustomScreenshotRGBA(path, dimensions, encoding, rgba.data(), w, h, CRenderThread::IsOnRenderThread());
}

void CRender::ScreenshotImpl(ScreenshotMode mode, LPCSTR name, CMemoryWriter* memory_writer)
{
	if (!Device.b_is_Ready)
		return;

	auto& dev = xrDX12::CDx12Device::Instance();
	if (!dev.IsCreated())
		return;

	// Resolve path and format on the caller thread before enqueuing or reading back.
	xr_string resolvedPath;
	bool wantPng = false;
	bool wantBmp = false;
	if (!memory_writer)
	{
		ResolveScreenshotTarget(mode, name, resolvedPath, wantPng, wantBmp);
	}
	else
	{
		wantPng = (mode == SM_FOR_LEVELMAP) || (mode == SM_FOR_CUBEMAP) || (ps_r_screenshot_token == 1);
		wantBmp = !wantPng && (ps_r_screenshot_token == 2);
	}

	// If a frame is active or we are on the Main Thread while Render Thread is decoupled,
	// enqueue file-backed captures (SM_FOR_GAMESAVE, F12, levelmap, cubemap) to execute right
	// after EndFrameAndPresent() instead of silently dropping or stalling the Render Thread.
	if (!memory_writer && (dev.IsFrameActive() || (!CRenderThread::IsOnRenderThread() && Device.IsDecoupledRenderActive())))
	{
		std::lock_guard<std::mutex> lock(m_pendingScreenshotsLock);
		SPendingScreenshot req;
		req.mode = mode;
		req.resolvedPath = std::move(resolvedPath);
		req.wantPng = wantPng;
		req.wantBmp = wantBmp;
		m_pendingScreenshots.push_back(std::move(req));
		m_hasPendingScreenshots.store(true, std::memory_order_release);
		return;
	}

	// Drain any in-flight decoupled Render Thread frame before synchronous memory-writer readback.
	if (!CRenderThread::IsOnRenderThread())
		Device.FlushRenderThread();

	if (dev.IsFrameActive())
		return;
	ID3D12Resource* bb = dev.GetLastPresentedBackBuffer();
	if (!bb)
		return;

	uint32_t w = 0, h = 0;
	std::vector<uint8_t> rgba;
	if (!xrDX12::CDx12RenderTarget::ReadbackResourceToRGBA8(bb, xrDX12::EResourceState::Present, w, h, rgba))
		return;

	ProcessScreenshotRGBA(mode, resolvedPath.empty() ? nullptr : resolvedPath.c_str(),
		wantPng, wantBmp, memory_writer, rgba.data(), w, h, CRenderThread::IsOnRenderThread());
}
