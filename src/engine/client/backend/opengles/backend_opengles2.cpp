#include "backend_opengles2.h"

#if defined(CONF_BACKEND_OPENGL_ES) || defined(CONF_BACKEND_OPENGL_ES3)

#include <GLES2/gl2.h>

#include <base/dbg.h>
#include <base/log.h>
#include <base/system.h>

#include <engine/client/backend/glsl_shader_compiler.h>
#include <engine/client/backend/opengl/gles_utils.h>
#include <engine/client/backend_sdl.h>
#include <engine/gfx/image_manipulation.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#define GLES_CLASS_DEFINES_DO_DEFINE
#include "gles_class_defines.h"
#undef GLES_CLASS_DEFINES_DO_DEFINE
#define BACKEND_AS_OPENGL_ES 1
#include <engine/client/backend/opengl/opengl_sl.h>
#include <engine/client/backend/opengl/opengl_sl_program.h>
#undef BACKEND_AS_OPENGL_ES
#include "gles_class_defines.h"

#include <cstdlib>
#include <cstring>

static uint8_t *ConvertAlphaToLuminanceAlpha(const uint8_t *pAlphaData, size_t Width, size_t Height)
{
	const size_t PixelCount = Width * Height;
	uint8_t *pOut = static_cast<uint8_t *>(malloc(PixelCount * 2));
	if(!pOut)
		return nullptr;
	for(size_t i = 0; i < PixelCount; ++i)
	{
		pOut[i * 2] = 255;
		pOut[i * 2 + 1] = pAlphaData[i];
	}
	return pOut;
}

size_t CCommandProcessorFragment_OpenGLES2::GLFormatToPixelSize(int GLFormat)
{
	switch(GLFormat)
	{
	case GL_RGBA: return 4;
	case GL_RGB: return 3;
	case GL_LUMINANCE_ALPHA: return 2;
	case GL_ALPHA:
	case GL_LUMINANCE: return 1;
	default: return 4;
	}
}

CCommandProcessorFragment_OpenGLES2::CCommandProcessorFragment_OpenGLES2()
{
	m_vTextures.resize(CCommandBuffer::MAX_TEXTURES);
}

bool CCommandProcessorFragment_OpenGLES2::Cmd_Init(const SCommand_Init *pCommand)
{
	const char *pVendor = reinterpret_cast<const char *>(glGetString(GL_VENDOR));
	const char *pVersion = reinterpret_cast<const char *>(glGetString(GL_VERSION));
	const char *pRenderer = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
	str_copy(pCommand->m_pVendorString, pVendor ? pVendor : "unknown", GPU_INFO_STRING_SIZE);
	str_copy(pCommand->m_pVersionString, pVersion ? pVersion : "OpenGL ES 2.0", GPU_INFO_STRING_SIZE);
	str_copy(pCommand->m_pRendererString, pRenderer ? pRenderer : "unknown", GPU_INFO_STRING_SIZE);

	int DetectedMajor = 2;
	int DetectedMinor = 0;
	int DetectedPatch = 0;
	ParseGlesVersionString(pVersion, DetectedMajor, DetectedMinor, DetectedPatch);
	if(DetectedMajor < 2)
	{
		*pCommand->m_pInitError = -1;
		*pCommand->m_pErrStringPtr = "OpenGL ES 2.0 or higher is required.";
		return false;
	}

	const char *pExtensions = reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS));
	m_HasNPOTTextures = pExtensions && (str_find(pExtensions, "GL_OES_texture_npot") != nullptr || str_find(pExtensions, "GL_ARB_texture_non_power_of_two") != nullptr);

	pCommand->m_pCapabilities->m_ContextMajor = 2;
	pCommand->m_pCapabilities->m_ContextMinor = 0;
	pCommand->m_pCapabilities->m_ContextPatch = 0;
	pCommand->m_pCapabilities->m_TileBuffering = false;
	pCommand->m_pCapabilities->m_QuadBuffering = false;
	pCommand->m_pCapabilities->m_TextBuffering = false;
	pCommand->m_pCapabilities->m_QuadContainerBuffering = false;
	pCommand->m_pCapabilities->m_MipMapping = true;
	pCommand->m_pCapabilities->m_NPOTTextures = m_HasNPOTTextures;
	pCommand->m_pCapabilities->m_3DTextures = false;
	pCommand->m_pCapabilities->m_2DArrayTextures = false;
	pCommand->m_pCapabilities->m_2DArrayTexturesAsExtension = false;
	pCommand->m_pCapabilities->m_ShaderSupport = true;
	pCommand->m_pCapabilities->m_TrianglesAsQuads = true;

	m_pTextureMemoryUsage = pCommand->m_pTextureMemoryUsage;
	m_pTextureMemoryUsage->store(0, std::memory_order_relaxed);
	m_LastBlendMode = EBlendMode::ALPHA;
	m_LastClipEnable = false;
	m_MaxTexSize = -1;
	m_LastScreenTL = vec2(-1.f, -1.f);
	m_LastScreenBR = vec2(-1.f, -1.f);
	m_LastProgramId = 0;
	m_LastBoundTexture = -1;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &m_MaxTexSize);

	CGLSLCompiler ShaderCompiler(2, 0, 0, true, 0.0f);
	ShaderCompiler.SetTextureReplaceType(CGLSLCompiler::GLSL_COMPILER_TEXTURE_REPLACE_TYPE_2D);

	m_pPrimitiveProgram = new CGLSL_ESProgram();
	m_pPrimitiveProgramTextured = new CGLSL_ESProgram();

	auto BuildPrimitiveProgram = [&](CGLSL_ESProgram *pProgram, bool Textured, int &OutLocPos, int &OutLocSampler) -> bool {
		CGLSL_ES VertShader;
		CGLSL_ES FragShader;
		ShaderCompiler.ClearDefines();
		if(Textured)
			ShaderCompiler.AddDefine("TW_TEXTURED", "");
		if(!VertShader.LoadShader(&ShaderCompiler, pCommand->m_pStorage, "shader/prim.vert", GL_VERTEX_SHADER) ||
			!FragShader.LoadShader(&ShaderCompiler, pCommand->m_pStorage, "shader/prim.frag", GL_FRAGMENT_SHADER))
		{
			ShaderCompiler.ClearDefines();
			return false;
		}
		ShaderCompiler.ClearDefines();

		pProgram->CreateProgram();
		pProgram->AddShader(&VertShader);
		pProgram->AddShader(&FragShader);
		glBindAttribLocation(pProgram->GetProgramId(), 0, "inVertex");
		glBindAttribLocation(pProgram->GetProgramId(), 1, "inVertexTexCoord");
		glBindAttribLocation(pProgram->GetProgramId(), 2, "inVertexColor");
		if(!pProgram->LinkProgram())
			return false;

		pProgram->UseProgram();
		OutLocPos = pProgram->GetUniformLoc("gPos");
		OutLocSampler = Textured ? pProgram->GetUniformLoc("gTextureSampler") : -1;
		if(OutLocSampler >= 0)
			pProgram->SetUniform(OutLocSampler, 0);
		return OutLocPos >= 0;
	};

	if(!BuildPrimitiveProgram(m_pPrimitiveProgram, false, m_LocPosUntextured, m_LocSamplerTextured) ||
		!BuildPrimitiveProgram(m_pPrimitiveProgramTextured, true, m_LocPosTextured, m_LocSamplerTextured))
	{
		*pCommand->m_pInitError = -1;
		*pCommand->m_pErrStringPtr = "Failed to compile/link OpenGL ES 2.0 primitive shaders.";
		delete m_pPrimitiveProgram;
		delete m_pPrimitiveProgramTextured;
		m_pPrimitiveProgram = nullptr;
		m_pPrimitiveProgramTextured = nullptr;
		return false;
	}
	glUseProgram(0);

	glGenBuffers(GLES2_MAX_STREAM_BUFFER_COUNT, m_aStreamVBOs);
	glGenBuffers(1, &m_QuadIndexBuffer);
	uint16_t *pIndices = new uint16_t[CCommandBuffer::MAX_VERTICES / 4 * 6];
	uint16_t BaseVert = 0;
	for(size_t i = 0; i < CCommandBuffer::MAX_VERTICES / 4 * 6; i += 6)
	{
		pIndices[i] = BaseVert;
		pIndices[i + 1] = BaseVert + 1;
		pIndices[i + 2] = BaseVert + 2;
		pIndices[i + 3] = BaseVert;
		pIndices[i + 4] = BaseVert + 2;
		pIndices[i + 5] = BaseVert + 3;
		BaseVert += 4;
	}
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_QuadIndexBuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint16_t) * CCommandBuffer::MAX_VERTICES / 4 * 6, pIndices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	delete[] pIndices;

	log_info("gfx", "Initialized OpenGL ES 2.0 fallback renderer (max_tex=%d, npot=%d)", m_MaxTexSize, (int)m_HasNPOTTextures);
	return true;
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Shutdown(const SCommand_Shutdown *pCommand)
{
	(void)pCommand;
	glUseProgram(0);
	if(m_pPrimitiveProgram)
	{
		m_pPrimitiveProgram->DeleteProgram();
		delete m_pPrimitiveProgram;
		m_pPrimitiveProgram = nullptr;
	}
	if(m_pPrimitiveProgramTextured)
	{
		m_pPrimitiveProgramTextured->DeleteProgram();
		delete m_pPrimitiveProgramTextured;
		m_pPrimitiveProgramTextured = nullptr;
	}
	if(m_aStreamVBOs[0] != 0)
		glDeleteBuffers(GLES2_MAX_STREAM_BUFFER_COUNT, m_aStreamVBOs);
	if(m_QuadIndexBuffer != 0)
		glDeleteBuffers(1, &m_QuadIndexBuffer);
	for(int i = 0; i < (int)m_vTextures.size(); ++i)
		DestroyTexture(i);
}

void CCommandProcessorFragment_OpenGLES2::DestroyTexture(int Slot)
{
	if(Slot < 0 || Slot >= (int)m_vTextures.size())
		return;
	if(m_pTextureMemoryUsage && m_vTextures[Slot].m_MemSize > 0)
	{
		m_pTextureMemoryUsage->store(m_pTextureMemoryUsage->load(std::memory_order_relaxed) - m_vTextures[Slot].m_MemSize, std::memory_order_relaxed);
	}
	if(m_vTextures[Slot].m_Tex != 0)
		glDeleteTextures(1, &m_vTextures[Slot].m_Tex);
	m_vTextures[Slot] = CTexture{};
	if(m_LastBoundTexture == Slot)
		m_LastBoundTexture = -1;
}

void CCommandProcessorFragment_OpenGLES2::TextureCreate(int Slot, int Width, int Height, int GLFormat, int Flags, uint8_t *pTexData, bool IsAlphaOnly)
{
	if(!pTexData || Width <= 0 || Height <= 0)
	{
		free(pTexData);
		return;
	}

	if(m_MaxTexSize == -1)
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &m_MaxTexSize);

	while(Slot >= (int)m_vTextures.size())
		m_vTextures.resize(m_vTextures.size() * 2);

	m_vTextures[Slot] = CTexture{};
	m_vTextures[Slot].m_IsAlphaOnly = IsAlphaOnly;

	int UploadFormat = GLFormat;
	if(IsAlphaOnly)
	{
		// GLSL ES 1.00 prim.frag reads texture2D * vertColor; expanding GL_ALPHA to GL_LUMINANCE_ALPHA
		// ensures RGB channels sample as 1.0 so colored text does not turn black.
		uint8_t *pLumAlpha = ConvertAlphaToLuminanceAlpha(pTexData, (size_t)Width, (size_t)Height);
		free(pTexData);
		pTexData = pLumAlpha;
		UploadFormat = GL_LUMINANCE_ALPHA;
		if(!pTexData)
			return;
	}

	if(!m_HasNPOTTextures)
	{
		int PotW = HighestBit(Width);
		int PotH = HighestBit(Height);
		if(PotW < 1)
			PotW = 1;
		if(PotH < 1)
			PotH = 1;
		if(Width != PotW || Height != PotH)
		{
			uint8_t *pTmp = ResizeImage(pTexData, Width, Height, PotW, PotH, GLFormatToPixelSize(UploadFormat));
			free(pTexData);
			pTexData = pTmp;
			m_vTextures[Slot].m_ResizeWidth = (float)PotW / (float)Width;
			m_vTextures[Slot].m_ResizeHeight = (float)PotH / (float)Height;
			Width = PotW;
			Height = PotH;
		}
	}

	int RescaleCount = 0;
	const int QualityCap = ShouldDownscaleTextureForQuality(Width, Height, g_Config.m_GfxTextureQuality, Flags, IsAlphaOnly) ? g_Config.m_GfxTextureQuality : 2;
	int TargetW = Width;
	int TargetH = Height;
	if(ComputeDownsampledTextureSize(Width, Height, QualityCap, m_MaxTexSize, TargetW, TargetH, RescaleCount))
	{
		uint8_t *pTmp = ResizeImage(pTexData, Width, Height, TargetW, TargetH, GLFormatToPixelSize(UploadFormat));
		free(pTexData);
		pTexData = pTmp;
		Width = TargetW;
		Height = TargetH;
	}

	m_vTextures[Slot].m_Width = Width;
	m_vTextures[Slot].m_Height = Height;
	m_vTextures[Slot].m_RescaleCount = RescaleCount;

	if((Flags & TextureFlag::NO_2D_TEXTURE) == 0)
	{
		glGenTextures(1, &m_vTextures[Slot].m_Tex);
		glBindTexture(GL_TEXTURE_2D, m_vTextures[Slot].m_Tex);
		m_LastBoundTexture = Slot;

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		if(Flags & TextureFlag::NO_MIPMAPS)
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexImage2D(GL_TEXTURE_2D, 0, UploadFormat, Width, Height, 0, UploadFormat, GL_UNSIGNED_BYTE, pTexData);
		}
		else
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexImage2D(GL_TEXTURE_2D, 0, UploadFormat, Width, Height, 0, UploadFormat, GL_UNSIGNED_BYTE, pTexData);
			glGenerateMipmap(GL_TEXTURE_2D);
		}
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		m_vTextures[Slot].m_LastWrapMode = EWrapMode::REPEAT;
	}

	const size_t PixelSize = GLFormatToPixelSize(UploadFormat);
	size_t MemSize = (size_t)Width * Height * PixelSize;
	if(!(Flags & TextureFlag::NO_MIPMAPS))
		MemSize = MemSize * 4 / 3;
	m_vTextures[Slot].m_MemSize = (int)MemSize;
	if(m_pTextureMemoryUsage)
		m_pTextureMemoryUsage->store(m_pTextureMemoryUsage->load(std::memory_order_relaxed) + MemSize, std::memory_order_relaxed);

	free(pTexData);
}

void CCommandProcessorFragment_OpenGLES2::TextureUpdate(int Slot, int X, int Y, int Width, int Height, int GLFormat, uint8_t *pTexData, bool IsAlphaOnly)
{
	if(Slot < 0 || Slot >= (int)m_vTextures.size() || m_vTextures[Slot].m_Tex == 0 || !pTexData)
	{
		free(pTexData);
		return;
	}

	int UploadFormat = GLFormat;
	if(IsAlphaOnly)
	{
		uint8_t *pLumAlpha = ConvertAlphaToLuminanceAlpha(pTexData, (size_t)Width, (size_t)Height);
		free(pTexData);
		pTexData = pLumAlpha;
		UploadFormat = GL_LUMINANCE_ALPHA;
		if(!pTexData)
			return;
	}

	if(!m_HasNPOTTextures)
	{
		const float ResizeW = m_vTextures[Slot].m_ResizeWidth;
		const float ResizeH = m_vTextures[Slot].m_ResizeHeight;
		if(ResizeW > 0.f && ResizeH > 0.f)
		{
			const int ResizedW = maximum(1, (int)(Width * ResizeW));
			const int ResizedH = maximum(1, (int)(Height * ResizeH));
			uint8_t *pTmp = ResizeImage(pTexData, Width, Height, ResizedW, ResizedH, GLFormatToPixelSize(UploadFormat));
			free(pTexData);
			pTexData = pTmp;
			X = (int)(X * ResizeW);
			Y = (int)(Y * ResizeH);
			Width = ResizedW;
			Height = ResizedH;
		}
	}

	if(m_vTextures[Slot].m_RescaleCount > 0)
	{
		const int OldW = Width;
		const int OldH = Height;
		for(int i = 0; i < m_vTextures[Slot].m_RescaleCount; ++i)
		{
			Width = maximum(1, Width >> 1);
			Height = maximum(1, Height >> 1);
			X /= 2;
			Y /= 2;
		}
		uint8_t *pTmp = ResizeImage(pTexData, OldW, OldH, Width, Height, GLFormatToPixelSize(UploadFormat));
		free(pTexData);
		pTexData = pTmp;
	}

	glBindTexture(GL_TEXTURE_2D, m_vTextures[Slot].m_Tex);
	m_LastBoundTexture = Slot;
	glTexSubImage2D(GL_TEXTURE_2D, 0, X, Y, Width, Height, UploadFormat, GL_UNSIGNED_BYTE, pTexData);
	free(pTexData);
}

void CCommandProcessorFragment_OpenGLES2::SetState(const CCommandBuffer::SState &State, CGLSL_ESProgram *pProgram, int LocPos, int LocSampler, bool UseTexture)
{
	if(m_LastBlendMode == EBlendMode::NONE)
	{
		m_LastBlendMode = EBlendMode::ALPHA;
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}
	if(State.m_BlendMode != m_LastBlendMode && State.m_BlendMode != EBlendMode::NONE)
	{
		if(State.m_BlendMode == EBlendMode::ADDITIVE)
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
		else
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		m_LastBlendMode = State.m_BlendMode;
	}

	if(State.m_ClipEnable)
	{
		glScissor(State.m_ClipX, State.m_ClipY, State.m_ClipW, State.m_ClipH);
		glEnable(GL_SCISSOR_TEST);
		m_LastClipEnable = true;
	}
	else if(m_LastClipEnable)
	{
		glDisable(GL_SCISSOR_TEST);
		m_LastClipEnable = false;
	}

	if(UseTexture && State.m_Texture >= 0 && State.m_Texture < (int)m_vTextures.size())
	{
		glActiveTexture(GL_TEXTURE0);
		if(m_LastBoundTexture != State.m_Texture)
		{
			glBindTexture(GL_TEXTURE_2D, m_vTextures[State.m_Texture].m_Tex);
			m_LastBoundTexture = State.m_Texture;
		}
		if(m_vTextures[State.m_Texture].m_LastWrapMode != State.m_WrapMode)
		{
			const GLint Wrap = State.m_WrapMode == EWrapMode::CLAMP ? GL_CLAMP_TO_EDGE : GL_REPEAT;
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, Wrap);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, Wrap);
			m_vTextures[State.m_Texture].m_LastWrapMode = State.m_WrapMode;
		}
		if(LocSampler >= 0 && m_LastTextureSampler != 0)
		{
			pProgram->SetUniform(LocSampler, 0);
			m_LastTextureSampler = 0;
		}
	}

	const bool ProgramChanged = (m_LastProgramId != pProgram->GetProgramId());
	if(ProgramChanged || m_LastScreenTL != State.m_ScreenTL || m_LastScreenBR != State.m_ScreenBR)
	{
		m_LastProgramId = pProgram->GetProgramId();
		m_LastScreenTL = State.m_ScreenTL;
		m_LastScreenBR = State.m_ScreenBR;

		const float SpanX = State.m_ScreenBR.x - State.m_ScreenTL.x;
		const float SpanY = State.m_ScreenTL.y - State.m_ScreenBR.y;
		const float ScaleX = SpanX != 0.f ? 2.f / SpanX : 0.f;
		const float TransX = SpanX != 0.f ? -((State.m_ScreenBR.x + State.m_ScreenTL.x) / SpanX) : 0.f;
		const float ScaleY = SpanY != 0.f ? 2.f / SpanY : 0.f;
		const float TransY = SpanY != 0.f ? -((State.m_ScreenTL.y + State.m_ScreenBR.y) / SpanY) : 0.f;

		// Column-major 4x4 matrix corresponding to mat4x2 ortho transform
		const float aMatrix[16] = {
			ScaleX, 0.f, 0.f, 0.f,
			0.f, ScaleY, 0.f, 0.f,
			0.f, 0.f, 1.f, 0.f,
			TransX, TransY, 0.f, 1.f,
		};
		glUniformMatrix4fv(LocPos, 1, GL_FALSE, aMatrix);
	}
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Update_Viewport(const CCommandBuffer::SCommand_Update_Viewport *pCommand)
{
	if(pCommand->m_ByResize)
	{
		m_CanvasWidth = (uint32_t)pCommand->m_Width;
		m_CanvasHeight = (uint32_t)pCommand->m_Height;
	}
	glViewport(pCommand->m_X, pCommand->m_Y, pCommand->m_Width, pCommand->m_Height);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Texture_Create(const CCommandBuffer::SCommand_Texture_Create *pCommand)
{
	TextureCreate(pCommand->m_Slot, (int)pCommand->m_Width, (int)pCommand->m_Height, GL_RGBA, pCommand->m_Flags, pCommand->m_pData, false);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Texture_Destroy(const CCommandBuffer::SCommand_Texture_Destroy *pCommand)
{
	DestroyTexture(pCommand->m_Slot);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_TextTextures_Create(const CCommandBuffer::SCommand_TextTextures_Create *pCommand)
{
	TextureCreate(pCommand->m_Slot, (int)pCommand->m_Width, (int)pCommand->m_Height, GL_ALPHA, TextureFlag::NO_MIPMAPS, pCommand->m_pTextData, true);
	TextureCreate(pCommand->m_SlotOutline, (int)pCommand->m_Width, (int)pCommand->m_Height, GL_ALPHA, TextureFlag::NO_MIPMAPS, pCommand->m_pTextOutlineData, true);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_TextTextures_Destroy(const CCommandBuffer::SCommand_TextTextures_Destroy *pCommand)
{
	DestroyTexture(pCommand->m_Slot);
	DestroyTexture(pCommand->m_SlotOutline);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_TextTexture_Update(const CCommandBuffer::SCommand_TextTexture_Update *pCommand)
{
	TextureUpdate(pCommand->m_Slot, pCommand->m_X, pCommand->m_Y, (int)pCommand->m_Width, (int)pCommand->m_Height, GL_ALPHA, pCommand->m_pData, true);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Clear(const CCommandBuffer::SCommand_Clear *pCommand)
{
	const bool ClipWasEnabled = m_LastClipEnable;
	if(ClipWasEnabled)
		glDisable(GL_SCISSOR_TEST);
	glClearColor(pCommand->m_Color.r, pCommand->m_Color.g, pCommand->m_Color.b, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	if(ClipWasEnabled)
		glEnable(GL_SCISSOR_TEST);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Render(const CCommandBuffer::SCommand_Render *pCommand)
{
	if(pCommand->m_PrimCount == 0 || !pCommand->m_pVertices)
		return;

	const bool UseTexture = (pCommand->m_State.m_Texture >= 0 && pCommand->m_State.m_Texture < (int)m_vTextures.size());
	CGLSL_ESProgram *pProgram = UseTexture ? m_pPrimitiveProgramTextured : m_pPrimitiveProgram;
	pProgram->UseProgram();
	SetState(pCommand->m_State, pProgram, UseTexture ? m_LocPosTextured : m_LocPosUntextured, m_LocSamplerTextured, UseTexture);

	size_t VertexCount = 0;
	switch(pCommand->m_PrimType)
	{
	case EPrimitiveType::LINES: VertexCount = pCommand->m_PrimCount * 2; break;
	case EPrimitiveType::TRIANGLES: VertexCount = pCommand->m_PrimCount * 3; break;
	case EPrimitiveType::QUADS: VertexCount = pCommand->m_PrimCount * 4; break;
	default: return;
	}

	glBindBuffer(GL_ARRAY_BUFFER, m_aStreamVBOs[m_LastStreamBuffer]);
	glBufferData(GL_ARRAY_BUFFER, sizeof(CCommandBuffer::SVertex) * VertexCount, pCommand->m_pVertices, GL_STREAM_DRAW);

	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(CCommandBuffer::SVertex), 0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(CCommandBuffer::SVertex), (void *)(sizeof(float) * 2));
	glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(CCommandBuffer::SVertex), (void *)(sizeof(float) * 4));

	if(pCommand->m_PrimType == EPrimitiveType::LINES)
		glDrawArrays(GL_LINES, 0, (GLsizei)VertexCount);
	else if(pCommand->m_PrimType == EPrimitiveType::TRIANGLES)
		glDrawArrays(GL_TRIANGLES, 0, (GLsizei)VertexCount);
	else if(pCommand->m_PrimType == EPrimitiveType::QUADS)
	{
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_QuadIndexBuffer);
		glDrawElements(GL_TRIANGLES, (GLsizei)(pCommand->m_PrimCount * 6), GL_UNSIGNED_SHORT, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	}

	glDisableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glDisableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	m_LastStreamBuffer = (m_LastStreamBuffer + 1) % GLES2_MAX_STREAM_BUFFER_COUNT;
}

void CCommandProcessorFragment_OpenGLES2::Cmd_RenderTex3D(const CCommandBuffer::SCommand_RenderTex3D *pCommand)
{
	// No 3D/2DArray textures exist in pure GLES 2.0 fallback; nothing should invoke this when HasTextureArraysSupport() is false.
	(void)pCommand;
}

bool CCommandProcessorFragment_OpenGLES2::GetPresentedImageData(uint32_t &Width, uint32_t &Height, CImageInfo::EImageFormat &Format, std::vector<uint8_t> &vDstData)
{
	Width = m_CanvasWidth;
	Height = m_CanvasHeight;
	Format = CImageInfo::FORMAT_RGBA;
	if(Width == 0 || Height == 0)
		return false;
	vDstData.resize((size_t)Width * Height * 4);
	glReadPixels(0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, vDstData.data());
	return true;
}

void CCommandProcessorFragment_OpenGLES2::Cmd_ReadPixel(const CCommandBuffer::SCommand_TrySwapAndReadPixel *pCommand)
{
	GLint aViewport[4] = {0, 0, 0, 0};
	glGetIntegerv(GL_VIEWPORT, aViewport);
	uint8_t aPixel[4] = {0, 0, 0, 255};
	glReadPixels(pCommand->m_Position.x, aViewport[3] - 1 - pCommand->m_Position.y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, aPixel);
	*pCommand->m_pColor = ColorRGBA(aPixel[0] / 255.0f, aPixel[1] / 255.0f, aPixel[2] / 255.0f, 1.0f);
}

void CCommandProcessorFragment_OpenGLES2::Cmd_Screenshot(const CCommandBuffer::SCommand_TrySwapAndScreenshot *pCommand)
{
	GLint aViewport[4] = {0, 0, 0, 0};
	glGetIntegerv(GL_VIEWPORT, aViewport);
	const int w = aViewport[2];
	const int h = aViewport[3];
	unsigned char *pPixelData = (unsigned char *)malloc((size_t)w * (h + 1) * 4);
	if(!pPixelData)
		return;
	unsigned char *pTempRow = pPixelData + (size_t)w * h * 4;
	glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pPixelData);
	for(int y = 0; y < h / 2; y++)
	{
		mem_copy(pTempRow, pPixelData + (size_t)y * w * 4, (size_t)w * 4);
		mem_copy(pPixelData + (size_t)y * w * 4, pPixelData + (size_t)(h - y - 1) * w * 4, (size_t)w * 4);
		mem_copy(pPixelData + (size_t)(h - y - 1) * w * 4, pTempRow, (size_t)w * 4);
	}
	pCommand->m_pImage->m_Width = w;
	pCommand->m_pImage->m_Height = h;
	pCommand->m_pImage->m_Format = CImageInfo::FORMAT_RGBA;
	pCommand->m_pImage->m_pData = pPixelData;
}

ERunCommandReturnTypes CCommandProcessorFragment_OpenGLES2::RunCommand(const CCommandBuffer::SCommand *pBaseCommand)
{
	switch(pBaseCommand->m_Cmd)
	{
	case CCommandProcessorFragment_GLBase::CMD_INIT:
		return Cmd_Init(static_cast<const SCommand_Init *>(pBaseCommand)) ? RUN_COMMAND_COMMAND_HANDLED : RUN_COMMAND_COMMAND_ERROR;
	case CCommandProcessorFragment_GLBase::CMD_SHUTDOWN:
		Cmd_Shutdown(static_cast<const SCommand_Shutdown *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TEXTURE_CREATE:
		Cmd_Texture_Create(static_cast<const CCommandBuffer::SCommand_Texture_Create *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TEXTURE_DESTROY:
		Cmd_Texture_Destroy(static_cast<const CCommandBuffer::SCommand_Texture_Destroy *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TEXT_TEXTURES_CREATE:
		Cmd_TextTextures_Create(static_cast<const CCommandBuffer::SCommand_TextTextures_Create *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TEXT_TEXTURES_DESTROY:
		Cmd_TextTextures_Destroy(static_cast<const CCommandBuffer::SCommand_TextTextures_Destroy *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TEXT_TEXTURE_UPDATE:
		Cmd_TextTexture_Update(static_cast<const CCommandBuffer::SCommand_TextTexture_Update *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_CLEAR:
		Cmd_Clear(static_cast<const CCommandBuffer::SCommand_Clear *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_RENDER:
		Cmd_Render(static_cast<const CCommandBuffer::SCommand_Render *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_RENDER_TEX3D:
		Cmd_RenderTex3D(static_cast<const CCommandBuffer::SCommand_RenderTex3D *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TRY_SWAP_AND_READ_PIXEL:
		Cmd_ReadPixel(static_cast<const CCommandBuffer::SCommand_TrySwapAndReadPixel *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_TRY_SWAP_AND_SCREENSHOT:
		Cmd_Screenshot(static_cast<const CCommandBuffer::SCommand_TrySwapAndScreenshot *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	case CCommandBuffer::CMD_UPDATE_VIEWPORT:
		Cmd_Update_Viewport(static_cast<const CCommandBuffer::SCommand_Update_Viewport *>(pBaseCommand));
		return RUN_COMMAND_COMMAND_HANDLED;
	default:
		return RUN_COMMAND_COMMAND_UNHANDLED;
	}
}

#endif
