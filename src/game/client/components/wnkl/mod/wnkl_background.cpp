#include "wnkl_background.h"

#include <base/detect.h>
#include <base/fs.h>
#include <base/log.h>
#include <base/system.h>
#if defined(CONF_FAMILY_WINDOWS)
#include <base/windows.h>
#endif
#include <engine/client.h>
#include <engine/gfx/image_loader.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/storage.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <vector>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wduplicated-branches"
#pragma GCC diagnostic ignored "-Wshadow"
#endif
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include <engine/external/stb_image.h>
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

#if defined(CONF_FAMILY_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
// Prevent Windows SDK COM interface ::IStorage (objidl.h) from colliding with DDNet's ::IStorage
#define IStorage WinCOM_IStorage
#include <objbase.h>
#include <wincodec.h>
#undef IStorage
#endif

#if defined(CONF_VIDEORECORDER)
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
};

struct CWnklAvReader
{
	const uint8_t *m_pData;
	size_t m_Size;
	size_t m_Offset;
};

static int WnklAvRead(void *pOpaque, uint8_t *pBuf, int BufSize)
{
	auto *pReader = static_cast<CWnklAvReader *>(pOpaque);
	if(!pReader || pReader->m_Offset >= pReader->m_Size)
		return AVERROR_EOF;

	const size_t Remaining = pReader->m_Size - pReader->m_Offset;
	const size_t ToRead = std::min(static_cast<size_t>(BufSize), Remaining);
	mem_copy(pBuf, pReader->m_pData + pReader->m_Offset, ToRead);
	pReader->m_Offset += ToRead;
	return static_cast<int>(ToRead);
}

static int64_t WnklAvSeek(void *pOpaque, int64_t Offset, int Whence)
{
	auto *pReader = static_cast<CWnklAvReader *>(pOpaque);
	if(!pReader)
		return AVERROR(EINVAL);

	if((Whence & AVSEEK_SIZE) != 0)
		return static_cast<int64_t>(pReader->m_Size);

	size_t NewOffset = 0;
	switch(Whence & ~AVSEEK_FORCE)
	{
	case SEEK_SET:
		if(Offset < 0)
			return AVERROR(EINVAL);
		NewOffset = static_cast<size_t>(Offset);
		break;
	case SEEK_CUR:
		if((Offset < 0 && (uint64_t)(-Offset) > pReader->m_Offset) ||
			(Offset > 0 && (uint64_t)Offset > pReader->m_Size - pReader->m_Offset))
			return AVERROR(EINVAL);
		NewOffset = pReader->m_Offset + static_cast<ptrdiff_t>(Offset);
		break;
	case SEEK_END:
		if((Offset < 0 && (uint64_t)(-Offset) > pReader->m_Size) || Offset > 0)
			return AVERROR(EINVAL);
		NewOffset = pReader->m_Size + static_cast<ptrdiff_t>(Offset);
		break;
	default:
		return AVERROR(EINVAL);
	}

	if(NewOffset > pReader->m_Size)
		return AVERROR(EINVAL);

	pReader->m_Offset = NewOffset;
	return static_cast<int64_t>(pReader->m_Offset);
}

static bool LoadImageFromMemoryFfmpeg(const uint8_t *pData, size_t DataSize, const char *pContextName, CImageInfo &Image)
{
	if(!pData || DataSize == 0)
		return false;

	CWnklAvReader Reader{pData, DataSize, 0};

	uint8_t *pAvioBuffer = static_cast<uint8_t *>(av_malloc(4096));
	if(!pAvioBuffer)
		return false;

	AVIOContext *pAvio = avio_alloc_context(pAvioBuffer, 4096, 0, &Reader, WnklAvRead, nullptr, WnklAvSeek);
	if(!pAvio)
	{
		av_free(pAvioBuffer);
		return false;
	}

	AVFormatContext *pFmt = avformat_alloc_context();
	if(!pFmt)
	{
		av_freep(&pAvio->buffer);
		avio_context_free(&pAvio);
		return false;
	}

	pFmt->pb = pAvio;
	pFmt->flags |= AVFMT_FLAG_CUSTOM_IO;

	AVCodecContext *pCodecCtx = nullptr;
	SwsContext *pSws = nullptr;
	AVPacket *pPacket = nullptr;
	AVFrame *pFrame = nullptr;

	auto Cleanup = [&]() {
		av_packet_free(&pPacket);
		av_frame_free(&pFrame);
		if(pSws)
			sws_freeContext(pSws);
		if(pCodecCtx)
			avcodec_free_context(&pCodecCtx);
		if(pFmt)
			avformat_close_input(&pFmt);
		if(pAvio)
		{
			av_freep(&pAvio->buffer);
			avio_context_free(&pAvio);
		}
	};

	const AVInputFormat *pInputFmt = nullptr;
	const char *pExt = pContextName ? str_rchr(pContextName, '.') : nullptr;
	if(pExt)
	{
		if(str_comp_nocase(pExt, ".jpg") == 0 || str_comp_nocase(pExt, ".jpeg") == 0)
			pInputFmt = av_find_input_format("jpeg_pipe");
		else if(str_comp_nocase(pExt, ".png") == 0)
			pInputFmt = av_find_input_format("png_pipe");
		else if(str_comp_nocase(pExt, ".webp") == 0)
			pInputFmt = av_find_input_format("webp_pipe");
		else if(str_comp_nocase(pExt, ".gif") == 0)
			pInputFmt = av_find_input_format("gif");
		else if(str_comp_nocase(pExt, ".bmp") == 0)
			pInputFmt = av_find_input_format("bmp_pipe");
	}

	int OpenRes = avformat_open_input(&pFmt, pContextName, pInputFmt, nullptr);
	if(OpenRes < 0 && pInputFmt != nullptr)
		OpenRes = avformat_open_input(&pFmt, pContextName, nullptr, nullptr);
	if(OpenRes < 0)
	{
		Cleanup();
		return false;
	}

	if(avformat_find_stream_info(pFmt, nullptr) < 0)
	{
		Cleanup();
		return false;
	}

	const int StreamIdx = av_find_best_stream(pFmt, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
	if(StreamIdx < 0)
	{
		Cleanup();
		return false;
	}

	const AVStream *pStream = pFmt->streams[StreamIdx];
	const AVCodec *pCodec = avcodec_find_decoder(pStream->codecpar->codec_id);
	if(!pCodec)
	{
		Cleanup();
		return false;
	}

	pCodecCtx = avcodec_alloc_context3(pCodec);
	if(!pCodecCtx || avcodec_parameters_to_context(pCodecCtx, pStream->codecpar) < 0 || avcodec_open2(pCodecCtx, pCodec, nullptr) < 0)
	{
		Cleanup();
		return false;
	}

	pPacket = av_packet_alloc();
	pFrame = av_frame_alloc();
	if(!pPacket || !pFrame)
	{
		Cleanup();
		return false;
	}

	bool GotFrame = false;
	while(av_read_frame(pFmt, pPacket) >= 0 && !GotFrame)
	{
		if(pPacket->stream_index == StreamIdx && avcodec_send_packet(pCodecCtx, pPacket) >= 0)
		{
			while(!GotFrame)
			{
				const int Res = avcodec_receive_frame(pCodecCtx, pFrame);
				if(Res == 0)
				{
					GotFrame = true;
					break;
				}
				break;
			}
		}
		av_packet_unref(pPacket);
	}

	if(!GotFrame)
	{
		avcodec_send_packet(pCodecCtx, nullptr);
		if(avcodec_receive_frame(pCodecCtx, pFrame) == 0)
			GotFrame = true;
	}

	if(!GotFrame || pFrame->width <= 0 || pFrame->height <= 0)
	{
		Cleanup();
		return false;
	}

	pSws = sws_getContext(
		pFrame->width, pFrame->height, (AVPixelFormat)pFrame->format,
		pFrame->width, pFrame->height, AV_PIX_FMT_RGBA,
		SWS_BILINEAR, nullptr, nullptr, nullptr);
	if(!pSws)
	{
		Cleanup();
		return false;
	}

	Image.m_Width = pFrame->width;
	Image.m_Height = pFrame->height;
	Image.m_Format = CImageInfo::FORMAT_RGBA;
	Image.m_pData = static_cast<uint8_t *>(malloc(Image.DataSize()));
	if(!Image.m_pData)
	{
		Image.Free();
		Cleanup();
		return false;
	}

	uint8_t *apDest[4] = {Image.m_pData, nullptr, nullptr, nullptr};
	int aLinesize[4] = {(int)(Image.m_Width * 4), 0, 0, 0};
	const int ScaledRows = sws_scale(pSws, pFrame->data, pFrame->linesize, 0, pFrame->height, apDest, aLinesize);
	if(ScaledRows != pFrame->height)
	{
		Image.Free();
		Cleanup();
		return false;
	}

	Cleanup();
	return true;
}
#endif

static std::filesystem::path Utf8ToFsPath(const std::string &Utf8)
{
#if defined(CONF_FAMILY_WINDOWS)
	return std::filesystem::path(windows_utf8_to_wide(Utf8.c_str()));
#else
	return std::filesystem::path(Utf8);
#endif
}

static std::string FsPathToUtf8(const std::filesystem::path &Path)
{
#if defined(CONF_FAMILY_WINDOWS)
	if(auto Opt = windows_wide_to_utf8(Path.wstring().c_str()))
		return *Opt;
	return Path.string();
#else
	return Path.string();
#endif
}

static bool ReadFileBytes(const std::filesystem::path &Path, std::vector<uint8_t> &vOutBytes)
{
	vOutBytes.clear();
#if defined(CONF_FAMILY_WINDOWS)
	FILE *pFile = _wfopen(Path.c_str(), L"rb");
	if(!pFile)
		return false;
	if(fseek(pFile, 0, SEEK_END) != 0)
	{
		fclose(pFile);
		return false;
	}
	const long FileLen = ftell(pFile);
	if(FileLen <= 0 || fseek(pFile, 0, SEEK_SET) != 0)
	{
		fclose(pFile);
		return false;
	}
	vOutBytes.resize(static_cast<size_t>(FileLen));
	const size_t ReadBytes = fread(vOutBytes.data(), 1, vOutBytes.size(), pFile);
	fclose(pFile);
	if(ReadBytes != vOutBytes.size())
	{
		vOutBytes.clear();
		return false;
	}
	return true;
#else
	std::string Utf8 = FsPathToUtf8(Path);
	IOHANDLE File = io_open(Utf8.c_str(), IOFLAG_READ);
	if(!File)
		return false;
	void *pData = nullptr;
	unsigned Size = 0;
	const bool Ok = io_read_all(File, &pData, &Size) && pData && Size > 0;
	io_close(File);
	if(Ok)
		vOutBytes.assign(static_cast<const uint8_t *>(pData), static_cast<const uint8_t *>(pData) + Size);
	free(pData);
	return Ok;
#endif
}

static bool IsSupportedBackgroundExtension(const std::string &ExtLower)
{
	return ExtLower == ".png" || ExtLower == ".jpg" || ExtLower == ".jpeg" || ExtLower == ".webp" ||
	       ExtLower == ".bmp" || ExtLower == ".tga" || ExtLower == ".gif";
}

static bool HasPngSignature(const uint8_t *pData, size_t Size)
{
	static const uint8_t s_aPngSig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	return Size >= sizeof(s_aPngSig) && std::memcmp(pData, s_aPngSig, sizeof(s_aPngSig)) == 0;
}

static bool HasJpegSignature(const uint8_t *pData, size_t Size)
{
	return Size >= 3 && pData[0] == 0xFF && pData[1] == 0xD8 && pData[2] == 0xFF;
}

#if defined(CONF_FAMILY_WINDOWS)
static bool LoadImageWithWic(const uint8_t *pData, size_t DataSize, CImageInfo &Image)
{
	if(!pData || DataSize == 0)
		return false;

	// Define WIC GUIDs locally to avoid requiring windowscodecs.lib import library
	static const GUID kClsidWicImagingFactory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
	static const GUID kIidIWicImagingFactory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
	static const GUID kGuidWicPixelFormat32bppRgba = {0xf5c7ad2d, 0x6a8d, 0x43dd, {0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9}};

	const HRESULT ComHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	const bool NeedCoUninit = (ComHr == S_OK || ComHr == S_FALSE);
	if(FAILED(ComHr) && ComHr != RPC_E_CHANGED_MODE)
		return false;

	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, DataSize);
	if(!hMem)
	{
		if(NeedCoUninit)
			CoUninitialize();
		return false;
	}
	void *pLocked = GlobalLock(hMem);
	if(!pLocked)
	{
		GlobalFree(hMem);
		if(NeedCoUninit)
			CoUninitialize();
		return false;
	}
	std::memcpy(pLocked, pData, DataSize);
	GlobalUnlock(hMem);

	IStream *pStream = nullptr;
	if(FAILED(CreateStreamOnHGlobal(hMem, TRUE, &pStream)) || !pStream)
	{
		GlobalFree(hMem);
		if(NeedCoUninit)
			CoUninitialize();
		return false;
	}

	IWICImagingFactory *pFactory = nullptr;
	IWICBitmapDecoder *pDecoder = nullptr;
	IWICBitmapFrameDecode *pFrame = nullptr;
	IWICFormatConverter *pConverter = nullptr;
	bool Ok = false;

	if(SUCCEEDED(CoCreateInstance(kClsidWicImagingFactory, nullptr, CLSCTX_INPROC_SERVER, kIidIWicImagingFactory, reinterpret_cast<void **>(&pFactory))) && pFactory)
	{
		if(SUCCEEDED(pFactory->CreateDecoderFromStream(pStream, nullptr, WICDecodeMetadataCacheOnDemand, &pDecoder)) && pDecoder)
		{
			if(SUCCEEDED(pDecoder->GetFrame(0, &pFrame)) && pFrame)
			{
				UINT Width = 0, Height = 0;
				if(SUCCEEDED(pFrame->GetSize(&Width, &Height)) && Width > 0 && Height > 0)
				{
					if(SUCCEEDED(pFactory->CreateFormatConverter(&pConverter)) && pConverter)
					{
						if(SUCCEEDED(pConverter->Initialize(pFrame, kGuidWicPixelFormat32bppRgba, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
						{
							const size_t Stride = static_cast<size_t>(Width) * 4;
							const size_t TotalBytes = Stride * static_cast<size_t>(Height);
							uint8_t *pPixels = static_cast<uint8_t *>(malloc(TotalBytes));
							if(pPixels)
							{
								if(SUCCEEDED(pConverter->CopyPixels(nullptr, static_cast<UINT>(Stride), static_cast<UINT>(TotalBytes), pPixels)))
								{
									Image.m_Width = static_cast<size_t>(Width);
									Image.m_Height = static_cast<size_t>(Height);
									Image.m_Format = CImageInfo::FORMAT_RGBA;
									Image.m_pData = pPixels;
									Ok = true;
								}
								else
								{
									free(pPixels);
								}
							}
						}
					}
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
	pStream->Release();
	if(NeedCoUninit)
		CoUninitialize();

	return Ok;
}
#endif

static bool LoadImageWithStb(const uint8_t *pData, size_t DataSize, CImageInfo &Image)
{
	if(!pData || DataSize == 0 || DataSize > static_cast<size_t>(INT_MAX))
		return false;

	int W = 0, H = 0, Channels = 0;
	stbi_uc *pDecoded = stbi_load_from_memory(pData, static_cast<int>(DataSize), &W, &H, &Channels, 4);
	if(!pDecoded || W <= 0 || H <= 0)
	{
		if(pDecoded)
			stbi_image_free(pDecoded);
		return false;
	}

	const size_t TotalBytes = static_cast<size_t>(W) * static_cast<size_t>(H) * 4;
	uint8_t *pPixels = static_cast<uint8_t *>(malloc(TotalBytes));
	if(!pPixels)
	{
		stbi_image_free(pDecoded);
		return false;
	}

	std::memcpy(pPixels, pDecoded, TotalBytes);
	stbi_image_free(pDecoded);

	Image.m_Width = static_cast<size_t>(W);
	Image.m_Height = static_cast<size_t>(H);
	Image.m_Format = CImageInfo::FORMAT_RGBA;
	Image.m_pData = pPixels;
	return true;
}

static void EnsureRgbaAndFitMaxDimension(CImageInfo &Image, size_t MaxDimension)
{
	if(!Image.m_pData || Image.m_Width == 0 || Image.m_Height == 0)
		return;

	if(Image.m_Format == CImageInfo::FORMAT_RGB)
	{
		const size_t NumPixels = Image.m_Width * Image.m_Height;
		uint8_t *pRgba = static_cast<uint8_t *>(malloc(NumPixels * 4));
		if(!pRgba)
			return;
		for(size_t i = 0; i < NumPixels; ++i)
		{
			pRgba[i * 4 + 0] = Image.m_pData[i * 3 + 0];
			pRgba[i * 4 + 1] = Image.m_pData[i * 3 + 1];
			pRgba[i * 4 + 2] = Image.m_pData[i * 3 + 2];
			pRgba[i * 4 + 3] = 255;
		}
		free(Image.m_pData);
		Image.m_pData = pRgba;
		Image.m_Format = CImageInfo::FORMAT_RGBA;
	}

	if(Image.m_Format != CImageInfo::FORMAT_RGBA)
		return;

	if(Image.m_Width <= MaxDimension && Image.m_Height <= MaxDimension)
		return;

	const double ScaleX = static_cast<double>(MaxDimension) / static_cast<double>(Image.m_Width);
	const double ScaleY = static_cast<double>(MaxDimension) / static_cast<double>(Image.m_Height);
	const double Scale = std::min(ScaleX, ScaleY);
	const size_t NewW = std::max<size_t>(1, static_cast<size_t>(Image.m_Width * Scale));
	const size_t NewH = std::max<size_t>(1, static_cast<size_t>(Image.m_Height * Scale));

	uint8_t *pScaled = static_cast<uint8_t *>(malloc(NewW * NewH * 4));
	if(!pScaled)
		return;

	for(size_t y = 0; y < NewH; ++y)
	{
		const double SrcY = (y + 0.5) * static_cast<double>(Image.m_Height) / static_cast<double>(NewH) - 0.5;
		const size_t y0 = static_cast<size_t>(std::clamp<int>(static_cast<int>(SrcY), 0, static_cast<int>(Image.m_Height) - 1));
		const size_t y1 = std::min(y0 + 1, Image.m_Height - 1);
		const float fy = static_cast<float>(std::clamp(SrcY - static_cast<double>(y0), 0.0, 1.0));

		for(size_t x = 0; x < NewW; ++x)
		{
			const double SrcX = (x + 0.5) * static_cast<double>(Image.m_Width) / static_cast<double>(NewW) - 0.5;
			const size_t x0 = static_cast<size_t>(std::clamp<int>(static_cast<int>(SrcX), 0, static_cast<int>(Image.m_Width) - 1));
			const size_t x1 = std::min(x0 + 1, Image.m_Width - 1);
			const float fx = static_cast<float>(std::clamp(SrcX - static_cast<double>(x0), 0.0, 1.0));

			const uint8_t *p00 = &Image.m_pData[(y0 * Image.m_Width + x0) * 4];
			const uint8_t *p10 = &Image.m_pData[(y0 * Image.m_Width + x1) * 4];
			const uint8_t *p01 = &Image.m_pData[(y1 * Image.m_Width + x0) * 4];
			const uint8_t *p11 = &Image.m_pData[(y1 * Image.m_Width + x1) * 4];

			for(int c = 0; c < 4; ++c)
			{
				const float Top = p00[c] * (1.0f - fx) + p10[c] * fx;
				const float Bot = p01[c] * (1.0f - fx) + p11[c] * fx;
				const float Val = Top * (1.0f - fy) + Bot * fy;
				pScaled[(y * NewW + x) * 4 + c] = static_cast<uint8_t>(std::clamp<int>(static_cast<int>(Val + 0.5f), 0, 255));
			}
		}
	}

	free(Image.m_pData);
	Image.m_pData = pScaled;
	Image.m_Width = NewW;
	Image.m_Height = NewH;
}

CWnklBackground::CWnklBackground()
{
	m_aLoadedFilename[0] = '\0';
	m_aFailedFilename[0] = '\0';
	m_aLastError[0] = '\0';
	m_Texture = IGraphics::CTextureHandle();
}

CWnklBackground::~CWnklBackground()
{
	Shutdown();
}

void CWnklBackground::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	EnsureDirectoryExists();
	RefreshList();

	if(g_Config.m_WnklBackground[0] != '\0')
	{
		LoadBackground(g_Config.m_WnklBackground);
	}
}

void CWnklBackground::Shutdown()
{
	Unload();
}

std::string CWnklBackground::GetBackgroundDirectory() const
{
	char aStoragePath[512];
	if(fs_storage_path("DDNet", aStoragePath, sizeof(aStoragePath)) == 0)
	{
		return std::string(aStoragePath) + "/arkaplan";
	}
	const char *pAppData = getenv("APPDATA");
	if(pAppData)
		return std::string(pAppData) + "/DDNet/arkaplan";
	return "DDNet/arkaplan";
}

void CWnklBackground::EnsureDirectoryExists()
{
	const std::filesystem::path DirPath = Utf8ToFsPath(GetBackgroundDirectory());
	std::error_code ec;
	std::filesystem::create_directories(DirPath, ec);
}

void CWnklBackground::RefreshList()
{
	m_aFailedFilename[0] = '\0';
	EnsureDirectoryExists();
	const std::filesystem::path DirPath = Utf8ToFsPath(GetBackgroundDirectory());
	std::error_code ec;
	std::vector<std::string> vFound;
	if(std::filesystem::exists(DirPath, ec))
	{
		for(const auto &entry : std::filesystem::directory_iterator(DirPath, ec))
		{
			if(!entry.is_regular_file(ec))
				continue;
			std::string Ext = FsPathToUtf8(entry.path().extension());
			std::transform(Ext.begin(), Ext.end(), Ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if(IsSupportedBackgroundExtension(Ext))
			{
				vFound.push_back(FsPathToUtf8(entry.path().filename()));
			}
		}
	}

	std::sort(vFound.begin(), vFound.end(), [](const std::string &Left, const std::string &Right) {
		return str_comp_nocase(Left.c_str(), Right.c_str()) < 0;
	});

	m_vFiles = std::move(vFound);
	m_ListInitialized = true;
	m_LastAutoRefreshTime = time_get();
}

void CWnklBackground::AutoRefresh()
{
	const int64_t Now = time_get();
	if(m_ListInitialized && (Now - m_LastAutoRefreshTime) < time_freq())
		return;

	m_LastAutoRefreshTime = Now;
	std::vector<std::string> vPrev = m_vFiles;
	EnsureDirectoryExists();
	const std::filesystem::path DirPath = Utf8ToFsPath(GetBackgroundDirectory());
	std::error_code ec;
	std::vector<std::string> vFound;
	if(std::filesystem::exists(DirPath, ec))
	{
		for(const auto &entry : std::filesystem::directory_iterator(DirPath, ec))
		{
			if(!entry.is_regular_file(ec))
				continue;
			std::string Ext = FsPathToUtf8(entry.path().extension());
			std::transform(Ext.begin(), Ext.end(), Ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if(IsSupportedBackgroundExtension(Ext))
			{
				vFound.push_back(FsPathToUtf8(entry.path().filename()));
			}
		}
	}

	std::sort(vFound.begin(), vFound.end(), [](const std::string &Left, const std::string &Right) {
		return str_comp_nocase(Left.c_str(), Right.c_str()) < 0;
	});

	if(vFound != vPrev || !m_ListInitialized)
	{
		m_vFiles = std::move(vFound);
		m_ListInitialized = true;
		m_aFailedFilename[0] = '\0';
	}
}

void CWnklBackground::OpenFolder()
{
	EnsureDirectoryExists();
	std::filesystem::path DirPath = Utf8ToFsPath(GetBackgroundDirectory());
	DirPath.make_preferred();
	const std::string DirUtf8 = FsPathToUtf8(DirPath);
	if(m_pClient && m_pClient->Client())
	{
		m_pClient->Client()->ViewFile(DirUtf8.c_str());
	}
}

void CWnklBackground::Unload()
{
	if(m_Texture.IsValid() && m_pClient && m_pClient->Graphics())
	{
		m_pClient->Graphics()->UnloadTexture(&m_Texture);
	}
	m_Texture = IGraphics::CTextureHandle();
	m_aLoadedFilename[0] = '\0';
	m_ImageWidth = 0;
	m_ImageHeight = 0;
}

bool CWnklBackground::LoadBackground(const char *pFilename)
{
	if(!m_pClient || !m_pClient->Graphics() || !m_pClient->Storage())
		return false;

	if(!pFilename || pFilename[0] == '\0')
	{
		Unload();
		m_aLastError[0] = '\0';
		return false;
	}

	const std::string TargetFilename(pFilename);
	m_aFailedFilename[0] = '\0';
	m_aLastError[0] = '\0';

	const std::filesystem::path DirPath = Utf8ToFsPath(GetBackgroundDirectory());
	const std::filesystem::path FilePath = DirPath / Utf8ToFsPath(TargetFilename);
	const std::string FilePathUtf8 = FsPathToUtf8(FilePath);

	std::error_code ec;
	if(!std::filesystem::exists(FilePath, ec))
	{
		log_error("wnkl_bg", "Background file does not exist: %s", FilePathUtf8.c_str());
		str_format(m_aLastError, sizeof(m_aLastError), "Dosya bulunamadi: %s", TargetFilename.c_str());
		str_copy(m_aFailedFilename, TargetFilename.c_str(), sizeof(m_aFailedFilename));
		Unload();
		return false;
	}

	std::vector<uint8_t> vBytes;
	if(!ReadFileBytes(FilePath, vBytes) || vBytes.empty())
	{
		log_error("wnkl_bg", "Failed to read background file bytes: %s", FilePathUtf8.c_str());
		str_format(m_aLastError, sizeof(m_aLastError), "Dosya okunamadi: %s", TargetFilename.c_str());
		str_copy(m_aFailedFilename, TargetFilename.c_str(), sizeof(m_aFailedFilename));
		Unload();
		return false;
	}

	CImageInfo Image;
	bool Loaded = false;

	// 1. Native PNG loader for standard RGB/RGBA PNGs
	if(HasPngSignature(vBytes.data(), vBytes.size()))
	{
		CByteBufferReader Reader(vBytes.data(), vBytes.size());
		int PngliteIncompatible = 0;
		if(CImageLoader::LoadPng(Reader, TargetFilename.c_str(), Image, PngliteIncompatible))
		{
			if(Image.m_Format == CImageInfo::FORMAT_RGB || Image.m_Format == CImageInfo::FORMAT_RGBA)
				Loaded = true;
			else
				Image.Free();
		}
	}

	// 2. Native JPEG loader (libjpeg-turbo in engine-gfx)
	if(!Loaded && HasJpegSignature(vBytes.data(), vBytes.size()))
	{
		IOHANDLE File = io_open(FilePathUtf8.c_str(), IOFLAG_READ);
		if(File)
		{
			Loaded = CImageLoader::LoadJpg(File, TargetFilename.c_str(), Image);
		}
	}

	// 3. Universal stb_image decoder (baseline/progressive JPEG, any PNG depth/grayscale/palette, BMP, TGA, GIF, PSD)
	if(!Loaded)
	{
		Loaded = LoadImageWithStb(vBytes.data(), vBytes.size(), Image);
	}

	// 4. Windows WIC decoder fallback (WebP, AVIF, HEIC, TIFF, CMYK JPEG, ICO, etc.)
#if defined(CONF_FAMILY_WINDOWS)
	if(!Loaded)
	{
		Loaded = LoadImageWithWic(vBytes.data(), vBytes.size(), Image);
	}
#endif

	// 5. FFmpeg fallback (if demuxer/decoder available)
#if defined(CONF_VIDEORECORDER)
	if(!Loaded)
	{
		Loaded = LoadImageFromMemoryFfmpeg(vBytes.data(), vBytes.size(), TargetFilename.c_str(), Image);
	}
#endif

	if(!Loaded || !Image.m_pData || Image.m_Width == 0 || Image.m_Height == 0)
	{
		Image.Free();
		log_error("wnkl_bg", "Could not decode image '%s'", TargetFilename.c_str());
		str_format(m_aLastError, sizeof(m_aLastError), "Resim formati cozulemedi: %s", TargetFilename.c_str());
		str_copy(m_aFailedFilename, TargetFilename.c_str(), sizeof(m_aFailedFilename));
		return false;
	}

	EnsureRgbaAndFitMaxDimension(Image, 4096);

	Unload();

	m_ImageWidth = static_cast<int>(Image.m_Width);
	m_ImageHeight = static_cast<int>(Image.m_Height);
	m_Texture = m_pClient->Graphics()->LoadTextureRawMove(Image, 0, TargetFilename.c_str());
	if(Image.m_pData)
		Image.Free();

	if(m_Texture.IsValid() && !m_Texture.IsNullTexture())
	{
		str_copy(m_aLoadedFilename, TargetFilename.c_str(), sizeof(m_aLoadedFilename));
		m_aFailedFilename[0] = '\0';
		m_aLastError[0] = '\0';
		log_info("wnkl_bg", "Background successfully loaded and uploaded to GPU: %s (%dx%d)", TargetFilename.c_str(), m_ImageWidth, m_ImageHeight);
		return true;
	}

	log_error("wnkl_bg", "LoadTextureRawMove failed for '%s'", TargetFilename.c_str());
	str_format(m_aLastError, sizeof(m_aLastError), "GPU doku yuklemesi basarisiz: %s", TargetFilename.c_str());
	m_Texture = IGraphics::CTextureHandle();
	m_ImageWidth = 0;
	m_ImageHeight = 0;
	str_copy(m_aFailedFilename, TargetFilename.c_str(), sizeof(m_aFailedFilename));
	return false;
}

void CWnklBackground::CheckAndReloadConfig()
{
	if(g_Config.m_WnklBackground[0] == '\0')
	{
		if(m_Texture.IsValid())
			Unload();
		return;
	}

	if(str_comp(m_aLoadedFilename, g_Config.m_WnklBackground) != 0 && str_comp(m_aFailedFilename, g_Config.m_WnklBackground) != 0)
	{
		LoadBackground(g_Config.m_WnklBackground);
	}
}

bool CWnklBackground::Render(float ScreenWidth, float ScreenHeight)
{
	CheckAndReloadConfig();

	if(!m_Texture.IsValid() || m_Texture.IsNullTexture())
		return false;

	IGraphics *pGraphics = m_pClient->Graphics();

	const float StandardH = 300.0f;
	const float StandardW = StandardH * ((float)pGraphics->WindowWidth() / (float)maximum(pGraphics->WindowHeight(), 1));
	pGraphics->MapScreen(0.0f, 0.0f, StandardW, StandardH);

	float ScreenAspect = StandardW / StandardH;
	float ImgAspect = (float)m_ImageWidth / (float)maximum(m_ImageHeight, 1);
	if(m_ImageWidth <= 0 || m_ImageHeight <= 0)
		ImgAspect = 16.0f / 9.0f;

	float DrawW = StandardW;
	float DrawH = StandardH;
	float DrawX = 0.0f;
	float DrawY = 0.0f;

	if(ImgAspect > ScreenAspect)
	{
		DrawW = StandardH * ImgAspect;
		DrawX = (StandardW - DrawW) / 2.0f;
	}
	else
	{
		DrawH = StandardW / ImgAspect;
		DrawY = (StandardH - DrawH) / 2.0f;
	}

	pGraphics->ClipDisable();
	pGraphics->BlendNormal();
	pGraphics->WrapClamp();
	pGraphics->TextureSet(m_Texture);
	pGraphics->QuadsBegin();
	pGraphics->QuadsSetSubset(0.0f, 0.0f, 1.0f, 1.0f);
	pGraphics->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	const IGraphics::CQuadItem Quad(DrawX, DrawY, DrawW, DrawH);
	pGraphics->QuadsDrawTL(&Quad, 1);
	pGraphics->QuadsEnd();
	pGraphics->TextureClear();
	pGraphics->WrapNormal();

	m_pClient->Ui()->MapScreen();
	return true;
}
