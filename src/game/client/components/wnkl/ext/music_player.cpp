/* Copyright © 2026 WNKL Team */
#include "music_player.h"

#include <base/color.h>
#include <base/math.h>
#include <base/system.h>
#include <base/time.h>

#include <engine/console.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/gfx/image_loader.h>
#include <engine/http.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/shared/http.h>
#include <engine/shared/json.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <game/client/components/wnkl/menus_wnkl_common.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(CONF_FAMILY_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <guiddef.h>
#include <psapi.h>
#endif

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_FAILURE_STRINGS
#include <engine/external/stb_image.h>

namespace
{
	static std::string MusicPlayerPrimaryText(const CMusicPlayer::STrackInfo &Track)
	{
		if(Track.m_Title.empty())
			return "Falconia Client";
		return Track.m_Title;
	}

	static void DrawRoundedFallbackArt(IGraphics *pGraphics, IGraphics::CTextureHandle LogoTexture, const CUIRect &Rect, float HoverT, float Rounding)
	{
		if(pGraphics == nullptr || Rect.w <= 0.0f || Rect.h <= 0.0f)
			return;

		if(LogoTexture.IsValid() && !LogoTexture.IsNullTexture())
		{
			const float LogoSize = std::min(Rect.w, Rect.h) * 0.90f;
			const CUIRect LogoRect = {
				Rect.x + (Rect.w - LogoSize) * 0.5f,
				Rect.y + (Rect.h - LogoSize) * 0.5f,
				LogoSize,
				LogoSize};

			pGraphics->TextureSet(LogoTexture);
			pGraphics->QuadsBegin();
			pGraphics->SetColor(1.0f, 1.0f, 1.0f, 0.95f + 0.05f * HoverT);
			pGraphics->QuadsSetSubset(0.0f, 0.0f, 1.0f, 1.0f);
			const IGraphics::CQuadItem QuadItem(LogoRect.x, LogoRect.y, LogoRect.w, LogoRect.h);
			pGraphics->QuadsDrawTL(&QuadItem, 1);
			pGraphics->QuadsEnd();
			pGraphics->TextureClear();
		}
	}

	static float RelativeLuminance(const ColorRGBA &Color)
	{
		return Color.r * 0.2126f + Color.g * 0.7152f + Color.b * 0.0722f;
	}

	static ColorRGBA MixColor(const ColorRGBA &A, const ColorRGBA &B, float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);
		return ColorRGBA(
			A.r + (B.r - A.r) * t,
			A.g + (B.g - A.g) * t,
			A.b + (B.b - A.b) * t,
			A.a + (B.a - A.a) * t);
	}

	static ColorRGBA ToneColor(ColorRGBA Color, float LumaMult, float MinLuma, float MaxLuma)
	{
		Color.r = std::clamp(Color.r * LumaMult, 0.0f, 1.0f);
		Color.g = std::clamp(Color.g * LumaMult, 0.0f, 1.0f);
		Color.b = std::clamp(Color.b * LumaMult, 0.0f, 1.0f);
		const float Luma = RelativeLuminance(Color);
		if(Luma < MinLuma)
		{
			if(Luma > 0.001f)
			{
				const float Lift = MinLuma / Luma;
				Color.r = std::min(1.0f, Color.r * Lift);
				Color.g = std::min(1.0f, Color.g * Lift);
				Color.b = std::min(1.0f, Color.b * Lift);
			}
			else
			{
				Color.r = MinLuma;
				Color.g = MinLuma;
				Color.b = MinLuma;
			}
		}
		else if(Luma > MaxLuma && Luma > 0.001f)
		{
			const float DownScale = MaxLuma / Luma;
			Color.r *= DownScale;
			Color.g *= DownScale;
			Color.b *= DownScale;
		}
		Color.a = 1.0f;
		return Color;
	}

	static std::string BuildReferenceDigits(const std::string &Text)
	{
		std::string Ref = Text;
		for(char &c : Ref)
		{
			if(c >= '0' && c <= '9')
				c = '8';
		}
		return Ref;
	}

	static void ExtractCoverPalette(
		const unsigned char *pPixels,
		int W,
		int H,
		ColorRGBA &OutDominant,
		std::array<ColorRGBA, CMusicPlayer::MAX_VISUALIZER_BARS> &OutTop,
		std::array<ColorRGBA, CMusicPlayer::MAX_VISUALIZER_BARS> &OutBottom)
	{
		const int CropSize = std::min(W, H);
		const int CropX = (W - CropSize) / 2;
		const int CropY = (H - CropSize) / 2;

		double DomR = 0.0, DomG = 0.0, DomB = 0.0, DomW = 0.0;
		const int StepDom = std::max(1, (CropSize * CropSize) / 1024);
		for(int idx = 0; idx < CropSize * CropSize; idx += StepDom)
		{
			const int px = CropX + (idx % CropSize);
			const int py = CropY + (idx / CropSize);
			const size_t Offset = ((size_t)py * (size_t)W + (size_t)px) * 4u;
			const float R = (float)pPixels[Offset + 0] / 255.0f;
			const float G = (float)pPixels[Offset + 1] / 255.0f;
			const float B = (float)pPixels[Offset + 2] / 255.0f;
			const float A = (float)pPixels[Offset + 3] / 255.0f;
			if(A < 0.2f)
				continue;
			const float MaxC = std::max(R, std::max(G, B));
			const float MinC = std::min(R, std::min(G, B));
			const float Chroma = MaxC - MinC;
			const float Luma = R * 0.2126f + G * 0.7152f + B * 0.0722f;
			const float Weight = A * (0.28f + Chroma * 1.75f) * (0.35f + Luma * 0.65f);
			DomR += R * Weight;
			DomG += G * Weight;
			DomB += B * Weight;
			DomW += Weight;
		}
		if(DomW > 1e-6)
		{
			OutDominant = ToneColor(
				ColorRGBA((float)(DomR / DomW), (float)(DomG / DomW), (float)(DomB / DomW), 1.0f),
				1.18f,
				0.28f,
				0.92f);
		}
		else
		{
			OutDominant = ColorRGBA(0.62f, 0.52f, 0.92f, 1.0f);
		}

		std::array<ColorRGBA, CMusicPlayer::MAX_VISUALIZER_BARS> aRawTop{};
		std::array<ColorRGBA, CMusicPlayer::MAX_VISUALIZER_BARS> aRawBot{};
		const int NumCols = CMusicPlayer::MAX_VISUALIZER_BARS;

		for(int Col = 0; Col < NumCols; ++Col)
		{
			const int X0 = CropX + (CropSize * Col) / NumCols;
			const int X1 = CropX + std::max(X0 - CropX + 1, (CropSize * (Col + 1)) / NumCols);
			const int StepX = std::max(1, (X1 - X0) / 14);
			const int StepY = std::max(1, CropSize / 28);

			for(int Half = 0; Half < 2; ++Half)
			{
				const int Y0 = CropY + (Half == 0 ? 0 : (CropSize * 45) / 100);
				const int Y1 = CropY + (Half == 0 ? (CropSize * 55) / 100 : CropSize);
				double SumR = 0.0, SumG = 0.0, SumB = 0.0, SumW = 0.0;

				for(int y = Y0; y < Y1; y += StepY)
				{
					for(int x = X0; x < X1; x += StepX)
					{
						const size_t Offset = ((size_t)y * (size_t)W + (size_t)x) * 4u;
						const float R = (float)pPixels[Offset + 0] / 255.0f;
						const float G = (float)pPixels[Offset + 1] / 255.0f;
						const float B = (float)pPixels[Offset + 2] / 255.0f;
						const float A = (float)pPixels[Offset + 3] / 255.0f;
						if(A < 0.15f)
							continue;
						const float MaxC = std::max(R, std::max(G, B));
						const float MinC = std::min(R, std::min(G, B));
						const float Chroma = MaxC - MinC;
						const float Luma = R * 0.2126f + G * 0.7152f + B * 0.0722f;
						const float Weight = A * (0.25f + Chroma * 1.65f) * (0.30f + Luma * 0.70f);
						SumR += R * Weight;
						SumG += G * Weight;
						SumB += B * Weight;
						SumW += Weight;
					}
				}

				ColorRGBA Result = OutDominant;
				if(SumW > 1e-6)
				{
					float R = (float)(SumR / SumW);
					float G = (float)(SumG / SumW);
					float B = (float)(SumB / SumW);
					const float Gray = (R + G + B) / 3.0f;
					const float SatBoost = 1.20f;
					R = std::clamp(Gray + (R - Gray) * SatBoost, 0.0f, 1.0f);
					G = std::clamp(Gray + (G - Gray) * SatBoost, 0.0f, 1.0f);
					B = std::clamp(Gray + (B - Gray) * SatBoost, 0.0f, 1.0f);
					// Blend gently with cover accent while preserving natural column light/dark contrast
					Result = MixColor(ColorRGBA(R, G, B, 1.0f), OutDominant, 0.24f);
				}

				if(Half == 0)
					aRawTop[Col] = Result;
				else
					aRawBot[Col] = Result;
			}
		}

		// Smooth across neighbor columns and measure tonal contrast
		float MinColLuma = 1.0f;
		float MaxColLuma = 0.0f;
		for(int Col = 0; Col < NumCols; ++Col)
		{
			const int Prev = std::max(0, Col - 1);
			const int Next = std::min(NumCols - 1, Col + 1);
			ColorRGBA TopC(
				aRawTop[Prev].r * 0.20f + aRawTop[Col].r * 0.60f + aRawTop[Next].r * 0.20f,
				aRawTop[Prev].g * 0.20f + aRawTop[Col].g * 0.60f + aRawTop[Next].g * 0.20f,
				aRawTop[Prev].b * 0.20f + aRawTop[Col].b * 0.60f + aRawTop[Next].b * 0.20f,
				1.0f);
			ColorRGBA BotC(
				aRawBot[Prev].r * 0.20f + aRawBot[Col].r * 0.60f + aRawBot[Next].r * 0.20f,
				aRawBot[Prev].g * 0.20f + aRawBot[Col].g * 0.60f + aRawBot[Next].g * 0.20f,
				aRawBot[Prev].b * 0.20f + aRawBot[Col].b * 0.60f + aRawBot[Next].b * 0.20f,
				1.0f);

			TopC = ToneColor(TopC, 1.10f, 0.28f, 0.96f);
			BotC = ToneColor(BotC, 0.88f, 0.22f, 0.88f);
			OutTop[Col] = TopC;
			OutBottom[Col] = BotC;

			const float L = RelativeLuminance(TopC);
			MinColLuma = std::min(MinColLuma, L);
			MaxColLuma = std::max(MaxColLuma, L);
		}

		// If the artwork is nearly uniform in tone, add a harmonious tonal contour across bars
		if(MaxColLuma - MinColLuma < 0.14f)
		{
			for(int Col = 0; Col < NumCols; ++Col)
			{
				const float u = (float)Col / (float)std::max(1, NumCols - 1);
				const float Contour = 0.62f + 0.56f * (0.5f + 0.5f * std::sin(u * 3.14159265f * 1.35f - 0.40f));
				OutTop[Col] = ToneColor(OutTop[Col], Contour * 1.06f, 0.26f, 0.96f);
				OutBottom[Col] = ToneColor(OutBottom[Col], Contour * 0.78f, 0.20f, 0.84f);
			}
		}
	}

#if defined(CONF_FAMILY_WINDOWS)
	static const GUID kClsidWicImagingFactory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
	static const IID kIidWicImagingFactory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
	static const GUID kGuidWicPixelFormat32bppRgba = {0xf5c7ad2d, 0x6a8d, 0x43dd, {0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9}};

	struct IWinComUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) = 0;
		virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
		virtual ULONG STDMETHODCALLTYPE Release() = 0;
	};

	struct IWicBitmapSourceRaw : IWinComUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE GetSize(UINT *puiWidth, UINT *puiHeight) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetPixelFormat(GUID *pPixelFormat) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetResolution(double *pDpiX, double *pDpiY) = 0;
		virtual HRESULT STDMETHODCALLTYPE CopyPalette(void *pIPalette) = 0;
		virtual HRESULT STDMETHODCALLTYPE CopyPixels(const void *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) = 0;
	};

	struct IWicFormatConverterRaw : IWicBitmapSourceRaw
	{
		virtual HRESULT STDMETHODCALLTYPE Initialize(IWicBitmapSourceRaw *pISource, REFGUID dstFormat, DWORD dither, void *pIPalette, double alphaThresholdPercent, DWORD paletteTranslate) = 0;
	};

	struct IWicBitmapDecoderRaw : IWinComUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE QueryCapability(void *pIStream, DWORD *pdwCapability) = 0;
		virtual HRESULT STDMETHODCALLTYPE Initialize(void *pIStream, DWORD cacheOptions) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetContainerFormat(GUID *pguidContainerFormat) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetDecoderInfo(void **ppIDecoderInfo) = 0;
		virtual HRESULT STDMETHODCALLTYPE CopyPalette(void *pIPalette) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetMetadataQueryReader(void **ppIMetadataQueryReader) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetPreview(void **ppIBitmapSource) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetColorContexts(UINT cCount, void **ppIColorContexts, UINT *pcActualCount) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetThumbnail(void **ppIThumbnail) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetFrameCount(UINT *pCount) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetFrame(UINT index, IWicBitmapSourceRaw **ppIBitmapFrame) = 0;
	};

	struct IWicImagingFactoryRaw : IWinComUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromFilename(LPCWSTR wzFilename, const GUID *pguidVendor, DWORD dwDesiredAccess, DWORD metadataOptions, IWicBitmapDecoderRaw **ppIDecoder) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromStream(void *pIStream, const GUID *pguidVendor, DWORD metadataOptions, IWicBitmapDecoderRaw **ppIDecoder) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromFileHandle(ULONG_PTR hFile, const GUID *pguidVendor, DWORD metadataOptions, IWicBitmapDecoderRaw **ppIDecoder) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateComponentInfo(REFCLSID clsidComponent, void **ppIInfo) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateDecoder(REFGUID guidContainerFormat, const GUID *pguidVendor, IWicBitmapDecoderRaw **ppIDecoder) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateEncoder(REFGUID guidContainerFormat, const GUID *pguidVendor, void **ppIEncoder) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreatePalette(void **ppIPalette) = 0;
		virtual HRESULT STDMETHODCALLTYPE CreateFormatConverter(IWicFormatConverterRaw **ppIFormatConverter) = 0;
	};

	unsigned char *DecodeCoverImageWithWic(const uint8_t *pData, size_t DataSize, int &OutW, int &OutH)
	{
		OutW = 0;
		OutH = 0;
		if(!pData || DataSize == 0 || DataSize > 16u * 1024u * 1024u)
			return nullptr;

		HMODULE hOle32 = LoadLibraryW(L"ole32.dll");
		if(!hOle32)
			return nullptr;

		using PFN_CoInitializeEx = HRESULT(WINAPI *)(LPVOID, DWORD);
		using PFN_CoUninitialize = void(WINAPI *)();
		using PFN_CoCreateInstance = HRESULT(WINAPI *)(REFCLSID, void *, DWORD, REFIID, LPVOID *);
		using PFN_CreateStreamOnHGlobal = HRESULT(WINAPI *)(HGLOBAL, BOOL, void **);

		auto pCoInitializeEx = reinterpret_cast<PFN_CoInitializeEx>(GetProcAddress(hOle32, "CoInitializeEx"));
		auto pCoUninitialize = reinterpret_cast<PFN_CoUninitialize>(GetProcAddress(hOle32, "CoUninitialize"));
		auto pCoCreateInstance = reinterpret_cast<PFN_CoCreateInstance>(GetProcAddress(hOle32, "CoCreateInstance"));
		auto pCreateStreamOnHGlobal = reinterpret_cast<PFN_CreateStreamOnHGlobal>(GetProcAddress(hOle32, "CreateStreamOnHGlobal"));
		if(!pCoInitializeEx || !pCoUninitialize || !pCoCreateInstance || !pCreateStreamOnHGlobal)
		{
			FreeLibrary(hOle32);
			return nullptr;
		}

		const HRESULT HrInit = pCoInitializeEx(nullptr, 0x2); // COINIT_APARTMENTTHREADED
		const bool ShouldUninit = (HrInit == S_OK || HrInit == S_FALSE);
		if(FAILED(HrInit) && HrInit != RPC_E_CHANGED_MODE)
		{
			FreeLibrary(hOle32);
			return nullptr;
		}

		unsigned char *pResult = nullptr;
		IWicImagingFactoryRaw *pFactory = nullptr;
		IWinComUnknown *pStream = nullptr;
		IWicBitmapDecoderRaw *pDecoder = nullptr;
		IWicBitmapSourceRaw *pFrame = nullptr;
		IWicFormatConverterRaw *pConverter = nullptr;

		HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, DataSize);
		if(hMem)
		{
			void *pLocked = GlobalLock(hMem);
			if(pLocked)
			{
				std::memcpy(pLocked, pData, DataSize);
				GlobalUnlock(hMem);
			}
			if(FAILED(pCreateStreamOnHGlobal(hMem, TRUE, reinterpret_cast<void **>(&pStream))) || !pStream)
			{
				GlobalFree(hMem);
				pStream = nullptr;
			}
		}

		if(pStream &&
			SUCCEEDED(pCoCreateInstance(kClsidWicImagingFactory, nullptr, 1 /* CLSCTX_INPROC_SERVER */, kIidWicImagingFactory, reinterpret_cast<void **>(&pFactory))) && pFactory &&
			SUCCEEDED(pFactory->CreateDecoderFromStream(pStream, nullptr, 0 /* WICDecodeMetadataCacheOnDemand */, &pDecoder)) && pDecoder &&
			SUCCEEDED(pDecoder->GetFrame(0, &pFrame)) && pFrame &&
			SUCCEEDED(pFactory->CreateFormatConverter(&pConverter)) && pConverter)
		{
			UINT Width = 0;
			UINT Height = 0;
			if(SUCCEEDED(pConverter->Initialize(pFrame, kGuidWicPixelFormat32bppRgba, 0, nullptr, 0.0, 0)) &&
				SUCCEEDED(pConverter->GetSize(&Width, &Height)) &&
				Width > 0 && Height > 0 && Width <= 4096 && Height <= 4096)
			{
				const size_t Stride = static_cast<size_t>(Width) * 4u;
				const size_t BufSize = Stride * static_cast<size_t>(Height);
				unsigned char *pBuf = static_cast<unsigned char *>(std::malloc(BufSize));
				if(pBuf)
				{
					if(SUCCEEDED(pConverter->CopyPixels(nullptr, static_cast<UINT>(Stride), static_cast<UINT>(BufSize), pBuf)))
					{
						OutW = static_cast<int>(Width);
						OutH = static_cast<int>(Height);
						pResult = pBuf;
					}
					else
					{
						std::free(pBuf);
					}
				}
			}
		}

		if(pConverter)
			pConverter->Release();
		if(pFrame)
			pFrame->Release();
		if(pDecoder)
			pDecoder->Release();
		if(pFactory)
			pFactory->Release();
		if(pStream)
			pStream->Release();
		if(ShouldUninit)
			pCoUninitialize();
		FreeLibrary(hOle32);
		return pResult;
	}
#endif

	unsigned char *DecodeCoverImageRgba(const uint8_t *pData, size_t DataSize, int &OutW, int &OutH)
	{
		OutW = 0;
		OutH = 0;
		if(!pData || DataSize == 0)
			return nullptr;

		int Comp = 0;
		unsigned char *pPixels = stbi_load_from_memory(pData, static_cast<int>(DataSize), &OutW, &OutH, &Comp, STBI_rgb_alpha);
		if(pPixels && OutW > 0 && OutH > 0)
			return pPixels;
		if(pPixels)
			stbi_image_free(pPixels);
		OutW = 0;
		OutH = 0;

#if defined(CONF_FAMILY_WINDOWS)
		return DecodeCoverImageWithWic(pData, DataSize, OutW, OutH);
#else
		return nullptr;
#endif
	}

#if defined(CONF_FAMILY_WINDOWS)
	struct SWindowTrackCandidate
	{
		std::string m_Title;
		std::string m_Artist;
		std::string m_Source;
		bool m_Playing = false;
		bool m_Valid = false;
		int m_Priority = 999;
	};

	static void StripSubstrAll(std::string &Text, const char *pSub)
	{
		const size_t SubLen = std::strlen(pSub);
		if(SubLen == 0)
			return;
		size_t Pos = 0;
		while((Pos = Text.find(pSub, Pos)) != std::string::npos)
			Text.erase(Pos, SubLen);
	}

	static std::string Trim(const std::string &s)
	{
		std::string Clean = s;
		StripSubstrAll(Clean, "\xE2\x80\x8B"); // Zero-width space (Microsoft Edge tabs)
		StripSubstrAll(Clean, "\xEF\xBB\xBF");
		size_t Start = Clean.find_first_not_of(" \t\r\n");
		if(Start == std::string::npos)
			return "";
		size_t End = Clean.find_last_not_of(" \t\r\n");
		Clean = Clean.substr(Start, End - Start + 1);
		while(!Clean.empty() && (Clean.front() == '-' || Clean.front() == '|' || Clean.front() == ':'))
		{
			Clean.erase(Clean.begin());
			Start = Clean.find_first_not_of(" \t\r\n");
			if(Start == std::string::npos)
				return "";
			Clean.erase(0, Start);
		}
		while(!Clean.empty() && (Clean.back() == '-' || Clean.back() == '|' || Clean.back() == ':'))
		{
			Clean.pop_back();
			End = Clean.find_last_not_of(" \t\r\n");
			if(End == std::string::npos)
				return "";
			Clean.erase(End + 1);
		}
		return Clean;
	}

	static void ReplaceAllStr(std::string &Text, const char *pFrom, const char *pTo)
	{
		const size_t FromLen = std::strlen(pFrom);
		const size_t ToLen = std::strlen(pTo);
		size_t Pos = 0;
		while((Pos = Text.find(pFrom, Pos)) != std::string::npos)
		{
			Text.replace(Pos, FromLen, pTo);
			Pos += ToLen;
		}
	}

	static std::string CleanSearchTerm(const std::string &Term)
	{
		std::string Result = Trim(Term);
		ReplaceAllStr(Result, "\xE2\x80\x93", "-"); // En-dash
		ReplaceAllStr(Result, "\xE2\x80\x94", "-"); // Em-dash

		// Strip YouTube Music "- Topic" channel suffix from artist names
		const size_t TopicPos = Result.rfind(" - Topic");
		if(TopicPos != std::string::npos && TopicPos + 8 == Result.size())
			Result.erase(TopicPos);

		static const char *s_aRemoveTags[] = {
			"(official video)", "[official video]", "(official music video)", "[official music video]",
			"(official lyric video)", "[official lyric video]", "(official visualizer)", "[official visualizer]",
			"(official audio)", "[official audio]", "(official)", "[official]", "(lyrics)", "[lyrics]",
			"(lyric video)", "[lyric video]", "(audio)", "[audio]", "(video)", "[video]",
			"(clip officiel)", "(remastered)", "(explicit)", "[explicit]", "(clean)", "[clean]",
			"(hd)", "[hd]", "(4k)", "[4k]", "(visualizer)", "[visualizer]", "(live)", "[live]"
		};
		std::string Lower = Result;
		std::transform(Lower.begin(), Lower.end(), Lower.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
		for(const char *pTag : s_aRemoveTags)
		{
			size_t Pos = Lower.find(pTag);
			while(Pos != std::string::npos)
			{
				Result.erase(Pos, std::strlen(pTag));
				Lower.erase(Pos, std::strlen(pTag));
				Pos = Lower.find(pTag);
			}
		}

		// Strip "(feat. ...)" / "[feat. ...]" / "(ft. ...)" / "(prod. ...)" parentheticals
		static const char *s_aFeaturedPrefixes[] = {"(feat.", "[feat.", "(ft.", "[ft.", "(prod.", "[prod."};
		for(const char *pPrefix : s_aFeaturedPrefixes)
		{
			size_t OpenPos = Lower.find(pPrefix);
			if(OpenPos != std::string::npos)
			{
				const char CloseChar = (pPrefix[0] == '(') ? ')' : ']';
				const size_t ClosePos = Lower.find(CloseChar, OpenPos);
				if(ClosePos != std::string::npos)
				{
					Result.erase(OpenPos, ClosePos - OpenPos + 1);
					Lower.erase(OpenPos, ClosePos - OpenPos + 1);
				}
			}
		}

		// Collapse extra internal whitespace
		std::string Collapsed;
		Collapsed.reserve(Result.size());
		bool PrevSpace = false;
		for(char c : Result)
		{
			if(c == ' ' || c == '\t')
			{
				if(!PrevSpace)
					Collapsed.push_back(' ');
				PrevSpace = true;
			}
			else
			{
				Collapsed.push_back(c);
				PrevSpace = false;
			}
		}
		return Trim(Collapsed);
	}

	static bool SplitArtistAndTitle(const std::string &Text, std::string &OutArtist, std::string &OutTitle)
	{
		static const char *s_aSeps[] = {" - ", " \xE2\x80\x93 ", " \xE2\x80\x94 ", " \xE2\x80\xA2 "};
		for(const char *pSep : s_aSeps)
		{
			const size_t Pos = Text.find(pSep);
			if(Pos != std::string::npos)
			{
				OutArtist = Trim(Text.substr(0, Pos));
				OutTitle = Trim(Text.substr(Pos + std::strlen(pSep)));
				if(!OutTitle.empty())
					return true;
			}
		}
		return false;
	}

	static std::string FriendlySourceName(const std::string &AppId)
	{
		std::string Lower = AppId;
		std::transform(Lower.begin(), Lower.end(), Lower.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
		if(Lower.find("spotify") != std::string::npos)
			return "Spotify";
		if(Lower.find("chrome") != std::string::npos)
			return "Chrome";
		if(Lower.find("msedge") != std::string::npos || Lower.find("edge") != std::string::npos)
			return "Edge";
		if(Lower.find("opera") != std::string::npos)
			return "Opera";
		if(Lower.find("brave") != std::string::npos)
			return "Brave";
		if(Lower.find("firefox") != std::string::npos)
			return "Firefox";
		if(Lower.find("vivaldi") != std::string::npos)
			return "Vivaldi";
		if(Lower.find("applemusic") != std::string::npos || Lower.find("itunes") != std::string::npos)
			return "Apple Music";
		if(Lower.find("vlc") != std::string::npos)
			return "VLC";
		if(Lower.find("foobar") != std::string::npos)
			return "foobar2000";
		return "Media";
	}

	static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam)
	{
		if(!IsWindowVisible(hwnd))
			return TRUE;

		wchar_t aTitleW[512];
		int Length = GetWindowTextW(hwnd, aTitleW, sizeof(aTitleW) / sizeof(wchar_t));
		if(Length <= 0)
			return TRUE;

		char aTitleUtf8[1024];
		if(WideCharToMultiByte(CP_UTF8, 0, aTitleW, -1, aTitleUtf8, sizeof(aTitleUtf8), nullptr, nullptr) <= 0)
			return TRUE;

		DWORD ProcessId = 0;
		GetWindowThreadProcessId(hwnd, &ProcessId);
		if(ProcessId == 0 || ProcessId == GetCurrentProcessId())
			return TRUE;

		HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, ProcessId);
		char aProcessName[MAX_PATH] = {0};
		if(hProcess)
		{
			DWORD ProcNameSize = sizeof(aProcessName);
			QueryFullProcessImageNameA(hProcess, 0, aProcessName, &ProcNameSize);
			CloseHandle(hProcess);
		}

		std::string ProcessBase(aProcessName);
		size_t SlashPos = ProcessBase.find_last_of("\\/");
		if(SlashPos != std::string::npos)
			ProcessBase = ProcessBase.substr(SlashPos + 1);
		std::transform(ProcessBase.begin(), ProcessBase.end(), ProcessBase.begin(), ::tolower);

		std::string TitleStr = aTitleUtf8;
		StripSubstrAll(TitleStr, "\xE2\x80\x8B");
		auto *pCandidates = reinterpret_cast<std::vector<SWindowTrackCandidate> *>(lParam);

		// 1. Spotify desktop
		if(ProcessBase.find("spotify") != std::string::npos)
		{
			std::string Artist, Title;
			if(TitleStr != "Spotify" && TitleStr != "Spotify Free" && TitleStr != "Spotify Premium" && SplitArtistAndTitle(TitleStr, Artist, Title))
			{
				SWindowTrackCandidate c;
				c.m_Artist = Artist;
				c.m_Title = Title;
				c.m_Source = "Spotify";
				c.m_Playing = true;
				c.m_Valid = true;
				c.m_Priority = 1;
				pCandidates->push_back(c);
			}
			else if(TitleStr == "Spotify" || TitleStr == "Spotify Free" || TitleStr == "Spotify Premium")
			{
				SWindowTrackCandidate c;
				c.m_Title = "Falconia Client";
				c.m_Artist = "Spotify (Paused)";
				c.m_Source = "Spotify";
				c.m_Playing = false;
				c.m_Valid = true;
				c.m_Priority = 5;
				pCandidates->push_back(c);
			}
		}
		// 2. YouTube / YouTube Music / SoundCloud / Spotify Web in Browser
		else if(ProcessBase.find("chrome") != std::string::npos ||
			ProcessBase.find("edge") != std::string::npos ||
			ProcessBase.find("brave") != std::string::npos ||
			ProcessBase.find("firefox") != std::string::npos ||
			ProcessBase.find("opera") != std::string::npos ||
			ProcessBase.find("vivaldi") != std::string::npos)
		{
			const bool IsMediaTab =
				TitleStr.find("YouTube") != std::string::npos ||
				TitleStr.find("SoundCloud") != std::string::npos ||
				TitleStr.find("Spotify") != std::string::npos;
			if(IsMediaTab)
			{
				std::string Clean = TitleStr;
				static const char *s_aSiteSuffixes[] = {
					" - YouTube Music", " - YouTube", " - SoundCloud", " | Spotify", nullptr
				};
				bool StrippedSite = false;
				for(int i = 0; s_aSiteSuffixes[i]; ++i)
				{
					const size_t p = Clean.rfind(s_aSiteSuffixes[i]);
					if(p != std::string::npos)
					{
						Clean = Clean.substr(0, p);
						StrippedSite = true;
						break;
					}
				}
				if(!StrippedSite)
				{
					static const char *s_aBrowserSuffixes[] = {
						" - Google Chrome", " - Microsoft Edge", " - Brave", " - Mozilla Firefox",
						" - Opera GX", " - Opera", " - Vivaldi", nullptr
					};
					for(int i = 0; s_aBrowserSuffixes[i]; ++i)
					{
						const size_t p = Clean.rfind(s_aBrowserSuffixes[i]);
						if(p != std::string::npos)
							Clean = Clean.substr(0, p);
					}
				}
				Clean = Trim(Clean);

				if(!Clean.empty() && Clean != "YouTube" && Clean != "YouTube Music" && Clean != "Spotify")
				{
					SWindowTrackCandidate c;
					c.m_Source = "YouTube / Web";
					if(!SplitArtistAndTitle(Clean, c.m_Artist, c.m_Title))
					{
						c.m_Artist = "YouTube";
						c.m_Title = Clean;
					}
					c.m_Playing = true;
					c.m_Valid = true;
					c.m_Priority = 3;
					pCandidates->push_back(c);
				}
			}
		}
		// 3. VLC / Foobar2000
		else if(ProcessBase.find("vlc") != std::string::npos)
		{
			std::string Clean = TitleStr;
			size_t p = Clean.rfind(" - VLC media player");
			if(p != std::string::npos)
				Clean = Clean.substr(0, p);
			Clean = Trim(Clean);
			if(!Clean.empty() && Clean != "VLC media player")
			{
				SWindowTrackCandidate c;
				c.m_Source = "VLC";
				if(!SplitArtistAndTitle(Clean, c.m_Artist, c.m_Title))
				{
					c.m_Artist = "VLC";
					c.m_Title = Clean;
				}
				c.m_Playing = true;
				c.m_Valid = true;
				c.m_Priority = 4;
				pCandidates->push_back(c);
			}
		}
		else if(ProcessBase.find("foobar2000") != std::string::npos)
		{
			std::string Clean = TitleStr;
			size_t p = Clean.rfind(" [foobar2000]");
			if(p != std::string::npos)
				Clean = Clean.substr(0, p);
			Clean = Trim(Clean);
			if(!Clean.empty())
			{
				SWindowTrackCandidate c;
				c.m_Source = "foobar2000";
				if(!SplitArtistAndTitle(Clean, c.m_Artist, c.m_Title))
				{
					c.m_Artist = "foobar2000";
					c.m_Title = Clean;
				}
				c.m_Playing = true;
				c.m_Valid = true;
				c.m_Priority = 4;
				pCandidates->push_back(c);
			}
		}

		return TRUE;
	}

	static void SendMediaKey(BYTE VirtualKey)
	{
		INPUT inputs[2] = {};
		inputs[0].type = INPUT_KEYBOARD;
		inputs[0].ki.wVk = VirtualKey;
		inputs[1].type = INPUT_KEYBOARD;
		inputs[1].ki.wVk = VirtualKey;
		inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
		SendInput(2, inputs, sizeof(INPUT));
	}
#endif
}

#if defined(CONF_FAMILY_WINDOWS)
class CMusicPlayer::CSmtcMonitor
{
public:
	struct SSnapshot
	{
		bool m_HasSession = false;
		bool m_Playing = false;
		std::string m_Title;
		std::string m_Artist;
		std::string m_Album;
		std::string m_Source;
		int64_t m_PositionMs = 0;
		int64_t m_DurationMs = 0;
		std::string m_ThumbTrackKey;
		std::vector<uint8_t> m_vThumbBytes;
	};

	CSmtcMonitor()
	{
		m_StopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		m_WorkerThread = std::thread([this]() { ThreadMain(); });
	}

	~CSmtcMonitor()
	{
		if(m_StopEvent)
			SetEvent(m_StopEvent);
		if(m_WorkerThread.joinable())
			m_WorkerThread.join();
		if(m_StopEvent)
		{
			CloseHandle(m_StopEvent);
			m_StopEvent = nullptr;
		}
	}

	bool GetSnapshot(SSnapshot &OutSnapshot, const std::string &SkipThumbForKey)
	{
		std::lock_guard<std::mutex> Lock(m_Mutex);
		if(!m_Snapshot.m_HasSession || m_Snapshot.m_Title.empty())
			return false;
		OutSnapshot.m_HasSession = m_Snapshot.m_HasSession;
		OutSnapshot.m_Playing = m_Snapshot.m_Playing;
		OutSnapshot.m_Title = m_Snapshot.m_Title;
		OutSnapshot.m_Artist = m_Snapshot.m_Artist;
		OutSnapshot.m_Album = m_Snapshot.m_Album;
		OutSnapshot.m_Source = m_Snapshot.m_Source;
		OutSnapshot.m_PositionMs = m_Snapshot.m_PositionMs;
		OutSnapshot.m_DurationMs = m_Snapshot.m_DurationMs;
		OutSnapshot.m_ThumbTrackKey = m_Snapshot.m_ThumbTrackKey;
		if(SkipThumbForKey.empty() || m_Snapshot.m_ThumbTrackKey != SkipThumbForKey)
			OutSnapshot.m_vThumbBytes = m_Snapshot.m_vThumbBytes;
		else
			OutSnapshot.m_vThumbBytes.clear();
		return true;
	}

private:
	using SmtcHString = void *;
	struct SmtcHStringHeader
	{
		union
		{
			void *Reserved1;
			char Reserved2[24];
		} Reserved;
	};

	using PFN_RoInitialize = HRESULT(WINAPI *)(int);
	using PFN_RoUninitialize = void(WINAPI *)();
	using PFN_RoGetActivationFactory = HRESULT(WINAPI *)(SmtcHString, REFIID, void **);
	using PFN_WindowsCreateStringReference = HRESULT(WINAPI *)(PCWSTR, UINT32, SmtcHStringHeader *, SmtcHString *);
	using PFN_WindowsGetStringRawBuffer = PCWSTR(WINAPI *)(SmtcHString, UINT32 *);
	using PFN_WindowsDeleteString = HRESULT(WINAPI *)(SmtcHString);

	struct ISmtcUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) = 0;
		virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
		virtual ULONG STDMETHODCALLTYPE Release() = 0;
	};

	struct ISmtcInspectable : ISmtcUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE GetIids(ULONG *iidCount, IID **iids) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetRuntimeClassName(SmtcHString *className) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetTrustLevel(int *trustLevel) = 0;
	};

	struct ISmtcAsyncInfo : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_Id(UINT32 *id) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Status(int *status) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_ErrorCode(HRESULT *errorCode) = 0;
		virtual HRESULT STDMETHODCALLTYPE Cancel() = 0;
		virtual HRESULT STDMETHODCALLTYPE Close() = 0;
	};

	struct ISmtcAsyncOpPtr : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE put_Completed(void *handler) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Completed(void **handler) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetResults(void **results) = 0;
	};

	struct ISmtcVectorViewPtr : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE GetAt(UINT32 index, void **item) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Size(UINT32 *size) = 0;
	};

	struct ISmtcManagerStatics : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE RequestAsync(void **operation) = 0;
	};

	struct ISmtcManager : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE GetCurrentSession(void **session) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetSessions(void **sessions) = 0;
	};

	struct ISmtcSession : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_SourceAppUserModelId(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE TryGetMediaPropertiesAsync(void **operation) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetTimelineProperties(void **value) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetPlaybackInfo(void **value) = 0;
	};

	struct ISmtcMediaProps : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_Title(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Subtitle(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_AlbumArtist(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Artist(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_AlbumTitle(SmtcHString *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_TrackNumber(INT32 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Genres(void **value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_AlbumTrackCount(INT32 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_PlaybackType(void **value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Thumbnail(void **value) = 0;
	};

	struct ISmtcPlaybackInfo : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_Controls(void **value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_PlaybackStatus(int *value) = 0;
	};

	struct ISmtcTimelineProps : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_StartTime(INT64 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_EndTime(INT64 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_MinSeekTime(INT64 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_MaxSeekTime(INT64 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Position(INT64 *value) = 0;
	};

	struct ISmtcStreamRef : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE OpenReadAsync(void **operation) = 0;
	};

	struct ISmtcRandomAccessStream : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_Size(UINT64 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE put_Size(UINT64 value) = 0;
		virtual HRESULT STDMETHODCALLTYPE GetInputStreamAt(UINT64 position, void **stream) = 0;
	};

	struct ISmtcInputStream : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE ReadAsync(void *buffer, UINT32 count, int options, void **operation) = 0;
	};

	struct ISmtcBufferFactory : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE Create(UINT32 capacity, void **value) = 0;
	};

	struct ISmtcBuffer : ISmtcInspectable
	{
		virtual HRESULT STDMETHODCALLTYPE get_Capacity(UINT32 *value) = 0;
		virtual HRESULT STDMETHODCALLTYPE get_Length(UINT32 *value) = 0;
	};

	struct ISmtcBufferByteAccess : ISmtcUnknown
	{
		virtual HRESULT STDMETHODCALLTYPE Buffer(BYTE **value) = 0;
	};

	template<typename T>
	struct TRef
	{
		T *Ptr = nullptr;
		~TRef()
		{
			if(Ptr)
				Ptr->Release();
		}
		void Reset()
		{
			if(Ptr)
			{
				Ptr->Release();
				Ptr = nullptr;
			}
		}
	};

	static std::string HStringToUtf8(SmtcHString Str, PFN_WindowsGetStringRawBuffer pGetBuf, PFN_WindowsDeleteString pDel)
	{
		if(!Str)
			return {};
		UINT32 Len = 0;
		PCWSTR pWide = pGetBuf(Str, &Len);
		std::string Out;
		if(pWide && Len > 0)
		{
			int Need = WideCharToMultiByte(CP_UTF8, 0, pWide, static_cast<int>(Len), nullptr, 0, nullptr, nullptr);
			if(Need > 0)
			{
				Out.resize(static_cast<size_t>(Need));
				WideCharToMultiByte(CP_UTF8, 0, pWide, static_cast<int>(Len), Out.data(), Need, nullptr, nullptr);
			}
		}
		pDel(Str);
		return Out;
	}

	bool WaitAsyncOp(ISmtcUnknown *pUnk, int TimeoutMs)
	{
		if(!pUnk)
			return false;
		static const IID kIID_AsyncInfo = {0x00000036, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
		TRef<ISmtcAsyncInfo> Info;
		if(FAILED(pUnk->QueryInterface(kIID_AsyncInfo, reinterpret_cast<void **>(&Info.Ptr))) || !Info.Ptr)
			return false;
		const ULONGLONG Start = GetTickCount64();
		int Status = 0;
		while(WaitForSingleObject(m_StopEvent, 0) != WAIT_OBJECT_0)
		{
			if(FAILED(Info.Ptr->get_Status(&Status)))
				return false;
			if(Status != 0)
				return Status == 1;
			if(static_cast<int>(GetTickCount64() - Start) >= TimeoutMs)
				return false;
			if(WaitForSingleObject(m_StopEvent, 2) == WAIT_OBJECT_0)
				return false;
		}
		return false;
	}

	void ThreadMain()
	{
		HMODULE hCombase = LoadLibraryW(L"combase.dll");
		if(!hCombase)
			return;

		auto pRoInitialize = reinterpret_cast<PFN_RoInitialize>(GetProcAddress(hCombase, "RoInitialize"));
		auto pRoUninitialize = reinterpret_cast<PFN_RoUninitialize>(GetProcAddress(hCombase, "RoUninitialize"));
		auto pRoGetActivationFactory = reinterpret_cast<PFN_RoGetActivationFactory>(GetProcAddress(hCombase, "RoGetActivationFactory"));
		auto pCreateStrRef = reinterpret_cast<PFN_WindowsCreateStringReference>(GetProcAddress(hCombase, "WindowsCreateStringReference"));
		auto pGetStrBuf = reinterpret_cast<PFN_WindowsGetStringRawBuffer>(GetProcAddress(hCombase, "WindowsGetStringRawBuffer"));
		auto pDelStr = reinterpret_cast<PFN_WindowsDeleteString>(GetProcAddress(hCombase, "WindowsDeleteString"));

		if(!pRoInitialize || !pRoGetActivationFactory || !pCreateStrRef || !pGetStrBuf || !pDelStr)
		{
			FreeLibrary(hCombase);
			return;
		}

		const HRESULT HrRo = pRoInitialize(1); // RO_INIT_MULTITHREADED
		if(FAILED(HrRo) && HrRo != RPC_E_CHANGED_MODE)
		{
			FreeLibrary(hCombase);
			return;
		}

		static const IID kIID_ManagerStatics = {0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}};
		static const IID kIID_Manager = {0xcace8eac, 0xe86e, 0x504a, {0xab, 0x31, 0x5f, 0xf8, 0xff, 0x1b, 0xce, 0x49}};
		static const IID kIID_Session = {0x7148c835, 0x9b14, 0x5ae2, {0xab, 0x85, 0xdc, 0x9b, 0x1c, 0x14, 0xe1, 0xa8}};
		static const IID kIID_MediaProps = {0x68856cf6, 0xadb4, 0x54b2, {0xac, 0x16, 0x05, 0x83, 0x79, 0x07, 0xac, 0xb6}};
		static const IID kIID_PlaybackInfo = {0x94b4b6cf, 0xe8ba, 0x51ad, {0x87, 0xa7, 0xc1, 0x0a, 0xde, 0x10, 0x61, 0x27}};
		static const IID kIID_TimelineProps = {0xede34136, 0x6f25, 0x588d, {0x8e, 0xcf, 0xea, 0x5b, 0x67, 0x35, 0xaa, 0xa5}};
		static const IID kIID_StreamRef = {0x33ee3134, 0x1dd6, 0x4e3a, {0x80, 0x67, 0xd1, 0xc1, 0x62, 0xe8, 0x64, 0x2b}};
		static const IID kIID_RandomAccessStream = {0x905a0fe1, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
		static const IID kIID_InputStream = {0x905a0fe2, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
		static const IID kIID_BufferFactory = {0x71af914d, 0xc10f, 0x484b, {0xbc, 0x50, 0x14, 0xbc, 0x62, 0x3b, 0x3a, 0x27}};
		static const IID kIID_Buffer = {0x905a0fe0, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
		static const IID kIID_BufferByteAccess = {0x905a0fef, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
		static const IID kIID_AsyncOpManager = {0x3eec115e, 0x7346, 0x5c27, {0x8c, 0x5f, 0xda, 0x78, 0x51, 0x4a, 0x27, 0x7b}};
		static const IID kIID_VectorViewSessions = {0x9b2672da, 0x5088, 0x5a1d, {0xac, 0xd9, 0xa3, 0xfc, 0x5e, 0xf1, 0xcf, 0xa4}};
		static const IID kIID_AsyncOpMediaProps = {0xb185e6f3, 0xe0d8, 0x51cb, {0x91, 0x3f, 0xc9, 0x8d, 0x48, 0xc9, 0x3c, 0x46}};
		static const IID kIID_AsyncOpStream = {0xc4a57c5e, 0x32b0, 0x55b3, {0xad, 0x13, 0xce, 0x1c, 0x23, 0x04, 0x1e, 0xd6}};

		auto ReadThumbBytes = [&](ISmtcMediaProps *pProps) -> std::vector<uint8_t> {
			std::vector<uint8_t> Result;
			TRef<ISmtcUnknown> ThumbUnk;
			if(FAILED(pProps->get_Thumbnail(reinterpret_cast<void **>(&ThumbUnk.Ptr))) || !ThumbUnk.Ptr)
				return Result;

			TRef<ISmtcStreamRef> Ref;
			if(FAILED(ThumbUnk.Ptr->QueryInterface(kIID_StreamRef, reinterpret_cast<void **>(&Ref.Ptr))) || !Ref.Ptr)
				return Result;

			TRef<ISmtcUnknown> OpenOpUnk;
			if(FAILED(Ref.Ptr->OpenReadAsync(reinterpret_cast<void **>(&OpenOpUnk.Ptr))) || !WaitAsyncOp(OpenOpUnk.Ptr, 1500))
				return Result;

			TRef<ISmtcAsyncOpPtr> OpenOp;
			if(FAILED(OpenOpUnk.Ptr->QueryInterface(kIID_AsyncOpStream, reinterpret_cast<void **>(&OpenOp.Ptr))) || !OpenOp.Ptr)
				return Result;

			TRef<ISmtcUnknown> StreamUnk;
			if(FAILED(OpenOp.Ptr->GetResults(reinterpret_cast<void **>(&StreamUnk.Ptr))) || !StreamUnk.Ptr)
				return Result;

			TRef<ISmtcRandomAccessStream> Ras;
			if(FAILED(StreamUnk.Ptr->QueryInterface(kIID_RandomAccessStream, reinterpret_cast<void **>(&Ras.Ptr))) || !Ras.Ptr)
				return Result;

			UINT64 Size = 0;
			if(FAILED(Ras.Ptr->get_Size(&Size)) || Size == 0 || Size > 4u * 1024u * 1024u)
				return Result;

			TRef<ISmtcUnknown> InUnk;
			if(FAILED(Ras.Ptr->GetInputStreamAt(0, reinterpret_cast<void **>(&InUnk.Ptr))) || !InUnk.Ptr)
				return Result;

			TRef<ISmtcInputStream> InStream;
			if(FAILED(InUnk.Ptr->QueryInterface(kIID_InputStream, reinterpret_cast<void **>(&InStream.Ptr))) || !InStream.Ptr)
				return Result;

			const wchar_t *pBufCls = L"Windows.Storage.Streams.Buffer";
			SmtcHStringHeader BufHdr{};
			SmtcHString hBufCls = nullptr;
			if(FAILED(pCreateStrRef(pBufCls, static_cast<UINT32>(wcslen(pBufCls)), &BufHdr, &hBufCls)))
				return Result;

			TRef<ISmtcBufferFactory> BufFactory;
			if(FAILED(pRoGetActivationFactory(hBufCls, kIID_BufferFactory, reinterpret_cast<void **>(&BufFactory.Ptr))) || !BufFactory.Ptr)
				return Result;

			TRef<ISmtcUnknown> BufUnk;
			if(FAILED(BufFactory.Ptr->Create(static_cast<UINT32>(Size), reinterpret_cast<void **>(&BufUnk.Ptr))) || !BufUnk.Ptr)
				return Result;

			TRef<ISmtcUnknown> ReadOpUnk;
			if(FAILED(InStream.Ptr->ReadAsync(BufUnk.Ptr, static_cast<UINT32>(Size), 0, reinterpret_cast<void **>(&ReadOpUnk.Ptr))) || !WaitAsyncOp(ReadOpUnk.Ptr, 1500))
				return Result;

			TRef<ISmtcBuffer> Buf;
			TRef<ISmtcBufferByteAccess> ByteAccess;
			UINT32 ReadLen = 0;
			BYTE *pRaw = nullptr;
			if(SUCCEEDED(BufUnk.Ptr->QueryInterface(kIID_Buffer, reinterpret_cast<void **>(&Buf.Ptr))) && Buf.Ptr &&
				SUCCEEDED(Buf.Ptr->get_Length(&ReadLen)) && ReadLen > 0 && ReadLen <= Size &&
				SUCCEEDED(BufUnk.Ptr->QueryInterface(kIID_BufferByteAccess, reinterpret_cast<void **>(&ByteAccess.Ptr))) && ByteAccess.Ptr &&
				SUCCEEDED(ByteAccess.Ptr->Buffer(&pRaw)) && pRaw)
			{
				Result.assign(pRaw, pRaw + ReadLen);
			}
			return Result;
		};

		TRef<ISmtcManager> Manager;
		std::string LastThumbKey;
		std::vector<uint8_t> CachedThumb;

		while(WaitForSingleObject(m_StopEvent, 0) != WAIT_OBJECT_0)
		{
			if(!Manager.Ptr)
			{
				const wchar_t *pCls = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";
				SmtcHStringHeader Hdr{};
				SmtcHString hCls = nullptr;
				if(SUCCEEDED(pCreateStrRef(pCls, static_cast<UINT32>(wcslen(pCls)), &Hdr, &hCls)))
				{
					TRef<ISmtcManagerStatics> Statics;
					if(SUCCEEDED(pRoGetActivationFactory(hCls, kIID_ManagerStatics, reinterpret_cast<void **>(&Statics.Ptr))) && Statics.Ptr)
					{
						TRef<ISmtcUnknown> ReqOpUnk;
						if(SUCCEEDED(Statics.Ptr->RequestAsync(reinterpret_cast<void **>(&ReqOpUnk.Ptr))) && WaitAsyncOp(ReqOpUnk.Ptr, 1500))
						{
							TRef<ISmtcAsyncOpPtr> ReqOp;
							if(SUCCEEDED(ReqOpUnk.Ptr->QueryInterface(kIID_AsyncOpManager, reinterpret_cast<void **>(&ReqOp.Ptr))) && ReqOp.Ptr)
							{
								TRef<ISmtcUnknown> MgrUnk;
								if(SUCCEEDED(ReqOp.Ptr->GetResults(reinterpret_cast<void **>(&MgrUnk.Ptr))) && MgrUnk.Ptr)
									MgrUnk.Ptr->QueryInterface(kIID_Manager, reinterpret_cast<void **>(&Manager.Ptr));
							}
						}
					}
				}
			}

			SSnapshot NextSnap;
			if(Manager.Ptr)
			{
				TRef<ISmtcUnknown> CurSessUnk;
				Manager.Ptr->GetCurrentSession(reinterpret_cast<void **>(&CurSessUnk.Ptr));

				TRef<ISmtcUnknown> SessListUnk;
				TRef<ISmtcVectorViewPtr> SessVec;
				UINT32 NumSessions = 0;
				if(SUCCEEDED(Manager.Ptr->GetSessions(reinterpret_cast<void **>(&SessListUnk.Ptr))) && SessListUnk.Ptr &&
					SUCCEEDED(SessListUnk.Ptr->QueryInterface(kIID_VectorViewSessions, reinterpret_cast<void **>(&SessVec.Ptr))) && SessVec.Ptr)
				{
					SessVec.Ptr->get_Size(&NumSessions);
				}

				struct SEvalSession
				{
					TRef<ISmtcSession> Session;
					bool Playing = false;
					bool IsCurrent = false;
					int PlaybackStatus = 0;
					std::string AppId;
					std::string Title;
					std::string Artist;
					std::string Album;
					int64_t PosMs = 0;
					int64_t DurMs = 0;
				};

				SEvalSession Best;
				int BestScore = -1;

				auto TryEval = [&](ISmtcUnknown *pUnk, bool IsCurrentHint) {
					if(!pUnk)
						return;
					TRef<ISmtcSession> Sess;
					if(FAILED(pUnk->QueryInterface(kIID_Session, reinterpret_cast<void **>(&Sess.Ptr))) || !Sess.Ptr)
						return;

					int Status = 0;
					TRef<ISmtcUnknown> PbUnk;
					if(SUCCEEDED(Sess.Ptr->GetPlaybackInfo(reinterpret_cast<void **>(&PbUnk.Ptr))) && PbUnk.Ptr)
					{
						TRef<ISmtcPlaybackInfo> Pb;
						if(SUCCEEDED(PbUnk.Ptr->QueryInterface(kIID_PlaybackInfo, reinterpret_cast<void **>(&Pb.Ptr))) && Pb.Ptr)
							Pb.Ptr->get_PlaybackStatus(&Status);
					}
					if(Status == 0) // Closed
						return;

					const bool Playing = (Status == 4);
					const int Score = (Playing ? 10 : 1) + (IsCurrentHint ? 2 : 0);
					if(Score <= BestScore)
						return;

					TRef<ISmtcUnknown> MediaOpUnk;
					if(FAILED(Sess.Ptr->TryGetMediaPropertiesAsync(reinterpret_cast<void **>(&MediaOpUnk.Ptr))) || !WaitAsyncOp(MediaOpUnk.Ptr, 1000))
						return;

					TRef<ISmtcAsyncOpPtr> MediaOp;
					if(FAILED(MediaOpUnk.Ptr->QueryInterface(kIID_AsyncOpMediaProps, reinterpret_cast<void **>(&MediaOp.Ptr))) || !MediaOp.Ptr)
						return;

					TRef<ISmtcUnknown> PropsUnk;
					if(FAILED(MediaOp.Ptr->GetResults(reinterpret_cast<void **>(&PropsUnk.Ptr))) || !PropsUnk.Ptr)
						return;

					TRef<ISmtcMediaProps> Props;
					if(FAILED(PropsUnk.Ptr->QueryInterface(kIID_MediaProps, reinterpret_cast<void **>(&Props.Ptr))) || !Props.Ptr)
						return;

					SmtcHString hTitle = nullptr, hArtist = nullptr, hAlbum = nullptr, hAppId = nullptr;
					Props.Ptr->get_Title(&hTitle);
					Props.Ptr->get_Artist(&hArtist);
					Props.Ptr->get_AlbumTitle(&hAlbum);
					Sess.Ptr->get_SourceAppUserModelId(&hAppId);

					std::string Title = Trim(HStringToUtf8(hTitle, pGetStrBuf, pDelStr));
					std::string Artist = Trim(HStringToUtf8(hArtist, pGetStrBuf, pDelStr));
					std::string Album = Trim(HStringToUtf8(hAlbum, pGetStrBuf, pDelStr));
					std::string AppId = HStringToUtf8(hAppId, pGetStrBuf, pDelStr);

					if(Title.empty())
						return;

					int64_t PosMs = 0, DurMs = 0;
					TRef<ISmtcUnknown> TlUnk;
					if(SUCCEEDED(Sess.Ptr->GetTimelineProperties(reinterpret_cast<void **>(&TlUnk.Ptr))) && TlUnk.Ptr)
					{
						TRef<ISmtcTimelineProps> Tl;
						if(SUCCEEDED(TlUnk.Ptr->QueryInterface(kIID_TimelineProps, reinterpret_cast<void **>(&Tl.Ptr))) && Tl.Ptr)
						{
							INT64 StartT = 0, EndT = 0, PosT = 0;
							Tl.Ptr->get_StartTime(&StartT);
							Tl.Ptr->get_EndTime(&EndT);
							Tl.Ptr->get_Position(&PosT);
							if(EndT > StartT)
							{
								DurMs = (EndT - StartT) / 10000;
								PosMs = std::clamp<int64_t>((PosT - StartT) / 10000, 0, DurMs);
							}
						}
					}

					const std::string TrackKey = Artist + "|" + Title;
					if(TrackKey != LastThumbKey || CachedThumb.empty())
					{
						std::vector<uint8_t> NewThumb = ReadThumbBytes(Props.Ptr);
						if(TrackKey != LastThumbKey)
						{
							LastThumbKey = TrackKey;
							CachedThumb = std::move(NewThumb);
						}
						else if(!NewThumb.empty())
						{
							CachedThumb = std::move(NewThumb);
						}
					}

					BestScore = Score;
					Best.Playing = Playing;
					Best.IsCurrent = IsCurrentHint;
					Best.PlaybackStatus = Status;
					Best.AppId = FriendlySourceName(AppId);
					Best.Title = std::move(Title);
					Best.Artist = std::move(Artist);
					Best.Album = std::move(Album);
					Best.PosMs = PosMs;
					Best.DurMs = DurMs;
				};

				for(UINT32 i = 0; i < NumSessions; ++i)
				{
					TRef<ISmtcUnknown> SessUnk;
					if(SUCCEEDED(SessVec.Ptr->GetAt(i, reinterpret_cast<void **>(&SessUnk.Ptr))) && SessUnk.Ptr)
						TryEval(SessUnk.Ptr, false);
				}
				if(CurSessUnk.Ptr && BestScore < 10)
					TryEval(CurSessUnk.Ptr, true);

				if(BestScore >= 0)
				{
					NextSnap.m_HasSession = true;
					NextSnap.m_Playing = Best.Playing;
					NextSnap.m_Title = std::move(Best.Title);
					NextSnap.m_Artist = Best.Artist.empty() ? Best.AppId : std::move(Best.Artist);
					NextSnap.m_Album = std::move(Best.Album);
					NextSnap.m_Source = std::move(Best.AppId);
					NextSnap.m_PositionMs = Best.PosMs;
					NextSnap.m_DurationMs = Best.DurMs;
					NextSnap.m_ThumbTrackKey = LastThumbKey;
					NextSnap.m_vThumbBytes = CachedThumb;
				}
				else
				{
					LastThumbKey.clear();
					CachedThumb.clear();
				}
			}

			{
				std::lock_guard<std::mutex> Lock(m_Mutex);
				m_Snapshot = std::move(NextSnap);
			}

			if(WaitForSingleObject(m_StopEvent, 250) == WAIT_OBJECT_0)
				break;
		}

		if(SUCCEEDED(HrRo) && pRoUninitialize)
			pRoUninitialize();
		FreeLibrary(hCombase);
	}

	std::mutex m_Mutex;
	SSnapshot m_Snapshot;
	HANDLE m_StopEvent = nullptr;
	std::thread m_WorkerThread;
};
#endif

CMusicPlayer::CMusicPlayer()
{
	m_aVisualizerLevels.fill(0.15f);
#if defined(CONF_FAMILY_WINDOWS)
	m_pSmtcMonitor = std::make_unique<CSmtcMonitor>();
#endif
}

CMusicPlayer::~CMusicPlayer()
{
#if defined(CONF_FAMILY_WINDOWS)
	m_pSmtcMonitor.reset();
#endif
	m_pRealtimeVisualizer.reset();
	if(m_pArtSearchRequest)
	{
		m_pArtSearchRequest->Abort();
		m_pArtSearchRequest.reset();
	}
	if(m_pArtImageRequest)
	{
		m_pArtImageRequest->Abort();
		m_pArtImageRequest.reset();
	}
}

void CMusicPlayer::OnShutdown()
{
#if defined(CONF_FAMILY_WINDOWS)
	m_pSmtcMonitor.reset();
#endif
	m_pRealtimeVisualizer.reset();
	if(Graphics())
	{
		if(m_ArtTexture.IsValid())
		{
			Graphics()->UnloadTexture(&m_ArtTexture);
		}
		if(m_LogoTexture.IsValid())
		{
			Graphics()->UnloadTexture(&m_LogoTexture);
		}
	}
	if(m_pArtSearchRequest)
	{
		m_pArtSearchRequest->Abort();
		m_pArtSearchRequest.reset();
	}
	if(m_pArtImageRequest)
	{
		m_pArtImageRequest->Abort();
		m_pArtImageRequest.reset();
	}
}

void CMusicPlayer::OnReset()
{
	m_VisualProgress = 0.0f;
	m_ScrollOffset = 0.0f;
	m_ScrollWaitTimer = 0.0f;
	m_LastScrollTitle.clear();
	m_HoverAnimation = 0.0f;
	m_aVisualizerLevels.fill(0.15f);
	m_Lyrics.Reset();
}

void CMusicPlayer::OnConsoleInit()
{
	Console()->Register("player_playpause", "", CFGFLAG_CLIENT, ConPlayPause, this, "Play / pause active media player");
	Console()->Register("player_next", "", CFGFLAG_CLIENT, ConNext, this, "Next track in media player");
	Console()->Register("player_prev", "", CFGFLAG_CLIENT, ConPrev, this, "Previous track in media player");
}

void CMusicPlayer::ConPlayPause(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CMusicPlayer *>(pUserData);
	pSelf->PlayPause();
}

void CMusicPlayer::ConNext(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CMusicPlayer *>(pUserData);
	pSelf->Next();
}

void CMusicPlayer::ConPrev(IConsole::IResult *pResult, void *pUserData)
{
	auto *pSelf = static_cast<CMusicPlayer *>(pUserData);
	pSelf->Previous();
}

void CMusicPlayer::PlayPause()
{
#if defined(CONF_FAMILY_WINDOWS)
	SendMediaKey(VK_MEDIA_PLAY_PAUSE);
#endif
}

void CMusicPlayer::Next()
{
#if defined(CONF_FAMILY_WINDOWS)
	SendMediaKey(VK_MEDIA_NEXT_TRACK);
#endif
}

void CMusicPlayer::Previous()
{
#if defined(CONF_FAMILY_WINDOWS)
	SendMediaKey(VK_MEDIA_PREV_TRACK);
#endif
}

void CMusicPlayer::EnsureLogoTexture(IGraphics *pGraphics)
{
	if(m_LogoLoadAttempted || pGraphics == nullptr)
		return;
	m_LogoLoadAttempted = true;
	m_LogoTexture = FalconiaLoadCrestTexture(pGraphics, "wnkl/wnkl_logo.png");
}

void CMusicPlayer::PollMediaStatus()
{
	int64_t Now = time_get();
	if(Now - m_LastPollTick < time_freq() / 4)
		return;
	m_LastPollTick = Now;

#if defined(CONF_FAMILY_WINDOWS)
	if(m_pSmtcMonitor)
	{
		CSmtcMonitor::SSnapshot Snap;
		const std::string SkipKey = (m_SmtcThumbConsumed && !m_LoadedArtTrackKey.empty()) ? m_LoadedArtTrackKey : std::string();
		if(m_pSmtcMonitor->GetSnapshot(Snap, SkipKey))
		{
			if(m_Track.m_Title != Snap.m_Title || m_Track.m_Artist != Snap.m_Artist)
			{
				m_Track.m_PositionMs = Snap.m_PositionMs;
				m_vPendingThumbBytes.clear();
			}
			else if(Snap.m_PositionMs > 0)
			{
				m_Track.m_PositionMs = Snap.m_PositionMs;
			}
			m_Track.m_Title = Snap.m_Title;
			m_Track.m_Artist = Snap.m_Artist;
			m_Track.m_Album = Snap.m_Album;
			m_Track.m_Source = Snap.m_Source;
			m_Track.m_Playing = Snap.m_Playing;
			m_Track.m_Valid = true;
			m_Track.m_DurationMs = Snap.m_DurationMs;

			const std::string TrackKey = m_Track.m_Artist + "|" + m_Track.m_Title;
			if(!Snap.m_vThumbBytes.empty() && Snap.m_ThumbTrackKey == TrackKey && (!m_SmtcThumbConsumed || TrackKey != m_LoadedArtTrackKey))
				m_vPendingThumbBytes = std::move(Snap.m_vThumbBytes);
			return;
		}
	}

	std::vector<SWindowTrackCandidate> vCandidates;
	EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&vCandidates));

	if(!vCandidates.empty())
	{
		std::sort(vCandidates.begin(), vCandidates.end(), [](const SWindowTrackCandidate &a, const SWindowTrackCandidate &b) {
			return a.m_Priority < b.m_Priority;
		});

		const auto &Best = vCandidates[0];
		if(m_Track.m_Title != Best.m_Title || m_Track.m_Artist != Best.m_Artist)
		{
			m_Track.m_PositionMs = 0;
			m_Track.m_DurationMs = 0;
			m_vPendingThumbBytes.clear();
		}
		m_Track.m_Title = Best.m_Title;
		m_Track.m_Artist = Best.m_Artist;
		m_Track.m_Album.clear();
		m_Track.m_Source = Best.m_Source;
		m_Track.m_Playing = Best.m_Playing;
		m_Track.m_Valid = Best.m_Valid;
	}
	else
	{
		m_Track.m_Title = "Falconia Client";
		m_Track.m_Artist = "Falconia Client";
		m_Track.m_Album.clear();
		m_Track.m_Source = "Idle";
		m_Track.m_Playing = false;
		m_Track.m_Valid = false;
		m_vPendingThumbBytes.clear();
	}
#else
	m_Track.m_Title = "Falconia Client";
	m_Track.m_Artist = "Falconia Client";
	m_Track.m_Album.clear();
	m_Track.m_Source = "Idle";
	m_Track.m_Playing = false;
	m_Track.m_Valid = false;
#endif
}

bool CMusicPlayer::ApplyCoverImageBytes(const uint8_t *pData, size_t DataSize)
{
	if(!pData || DataSize == 0)
		return false;

	int W = 0, H = 0;
	unsigned char *pPixels = DecodeCoverImageRgba(pData, DataSize, W, H);
	if(!pPixels || W <= 0 || H <= 0)
		return false;

	ExtractCoverPalette(pPixels, W, H, m_CoverDominantColor, m_aCoverBarTopColors, m_aCoverBarBottomColors);
	m_HasCoverBarPalette = true;

	CImageInfo Info;
	Info.m_Width = W;
	Info.m_Height = H;
	Info.m_Format = CImageInfo::FORMAT_RGBA;
	Info.m_pData = pPixels;

	if(m_ArtTexture.IsValid())
		Graphics()->UnloadTexture(&m_ArtTexture);

	m_ArtTexture = Graphics()->LoadTextureRawMove(Info, 0, "music_player_cover");
	return m_ArtTexture.IsValid() && !m_ArtTexture.IsNullTexture();
}

void CMusicPlayer::StartArtSearchRequest(const std::string &Query, int Stage)
{
	if(Query.empty())
		return;

	char aEscQuery[1024];
	EscapeUrl(aEscQuery, Query.c_str());

	char aUrl[1024];
	if(Stage == 0)
		str_format(aUrl, sizeof(aUrl), "https://itunes.apple.com/search?term=%s&entity=song&limit=1&country=US", aEscQuery);
	else if(Stage == 1)
		str_format(aUrl, sizeof(aUrl), "https://itunes.apple.com/search?term=%s&entity=song&limit=1&country=TR", aEscQuery);
	else
		str_format(aUrl, sizeof(aUrl), "https://api.deezer.com/search?q=%s&limit=1", aEscQuery);

	m_ArtSearchStage = Stage;
	m_pArtSearchRequest = HttpGet(aUrl);
	m_pArtSearchRequest->Timeout(CTimeout{4000, 8000, 500, 2});
	m_pArtSearchRequest->LogProgress(HTTPLOG::NONE);
	m_pArtSearchRequest->FailOnErrorStatus(false);
	Http()->Run(m_pArtSearchRequest);
}

void CMusicPlayer::StartArtImageDownload(const char *pUrl)
{
	if(!pUrl || pUrl[0] == '\0')
		return;
	m_PendingArtUrl = pUrl;
	m_pArtImageRequest = HttpGet(m_PendingArtUrl.c_str());
	m_pArtImageRequest->Timeout(CTimeout{5000, 12000, 500, 2});
	m_pArtImageRequest->LogProgress(HTTPLOG::NONE);
	m_pArtImageRequest->FailOnErrorStatus(false);
	m_pArtImageRequest->MaxResponseSize(4 * 1024 * 1024);
	Http()->Run(m_pArtImageRequest);
}

void CMusicPlayer::UpdateAlbumArt()
{
	if(!m_Track.m_Valid || m_Track.m_Title.empty() || m_Track.m_Title == "Falconia Client")
	{
		if(m_ArtTexture.IsValid())
			Graphics()->UnloadTexture(&m_ArtTexture);
		m_LoadedArtTrackKey.clear();
		m_HasCoverBarPalette = false;
		m_SmtcThumbConsumed = false;
		m_vPendingThumbBytes.clear();
		if(m_pArtSearchRequest)
		{
			m_pArtSearchRequest->Abort();
			m_pArtSearchRequest.reset();
		}
		if(m_pArtImageRequest)
		{
			m_pArtImageRequest->Abort();
			m_pArtImageRequest.reset();
		}
		return;
	}

	auto HasUsableArtist = [this]() -> bool {
		return !m_CleanTrackArtist.empty() &&
			m_CleanTrackArtist != "Spotify" &&
			m_CleanTrackArtist != "YouTube" &&
			m_CleanTrackArtist != "YouTube / Web" &&
			m_CleanTrackArtist != "Chrome" &&
			m_CleanTrackArtist != "Edge" &&
			m_CleanTrackArtist != "Opera" &&
			m_CleanTrackArtist != "Brave" &&
			m_CleanTrackArtist != "Firefox" &&
			m_CleanTrackArtist != "Vivaldi" &&
			m_CleanTrackArtist != "Media" &&
			m_CleanTrackArtist != "VLC" &&
			m_CleanTrackArtist != "foobar2000" &&
			m_CleanTrackArtist != "Falconia Client" &&
			m_CleanTrackArtist != m_Track.m_Source;
	};

	const std::string TrackKey = m_Track.m_Artist + "|" + m_Track.m_Title;
	if(TrackKey != m_LoadedArtTrackKey)
	{
		m_LoadedArtTrackKey = TrackKey;
		m_ArtSearchStage = 0;
		m_SmtcThumbConsumed = false;
		m_HasCoverBarPalette = false;
		if(m_ArtTexture.IsValid())
			Graphics()->UnloadTexture(&m_ArtTexture);

		if(m_pArtSearchRequest)
		{
			m_pArtSearchRequest->Abort();
			m_pArtSearchRequest.reset();
		}
		if(m_pArtImageRequest)
		{
			m_pArtImageRequest->Abort();
			m_pArtImageRequest.reset();
		}
		m_PendingArtUrl.clear();

#if defined(CONF_FAMILY_WINDOWS)
		m_CleanTrackTitle = CleanSearchTerm(m_Track.m_Title);
		m_CleanTrackArtist = CleanSearchTerm(m_Track.m_Artist);
#else
		m_CleanTrackTitle = m_Track.m_Title;
		m_CleanTrackArtist = m_Track.m_Artist;
#endif

		if(!m_vPendingThumbBytes.empty())
		{
			m_SmtcThumbConsumed = true;
			const bool Ok = ApplyCoverImageBytes(m_vPendingThumbBytes.data(), m_vPendingThumbBytes.size());
			m_vPendingThumbBytes.clear();
			if(Ok)
				return;
		}

		const std::string Query = HasUsableArtist() ? (m_CleanTrackArtist + " " + m_CleanTrackTitle) : m_CleanTrackTitle;
		StartArtSearchRequest(Query, 0);
	}
	else if(!m_SmtcThumbConsumed && !m_vPendingThumbBytes.empty())
	{
		m_SmtcThumbConsumed = true;
		const bool Ok = ApplyCoverImageBytes(m_vPendingThumbBytes.data(), m_vPendingThumbBytes.size());
		m_vPendingThumbBytes.clear();
		if(Ok)
		{
			if(m_pArtSearchRequest)
			{
				m_pArtSearchRequest->Abort();
				m_pArtSearchRequest.reset();
			}
			if(m_pArtImageRequest)
			{
				m_pArtImageRequest->Abort();
				m_pArtImageRequest.reset();
			}
			return;
		}
	}

	// 1. Process search API response
	if(m_pArtSearchRequest && m_pArtSearchRequest->Done())
	{
		std::shared_ptr<CHttpRequest> pFinished = m_pArtSearchRequest;
		m_pArtSearchRequest.reset();

		std::string FoundUrl;
		if(pFinished->State() == EHttpState::DONE && pFinished->StatusCode() == 200)
		{
			json_value *pRoot = pFinished->ResultJson();
			if(pRoot)
			{
				if(pRoot->type == json_object)
				{
					if(m_ArtSearchStage <= 1)
					{
						// iTunes response (US or TR storefront)
						const json_value *pResults = json_object_get(pRoot, "results");
						if(pResults && pResults->type == json_array && json_array_length(pResults) > 0)
						{
							const json_value *pFirst = json_array_get(pResults, 0);
							if(pFirst && pFirst->type == json_object)
							{
								const char *pArtUrl = json_string_get(json_object_get(pFirst, "artworkUrl100"));
								if(!pArtUrl || pArtUrl[0] == '\0')
									pArtUrl = json_string_get(json_object_get(pFirst, "artworkUrl60"));
								if(pArtUrl && pArtUrl[0] != '\0')
									FoundUrl = pArtUrl;
							}
						}
					}
					else
					{
						// Deezer response
						const json_value *pData = json_object_get(pRoot, "data");
						if(pData && pData->type == json_array && json_array_length(pData) > 0)
						{
							const json_value *pFirst = json_array_get(pData, 0);
							if(pFirst && pFirst->type == json_object)
							{
								const json_value *pAlbum = json_object_get(pFirst, "album");
								if(pAlbum && pAlbum->type == json_object)
								{
									const char *pArtUrl = json_string_get(json_object_get(pAlbum, "cover_medium"));
									if(!pArtUrl || pArtUrl[0] == '\0')
										pArtUrl = json_string_get(json_object_get(pAlbum, "cover_big"));
									if(!pArtUrl || pArtUrl[0] == '\0')
										pArtUrl = json_string_get(json_object_get(pAlbum, "cover_small"));
									if(pArtUrl && pArtUrl[0] != '\0')
										FoundUrl = pArtUrl;
								}
							}
						}
					}
				}
				json_value_free(pRoot);
			}
		}

		if(!FoundUrl.empty())
		{
			StartArtImageDownload(FoundUrl.c_str());
		}
		else if(m_ArtSearchStage < 3)
		{
			const int NextStage = m_ArtSearchStage + 1;
			if(NextStage <= 2)
			{
				const std::string Query = HasUsableArtist() ? (m_CleanTrackArtist + " " + m_CleanTrackTitle) : m_CleanTrackTitle;
				StartArtSearchRequest(Query, NextStage);
			}
			else if(NextStage == 3 && HasUsableArtist() && !m_CleanTrackTitle.empty())
			{
				// Stage 3: Deezer title-only fallback if combined artist+title found nothing
				StartArtSearchRequest(m_CleanTrackTitle, NextStage);
			}
		}
	}

	// 2. Process image download response
	if(m_pArtImageRequest && m_pArtImageRequest->Done())
	{
		std::shared_ptr<CHttpRequest> pFinished = m_pArtImageRequest;
		m_pArtImageRequest.reset();

		bool Loaded = false;
		if(pFinished->State() == EHttpState::DONE && pFinished->StatusCode() == 200)
		{
			unsigned char *pData = nullptr;
			size_t DataSize = 0;
			pFinished->Result(&pData, &DataSize);
			if(pData && DataSize > 0)
				Loaded = ApplyCoverImageBytes(pData, DataSize);
		}
		if(!Loaded && m_ArtSearchStage < 2)
		{
			const int NextStage = 2; // Fallback to Deezer if CDN image failed to decode/fetch
			const std::string Query = HasUsableArtist() ? (m_CleanTrackArtist + " " + m_CleanTrackTitle) : m_CleanTrackTitle;
			StartArtSearchRequest(Query, NextStage);
		}
	}
}

void CMusicPlayer::UpdateVisualizer(float Delta)
{
	if(!m_pRealtimeVisualizer)
	{
		m_pRealtimeVisualizer = std::make_unique<WnklVisualizer::CRealtimeMusicVisualizer>();
	}

	WnklVisualizer::SVisualizerPlaybackHint Hint;
	Hint.m_Title = m_Track.m_Title;
	Hint.m_Artist = m_Track.m_Artist;
	Hint.m_ServiceId = m_Track.m_Source;
	Hint.m_Playing = m_Track.m_Playing;
	m_pRealtimeVisualizer->SetPlaybackHint(Hint);

	m_pRealtimeVisualizer->PollFrame(m_VisualizerFrame);

	const int NumBars = std::clamp(g_Config.m_WnklMusicPlayerVisualizerColumns, 5, 10);
	std::array<float, MAX_VISUALIZER_BARS> aTargetLevels{};
	WnklVisualizer::BuildRenderBars(m_VisualizerFrame, aTargetLevels.data(), NumBars);

	const float AttackFactor = 1.0f - std::exp(-Delta * 46.0f);
	const float ReleaseFactor = 1.0f - std::exp(-Delta * 19.0f);

	for(int i = 0; i < NumBars; ++i)
	{
		float Target = aTargetLevels[i];

		// If no realtime signal and music not playing, gentle idle ambient pulse
		if(!m_Track.m_Playing && !m_VisualizerFrame.m_HasRealtimeSignal)
		{
			const float Wave = std::sin((float)time_get() / (float)time_freq() * 2.5f + (float)i * 0.45f);
			Target = 0.08f + 0.06f * Wave;
		}

		if(Target > m_aVisualizerLevels[i])
			m_aVisualizerLevels[i] += (Target - m_aVisualizerLevels[i]) * AttackFactor;
		else
			m_aVisualizerLevels[i] += (Target - m_aVisualizerLevels[i]) * ReleaseFactor;

		m_aVisualizerLevels[i] = std::clamp(m_aVisualizerLevels[i], 0.04f, 1.0f);
	}
}

void CMusicPlayer::OnRender()
{
	if(!g_Config.m_WnklMusicPlayer)
		return;

	PollMediaStatus();

	const float Delta = Client()->RenderFrameTime();
	UpdateVisualizer(Delta);
	UpdateAlbumArt();

	// Update synced lyrics
	m_Lyrics.TickDisplay(Delta);
	if(g_Config.m_WnklMusicPlayerShowLyrics && m_Track.m_Valid)
	{
		m_Lyrics.Update(
			Http(),
			m_Track.m_Title.c_str(),
			m_Track.m_Artist.c_str(),
			m_Track.m_Album.c_str(),
			m_Track.m_DurationMs,
			m_Track.m_PositionMs,
			m_Track.m_Playing);
	}
	else
	{
		m_Lyrics.Disable();
	}

	RenderHud();
}

void CMusicPlayer::RenderHud()
{
	const bool HadAspectOverride = Graphics()->HasScreenAspectOverride();
	const float SavedAspect = HadAspectOverride ? Graphics()->ScreenAspect() : 0.0f;
	if(HadAspectOverride)
		Graphics()->ClearScreenAspectOverride();

	const float NativeAspect = (float)Graphics()->ScreenWidth() / (float)maximum(Graphics()->ScreenHeight(), 1);
	const float ScreenW = 300.0f * NativeAspect;
	const float ScreenH = 300.0f;
	Graphics()->MapScreen(0.0f, 0.0f, ScreenW, ScreenH);

	const float Scale = std::clamp(g_Config.m_WnklMusicPlayerScale / 100.0f, 0.5f, 2.0f);
	const float TextScale = std::clamp(g_Config.m_WnklMusicPlayerTextScale / 100.0f, 0.7f, 1.5f);
	const float Delta = Client()->RenderFrameTime();

	// Compute Game Timer before laying out pill so merged mode can replace song title seamlessly
	bool HasGameTimer = false;
	bool TimerWarning = false;
	bool TimerBlink = false;
	char aTimerStr[32] = "";
	const CNetObj_GameInfo *pGameInfo = GameClient()->m_Snap.m_pGameInfoObj;
	if(g_Config.m_WnklMusicPlayerShowCurrentTime && pGameInfo && !(pGameInfo->m_GameStateFlags & GAMESTATEFLAG_SUDDENDEATH) &&
		(Client()->State() == IClient::STATE_ONLINE || Client()->State() == IClient::STATE_DEMOPLAYBACK))
	{
		int CurrentTimeSec = 0;
		if(pGameInfo->m_TimeLimit && pGameInfo->m_WarmupTimer <= 0)
		{
			CurrentTimeSec = pGameInfo->m_TimeLimit * 60 - ((Client()->GameTick(g_Config.m_ClDummy) - pGameInfo->m_RoundStartTick) / Client()->GameTickSpeed());
			if(pGameInfo->m_GameStateFlags & GAMESTATEFLAG_GAMEOVER)
				CurrentTimeSec = 0;
			TimerWarning = CurrentTimeSec <= 60;
			TimerBlink = CurrentTimeSec <= 10 && (2 * time() / time_freq()) % 2 != 0;
		}
		else if(pGameInfo->m_GameStateFlags & GAMESTATEFLAG_RACETIME)
		{
			CurrentTimeSec = (Client()->GameTick(g_Config.m_ClDummy) + pGameInfo->m_WarmupTimer) / Client()->GameTickSpeed();
		}
		else
		{
			CurrentTimeSec = (Client()->GameTick(g_Config.m_ClDummy) - pGameInfo->m_RoundStartTick) / Client()->GameTickSpeed();
		}

		if(CurrentTimeSec >= 0)
		{
			HasGameTimer = true;
			const int Seconds = CurrentTimeSec % 60;
			const int Minutes = (CurrentTimeSec / 60) % 60;
			const int Hours = (CurrentTimeSec / 3600) % 24;
			const int Days = CurrentTimeSec / 86400;
			if(Days > 0)
				str_format(aTimerStr, sizeof(aTimerStr), "%dd %02d:%02d:%02d", Days, Hours, Minutes, Seconds);
			else if(Hours > 0)
				str_format(aTimerStr, sizeof(aTimerStr), "%02d:%02d:%02d", Hours, Minutes, Seconds);
			else
				str_format(aTimerStr, sizeof(aTimerStr), "%02d:%02d", Minutes, Seconds);
		}
	}

	const bool MergeTimerInPill = HasGameTimer && (g_Config.m_WnklMusicPlayerMergeTimer != 0);
	const std::string DispText = MergeTimerInPill ? std::string(aTimerStr) : MusicPlayerPrimaryText(m_Track);
	const float FontSize = (MergeTimerInPill ? 6.2f : 5.8f) * Scale * TextScale;
	const float TitleWidth = TextRender()->TextWidth(FontSize, DispText.c_str(), -1, -1.0f);

	// Pill Dimensions (width adjusted for column visualizer and merged timer fit)
	const int NumBars = std::clamp(g_Config.m_WnklMusicPlayerVisualizerColumns, 5, 10);
	const float PillH = 15.5f * Scale;
	const float PillRounding = 4.0f * Scale;

	const float ArtMargin = 2.0f * Scale;
	const float ArtSize = PillH - ArtMargin * 2.0f;
	const float ArtRounding = 2.5f * Scale;
	const float GapArtText = (MergeTimerInPill ? 4.0f : 4.5f) * Scale;

	// Visualizer lane geometry
	const float BarW = 1.25f * Scale;
	const float BarGap = 0.95f * Scale;
	const float VisTotalW = (float)NumBars * BarW + (float)(NumBars - 1) * BarGap;
	const float VisRightMargin = 4.5f * Scale;
	const float GapTextVis = (MergeTimerInPill ? 4.0f : 4.5f) * Scale;

	float PillW = (82.0f + (float)(NumBars - 5) * 2.8f) * Scale;
	if(MergeTimerInPill)
	{
		const std::string RefDigits = BuildReferenceDigits(DispText);
		const float RefW = TextRender()->TextWidth(FontSize, RefDigits.c_str(), -1, -1.0f);
		const float TextSlotW = std::max(TitleWidth, RefW) + 2.0f * Scale;
		PillW = ArtMargin + ArtSize + GapArtText + TextSlotW + GapTextVis + VisTotalW + VisRightMargin;
	}

	// Center horizontally at top
	const float PosX = (ScreenW - PillW) * 0.5f;
	const float PosY = 2.5f * Scale;

	CUIRect Pill(PosX, PosY, PillW, PillH);

	// Mouse hover detection for controls
	vec2 MousePos = vec2(Ui()->MouseX(), Ui()->MouseY());
	bool IsHovered = Pill.Inside(MousePos);
	if(IsHovered)
		m_HoverAnimation = std::min(1.0f, m_HoverAnimation + Delta * 6.0f);
	else
		m_HoverAnimation = std::max(0.0f, m_HoverAnimation - Delta * 5.0f);

	// Pill Background Color (Pure sleek black matching the timer tab)
	ColorRGBA BgColor(0.0f, 0.0f, 0.0f, 0.70f);

	if(g_Config.m_WnklMusicPlayerBgMode == 0) // Siyah (Pure Sleek Black like timer tab)
	{
		BgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.70f);
	}
	else if(g_Config.m_WnklMusicPlayerBgMode == 1) // Ozel Renk (Custom Color)
	{
		BgColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_WnklMusicPlayerBgColor));
	}
	else if(g_Config.m_WnklMusicPlayerBgMode == 2) // Sarki Kapagi Rengi (Cover Tint)
	{
		if(m_ArtTexture.IsValid())
		{
			BgColor = ColorRGBA(m_CoverDominantColor.r * 0.08f, m_CoverDominantColor.g * 0.08f, m_CoverDominantColor.b * 0.08f, 0.75f);
		}
		else
		{
			BgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.70f);
		}
	}

	// Draw Background Glass Pill (single clean draw without grey border overlay)
	Pill.Draw(BgColor, IGraphics::CORNER_ALL, PillRounding);

	// -------------------------------------------------------------------------
	// 1. Left: Cover Art or Old Wnkl Logo Fallback
	// -------------------------------------------------------------------------
	EnsureLogoTexture(Graphics());
	CUIRect ArtRect(Pill.x + ArtMargin, Pill.y + ArtMargin, ArtSize, ArtSize);
	ArtRect.Draw(ColorRGBA(0.08f, 0.08f, 0.12f, 0.95f), IGraphics::CORNER_ALL, ArtRounding);

	if(m_Track.m_Valid && m_ArtTexture.IsValid() && !m_ArtTexture.IsNullTexture())
	{
		Graphics()->TextureSet(m_ArtTexture);
		Graphics()->BlendNormal();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		Graphics()->QuadsSetSubset(0.0f, 0.0f, 1.0f, 1.0f);
		IGraphics::CQuadItem QuadItem(ArtRect.x, ArtRect.y, ArtRect.w, ArtRect.h);
		Graphics()->QuadsDrawTL(&QuadItem, 1);
		Graphics()->QuadsEnd();
		Graphics()->TextureClear();
		if(m_HoverAnimation > 0.01f)
			ArtRect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.08f * m_HoverAnimation), IGraphics::CORNER_ALL, ArtRounding);
	}
	else
	{
		// Fallback Old WNKL Client Logo (top music player only)
		DrawRoundedFallbackArt(Graphics(), m_LogoTexture, ArtRect, m_HoverAnimation, ArtRounding);
	}

	// -------------------------------------------------------------------------
	// 2. Right: Real-time WASAPI FFT Visualizer Bars with multi-tone shading
	// -------------------------------------------------------------------------
	const float VisMaxH = 8.5f * Scale;
	const float LaneX = Pill.x + Pill.w - VisTotalW - VisRightMargin;
	const float LaneY = Pill.y + (Pill.h - VisMaxH) * 0.5f;
	const float LaneH = VisMaxH;
	const float BaseMidY = LaneY + LaneH * 0.5f;

	const bool SoftRounding = (g_Config.m_WnklMusicPlayerVisualizerRounding >= 100);
	const int VisMode = std::clamp(g_Config.m_WnklMusicPlayerVisualizerMode, 0, 2);
	const float BarRounding = SoftRounding ? (BarW * 0.5f) : 0.0f;
	const ColorRGBA StaticBase = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_WnklMusicPlayerStaticColor));
	const float GlobalRainbowHue = std::fmod((float)time_get() / (float)time_freq() * 0.15f, 1.0f);

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	for(int i = 0; i < NumBars; ++i)
	{
		const float BarT = (NumBars > 1) ? ((float)i / (float)(NumBars - 1)) : 0.5f;
		const float Level = m_aVisualizerLevels[i];
		const float EnergyShade = 0.72f + 0.38f * std::clamp(Level, 0.0f, 1.0f);
		const float Wave = 0.5f + 0.5f * std::sin(BarT * 3.14159265f * 1.4f - 0.35f);

		ColorRGBA ColTop(0.75f, 0.65f, 0.98f, 1.0f);
		ColorRGBA ColBot(0.45f, 0.35f, 0.75f, 1.0f);

		if(g_Config.m_WnklMusicPlayerColorMode == 1) // Sarki Kapagi Rengi (multi-tone shaded)
		{
			if(m_Track.m_Valid && m_ArtTexture.IsValid() && m_HasCoverBarPalette)
			{
				const float SrcF = BarT * (float)(MAX_VISUALIZER_BARS - 1);
				const int Src0 = std::clamp((int)std::floor(SrcF), 0, MAX_VISUALIZER_BARS - 1);
				const int Src1 = std::clamp(Src0 + 1, 0, MAX_VISUALIZER_BARS - 1);
				const float Frac = SrcF - (float)Src0;
				const ColorRGBA BaseTop = MixColor(m_aCoverBarTopColors[Src0], m_aCoverBarTopColors[Src1], Frac);
				const ColorRGBA BaseBot = MixColor(m_aCoverBarBottomColors[Src0], m_aCoverBarBottomColors[Src1], Frac);
				ColTop = ToneColor(BaseTop, EnergyShade * 1.12f, 0.30f, 0.98f);
				ColBot = ToneColor(BaseBot, EnergyShade * 0.84f, 0.22f, 0.90f);
			}
			else
			{
				// Idle/fallback tonal shading matching old lavender client mascot
				const ColorRGBA IdleMuted(0.42f, 0.35f, 0.68f, 1.0f);
				const ColorRGBA IdleHighlight(0.84f, 0.76f, 1.00f, 1.0f);
				const ColorRGBA BaseCol = MixColor(IdleMuted, IdleHighlight, 0.20f + 0.80f * Wave);
				ColTop = ToneColor(BaseCol, EnergyShade * 1.10f, 0.30f, 0.96f);
				ColBot = ToneColor(BaseCol, EnergyShade * 0.78f, 0.22f, 0.84f);
			}
		}
		else if(g_Config.m_WnklMusicPlayerColorMode == 0) // Ozel Renk (shaded tones)
		{
			const float ToneFactor = (0.68f + 0.42f * Wave) * EnergyShade;
			ColTop = ToneColor(StaticBase, ToneFactor * 1.15f, 0.28f, 0.98f);
			ColBot = ToneColor(StaticBase, ToneFactor * 0.76f, 0.20f, 0.88f);
		}
		else // Gokkusagi / Spektrum
		{
			const float BarHue = std::fmod(GlobalRainbowHue + (float)i * 0.08f, 1.0f);
			ColTop = color_cast<ColorRGBA>(ColorHSLA(BarHue, 0.90f, 0.72f, 1.0f));
			ColBot = color_cast<ColorRGBA>(ColorHSLA(BarHue, 0.90f, 0.50f, 1.0f));
		}

		const float BX = LaneX + (float)i * (BarW + BarGap);
		float FullH = std::max(1.5f * Scale, LaneH * Level);
		float HalfLen = FullH * 0.5f;
		float BY = LaneY;

		if(VisMode == 0) // Bottom
		{
			BY = LaneY + LaneH - FullH;
		}
		else if(VisMode == 1) // Center
		{
			BY = BaseMidY - HalfLen;
			FullH = HalfLen * 2.0f;
		}
		else // Up
		{
			BY = LaneY;
		}

		Graphics()->DrawRectExt4(BX, BY, BarW, FullH, ColTop, ColTop, ColBot, ColBot, BarRounding, IGraphics::CORNER_ALL);
	}
	Graphics()->QuadsEnd();

	// -------------------------------------------------------------------------
	// 3. Middle: Text Area (Game Timer when merged, else Track Title / Wnkl Client)
	// -------------------------------------------------------------------------
	const float TextStartX = ArtRect.x + ArtRect.w + GapArtText;
	const float TextEndX = LaneX - GapTextVis;
	const float TextW = std::max(0.0f, TextEndX - TextStartX);
	CUIRect TextArea(TextStartX, Pill.y, TextW, Pill.h);

	ColorRGBA MainTextColor(1.0f, 1.0f, 1.0f, 1.0f);
	if(MergeTimerInPill && TimerWarning)
		MainTextColor = ColorRGBA(1.0f, 0.25f, 0.25f, TimerBlink ? 0.5f : 1.0f);
	TextRender()->TextColor(MainTextColor);
	TextRender()->TextOutlineColor(0.0f, 0.0f, 0.0f, 0.90f);

	const float BoldOffset = 0.30f * Scale;

	if(MergeTimerInPill)
	{
		m_ScrollOffset = 0.0f;
		m_ScrollWaitTimer = 0.0f;
		m_LastScrollTitle = DispText;
		Ui()->DoLabel(&TextArea, DispText.c_str(), FontSize, TEXTALIGN_MC);
	}
	else if(TitleWidth <= TextArea.w)
	{
		m_ScrollOffset = 0.0f;
		m_ScrollWaitTimer = 0.0f;
		m_LastScrollTitle = DispText;

		CUIRect BoldRect(TextArea.x + BoldOffset, TextArea.y, TextArea.w, TextArea.h);
		Ui()->DoLabel(&BoldRect, DispText.c_str(), FontSize, TEXTALIGN_MC);
		Ui()->DoLabel(&TextArea, DispText.c_str(), FontSize, TEXTALIGN_MC);
	}
	else
	{
		// Long text: smooth marquee scroll
		if(m_LastScrollTitle != DispText)
		{
			m_LastScrollTitle = DispText;
			m_ScrollOffset = 0.0f;
			m_ScrollWaitTimer = 1.2f;
		}

		if(m_ScrollWaitTimer > 0.0f)
			m_ScrollWaitTimer -= Delta;
		else
			m_ScrollOffset += 16.0f * Scale * Delta;

		const float LoopGap = 24.0f * Scale;
		const float TotalCycle = TitleWidth + LoopGap;
		if(m_ScrollOffset >= TotalCycle)
			m_ScrollOffset = std::fmod(m_ScrollOffset, TotalCycle);

		const float X1 = TextArea.x - m_ScrollOffset;
		const float X2 = X1 + TotalCycle;

		const float XScale = (float)Graphics()->ScreenWidth() / ScreenW;
		const float YScale = (float)Graphics()->ScreenHeight() / ScreenH;
		const int ClipX = (int)std::floor(TextArea.x * XScale);
		const int ClipY = 0;
		const int ClipW = (int)std::ceil(TextArea.w * XScale);
		const int ClipH = (int)std::ceil((Pill.y + Pill.h + 4.0f * Scale) * YScale);

		if(ClipW > 0 && ClipH > 0)
			Graphics()->ClipEnable(ClipX, ClipY, ClipW, ClipH);

		CUIRect R1_Bold(X1 + BoldOffset, TextArea.y, TitleWidth, TextArea.h);
		Ui()->DoLabel(&R1_Bold, DispText.c_str(), FontSize, TEXTALIGN_ML);
		CUIRect R1(X1, TextArea.y, TitleWidth, TextArea.h);
		Ui()->DoLabel(&R1, DispText.c_str(), FontSize, TEXTALIGN_ML);

		if(X2 < TextArea.x + TextArea.w + 10.0f * Scale)
		{
			CUIRect R2_Bold(X2 + BoldOffset, TextArea.y, TitleWidth, TextArea.h);
			Ui()->DoLabel(&R2_Bold, DispText.c_str(), FontSize, TEXTALIGN_ML);
			CUIRect R2(X2, TextArea.y, TitleWidth, TextArea.h);
			Ui()->DoLabel(&R2, DispText.c_str(), FontSize, TEXTALIGN_ML);
		}

		if(ClipW > 0 && ClipH > 0)
			Graphics()->ClipDisable();
	}

	// -------------------------------------------------------------------------
	// 4. Hover Controls Overlay (⏮ ⏯ ⏭)
	// -------------------------------------------------------------------------
	if(m_HoverAnimation > 0.05f)
	{
		const float CtrlH = 9.0f * Scale;
		const float CtrlW = std::min(54.0f * Scale, Pill.w - 8.0f * Scale);
		const float CtrlX = Pill.x + (Pill.w - CtrlW) * 0.5f;
		const float CtrlY = Pill.y + Pill.h + 1.0f * Scale;

		CUIRect CtrlRect(CtrlX, CtrlY, CtrlW, CtrlH);
		CtrlRect.Draw(ColorRGBA(0.04f, 0.04f, 0.08f, 0.88f * m_HoverAnimation), IGraphics::CORNER_ALL, 3.0f * Scale);
		CtrlRect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.15f * m_HoverAnimation), IGraphics::CORNER_ALL, 3.0f * Scale);

		CUIRect BtnPrev, BtnPlay, BtnNext;
		CtrlRect.VSplitLeft(CtrlW / 3.0f, &BtnPrev, &BtnPlay);
		BtnPlay.VSplitLeft(CtrlW / 3.0f, &BtnPlay, &BtnNext);

		TextRender()->TextColor(1.0f, 1.0f, 1.0f, m_HoverAnimation);
		TextRender()->TextOutlineColor(0.0f, 0.0f, 0.0f, 0.9f * m_HoverAnimation);

		const float IconSize = 6.0f * Scale;
		static int s_IdBtnPrev = 0, s_IdBtnPlay = 0, s_IdBtnNext = 0;

		if(Ui()->DoButtonLogic(&s_IdBtnPrev, 0, &BtnPrev, BUTTONFLAG_LEFT) & 1)
			Previous();
		Ui()->DoLabel(&BtnPrev, "⏮", IconSize, TEXTALIGN_MC);

		if(Ui()->DoButtonLogic(&s_IdBtnPlay, 0, &BtnPlay, BUTTONFLAG_LEFT) & 1)
			PlayPause();
		Ui()->DoLabel(&BtnPlay, m_Track.m_Playing ? "⏸" : "⏵", IconSize, TEXTALIGN_MC);

		if(Ui()->DoButtonLogic(&s_IdBtnNext, 0, &BtnNext, BUTTONFLAG_LEFT) & 1)
			Next();
		Ui()->DoLabel(&BtnNext, "⏭", IconSize, TEXTALIGN_MC);
	}

	TextRender()->TextColor(TextRender()->DefaultTextColor());
	TextRender()->TextOutlineColor(TextRender()->DefaultTextOutlineColor());

	// -------------------------------------------------------------------------
	// 5. Attached Bottom Tab: Game Timer (only when separated from main pill)
	// -------------------------------------------------------------------------
	const bool ShowSeparateTimerTab = HasGameTimer && !MergeTimerInPill;
	if(ShowSeparateTimerTab)
	{
		const float TabW = std::min(46.0f * Scale, Pill.w - 4.0f * Scale);
		const float TabH = 8.0f * Scale;
		const float TabX = Pill.x + (Pill.w - TabW) * 0.5f;
		const float TabY = Pill.y + Pill.h + (m_HoverAnimation > 0.05f ? 11.0f * Scale : 0.0f);

		CUIRect TabRect(TabX, TabY, TabW, TabH);
		TabRect.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.70f), IGraphics::CORNER_B, 3.0f * Scale);

		TextRender()->TextColor(TimerWarning ? ColorRGBA(1.0f, 0.25f, 0.25f, TimerBlink ? 0.5f : 1.0f) : ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));
		TextRender()->TextOutlineColor(0.0f, 0.0f, 0.0f, 0.92f);
		Ui()->DoLabel(&TabRect, aTimerStr, 5.8f * Scale, TEXTALIGN_MC);
		TextRender()->TextColor(TextRender()->DefaultTextColor());
		TextRender()->TextOutlineColor(TextRender()->DefaultTextOutlineColor());
	}

	// -------------------------------------------------------------------------
	// 6. Synced Karaoke Lyrics Display (LrcLib)
	// -------------------------------------------------------------------------
	if(g_Config.m_WnklMusicPlayerShowLyrics && m_Track.m_Valid)
	{
		const float LyricsW = 220.0f * Scale;
		const float LyricsH = 26.0f * Scale;
		const float LyricsX = (ScreenW - LyricsW) * 0.5f;
		float ExtraOffset = ShowSeparateTimerTab ? 9.0f * Scale : 2.0f * Scale;
		if(m_HoverAnimation > 0.05f)
			ExtraOffset += 11.0f * Scale;
		const float LyricsY = Pill.y + Pill.h + ExtraOffset;
		CUIRect LyricsArea(LyricsX, LyricsY, LyricsW, LyricsH);
		m_Lyrics.Render(TextRender(), Ui(), LyricsArea, 7.5f * Scale * TextScale, Delta);
	}

	if(HadAspectOverride)
		Graphics()->SetScreenAspectOverride(SavedAspect);
}
