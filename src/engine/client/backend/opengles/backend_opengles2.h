#ifndef ENGINE_CLIENT_BACKEND_OPENGLES_BACKEND_OPENGLES2_H
#define ENGINE_CLIENT_BACKEND_OPENGLES_BACKEND_OPENGLES2_H

#include <base/detect.h>

#if defined(CONF_BACKEND_OPENGL_ES) || defined(CONF_BACKEND_OPENGL_ES3)

#include <engine/client/backend/backend_base.h>
#include <engine/client/graphics_defines.h>

#include <atomic>
#include <cstdint>
#include <vector>

class CGLSL_ESProgram;

class CCommandProcessorFragment_OpenGLES2 : public CCommandProcessorFragment_GLBase
{
	struct CTexture
	{
		TWGLuint m_Tex = 0;
		EWrapMode m_LastWrapMode = EWrapMode::REPEAT;
		int m_MemSize = 0;
		int m_Width = 0;
		int m_Height = 0;
		int m_RescaleCount = 0;
		float m_ResizeWidth = -1.f;
		float m_ResizeHeight = -1.f;
		bool m_IsAlphaOnly = false;
	};

	static constexpr int GLES2_MAX_STREAM_BUFFER_COUNT = 4;

	std::vector<CTexture> m_vTextures;
	std::atomic<uint64_t> *m_pTextureMemoryUsage = nullptr;

	int m_MaxTexSize = -1;
	bool m_HasNPOTTextures = false;
	EBlendMode m_LastBlendMode = EBlendMode::ALPHA;
	bool m_LastClipEnable = false;

	uint32_t m_CanvasWidth = 0;
	uint32_t m_CanvasHeight = 0;

	CGLSL_ESProgram *m_pPrimitiveProgram = nullptr;
	CGLSL_ESProgram *m_pPrimitiveProgramTextured = nullptr;
	int m_LocPosUntextured = -1;
	int m_LocPosTextured = -1;
	int m_LocSamplerTextured = -1;

	TWGLuint m_aStreamVBOs[GLES2_MAX_STREAM_BUFFER_COUNT] = {};
	int m_LastStreamBuffer = 0;
	TWGLuint m_QuadIndexBuffer = 0;

	vec2 m_LastScreenTL = vec2(-1.f, -1.f);
	vec2 m_LastScreenBR = vec2(-1.f, -1.f);
	unsigned int m_LastProgramId = 0;
	int m_LastBoundTexture = -1;
	int m_LastTextureSampler = -1;

	static size_t GLFormatToPixelSize(int GLFormat);
	void DestroyTexture(int Slot);
	void TextureCreate(int Slot, int Width, int Height, int GLFormat, int Flags, uint8_t *pTexData, bool IsAlphaOnly);
	void TextureUpdate(int Slot, int X, int Y, int Width, int Height, int GLFormat, uint8_t *pTexData, bool IsAlphaOnly);
	void SetState(const CCommandBuffer::SState &State, CGLSL_ESProgram *pProgram, int LocPos, int LocSampler, bool UseTexture);

	bool GetPresentedImageData(uint32_t &Width, uint32_t &Height, CImageInfo::EImageFormat &Format, std::vector<uint8_t> &vDstData) override;

	bool Cmd_Init(const SCommand_Init *pCommand);
	void Cmd_Shutdown(const SCommand_Shutdown *pCommand);
	void Cmd_Texture_Destroy(const CCommandBuffer::SCommand_Texture_Destroy *pCommand);
	void Cmd_Texture_Create(const CCommandBuffer::SCommand_Texture_Create *pCommand);
	void Cmd_TextTextures_Create(const CCommandBuffer::SCommand_TextTextures_Create *pCommand);
	void Cmd_TextTextures_Destroy(const CCommandBuffer::SCommand_TextTextures_Destroy *pCommand);
	void Cmd_TextTexture_Update(const CCommandBuffer::SCommand_TextTexture_Update *pCommand);
	void Cmd_Clear(const CCommandBuffer::SCommand_Clear *pCommand);
	void Cmd_Render(const CCommandBuffer::SCommand_Render *pCommand);
	void Cmd_RenderTex3D(const CCommandBuffer::SCommand_RenderTex3D *pCommand);
	void Cmd_ReadPixel(const CCommandBuffer::SCommand_TrySwapAndReadPixel *pCommand);
	void Cmd_Screenshot(const CCommandBuffer::SCommand_TrySwapAndScreenshot *pCommand);
	void Cmd_Update_Viewport(const CCommandBuffer::SCommand_Update_Viewport *pCommand);

public:
	CCommandProcessorFragment_OpenGLES2();
	ERunCommandReturnTypes RunCommand(const CCommandBuffer::SCommand *pBaseCommand) override;
};

#endif

#endif // ENGINE_CLIENT_BACKEND_OPENGLES_BACKEND_OPENGLES2_H
