#include "test.h"

#include <engine/client/backend/glsl_shader_compiler.h>
#include <engine/client/backend/opengl/gles_utils.h>
#include <engine/client/graphics_threaded.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/components/android_presets.h>

#include <gtest/gtest.h>

TEST(GlesFallback, ParseVersionStrings)
{
	int Major = 0, Minor = 0, Patch = 0;
	ASSERT_TRUE(ParseGlesVersionString("OpenGL ES 3.2 v1.r32p1-01eac0", Major, Minor, Patch));
	EXPECT_EQ(Major, 3);
	EXPECT_EQ(Minor, 2);

	ASSERT_TRUE(ParseGlesVersionString("OpenGL ES 2.0 build 1.18", Major, Minor, Patch));
	EXPECT_EQ(Major, 2);
	EXPECT_EQ(Minor, 0);

	ASSERT_TRUE(ParseGlesVersionString("OpenGL ES-CM 1.1", Major, Minor, Patch));
	EXPECT_EQ(Major, 1);
	EXPECT_EQ(Minor, 1);

	EXPECT_FALSE(ParseGlesVersionString(nullptr, Major, Minor, Patch));
	EXPECT_FALSE(ParseGlesVersionString("Mali-G76", Major, Minor, Patch));
}

TEST(GlesFallback, VersionSupportAndFallbackChain)
{
	EXPECT_TRUE(IsGlesVersionSupported(3, 0, 3, 2));
	EXPECT_TRUE(IsGlesVersionSupported(3, 0, 3, 0));
	EXPECT_FALSE(IsGlesVersionSupported(3, 0, 2, 0));
	EXPECT_TRUE(IsGlesVersionSupported(2, 0, 2, 0));
	EXPECT_TRUE(IsGlesVersionSupported(2, 0, 3, 1));

	int Major = 3, Minor = 0, Patch = 0, QuadAsTri = 1;
	ClampGlesDriverVersion(true, Major, Minor, Patch, QuadAsTri);
	EXPECT_EQ(Major, 3);
	EXPECT_EQ(Minor, 0);

	ASSERT_TRUE(NextFallbackGlesVersion(true, Major, Minor, Patch));
	EXPECT_EQ(Major, 2);
	EXPECT_EQ(Minor, 0);
	EXPECT_FALSE(NextFallbackGlesVersion(true, Major, Minor, Patch));

	Major = 1;
	Minor = 1;
	QuadAsTri = 1;
	ClampGlesDriverVersion(true, Major, Minor, Patch, QuadAsTri);
	EXPECT_EQ(Major, 3);
	EXPECT_EQ(Minor, 0);

	Major = 2;
	Minor = 0;
	QuadAsTri = 0;
	ClampGlesDriverVersion(true, Major, Minor, Patch, QuadAsTri);
	EXPECT_EQ(Major, 2);
	EXPECT_EQ(Minor, 0);
	EXPECT_EQ(QuadAsTri, 1);

	Major = 3;
	Minor = 0;
	ClampGlesDriverVersion(false, Major, Minor, Patch, QuadAsTri);
	EXPECT_EQ(Major, 2);
	EXPECT_EQ(Minor, 0);
	EXPECT_EQ(QuadAsTri, 1);
	EXPECT_FALSE(NextFallbackGlesVersion(false, Major, Minor, Patch));
}

TEST(GlesFallback, TextureQualityDownscaling)
{
	EXPECT_FALSE(ShouldDownscaleTextureForQuality(64, 64, 0, 0, false));
	EXPECT_FALSE(ShouldDownscaleTextureForQuality(512, 512, 0, TextureFlag::NO_MIPMAPS, true));
	EXPECT_TRUE(ShouldDownscaleTextureForQuality(1024, 1024, 0, 0, false));
	EXPECT_FALSE(ShouldDownscaleTextureForQuality(1024, 1024, 2, 0, false));

	int OutW = 0, OutH = 0, RescaleCount = 0;
	EXPECT_TRUE(ComputeDownsampledTextureSize(2048, 2048, 0, 4096, OutW, OutH, RescaleCount));
	EXPECT_EQ(OutW, 512);
	EXPECT_EQ(OutH, 512);
	EXPECT_EQ(RescaleCount, 2);

	EXPECT_TRUE(ComputeDownsampledTextureSize(2048, 1024, 1, 4096, OutW, OutH, RescaleCount));
	EXPECT_EQ(OutW, 1024);
	EXPECT_EQ(OutH, 512);
	EXPECT_EQ(RescaleCount, 1);

	EXPECT_FALSE(ComputeDownsampledTextureSize(2048, 2048, 2, 4096, OutW, OutH, RescaleCount));
	EXPECT_EQ(OutW, 2048);
	EXPECT_EQ(OutH, 2048);
	EXPECT_EQ(RescaleCount, 0);

	EXPECT_TRUE(ComputeDownsampledTextureSize(2048, 2048, 2, 1024, OutW, OutH, RescaleCount));
	EXPECT_EQ(OutW, 1024);
	EXPECT_EQ(OutH, 1024);
}

TEST(GlesFallback, GlslCompilerRewritesEs2Shaders)
{
	CGLSLCompiler Compiler(2, 0, 0, true, 0.0f);
	Compiler.SetHasTextureArray(false);
	Compiler.SetTextureReplaceType(CGLSLCompiler::GLSL_COMPILER_TEXTURE_REPLACE_TYPE_2D);

	std::string Out;
	Compiler.ParseLine(Out, "uniform mat4x2 gPos;", GLSL_SHADER_COMPILER_TYPE_VERTEX);
	EXPECT_NE(Out.find("uniform mat4 gPos;"), std::string::npos);

	Out.clear();
	Compiler.ParseLine(Out, "\tgl_Position = vec4(gPos * vec4(inVertexPos, 0.0, 1.0), 0.0, 1.0);", GLSL_SHADER_COMPILER_TYPE_VERTEX);
	EXPECT_NE(Out.find("(gPos * vec4(inVertexPos, 0.0, 1.0)).xy"), std::string::npos);

	Out.clear();
	Compiler.ParseLine(Out, "noperspective in vec4 inColor;", GLSL_SHADER_COMPILER_TYPE_FRAGMENT);
	EXPECT_EQ(Out.find("noperspective"), std::string::npos);
	EXPECT_NE(Out.find("varying vec4 inColor;"), std::string::npos);

	Out.clear();
	Compiler.ParseLine(Out, "out vec4 FragClr;", GLSL_SHADER_COMPILER_TYPE_FRAGMENT);
	EXPECT_EQ(Out.find("out vec4"), std::string::npos);

	Out.clear();
	Compiler.ParseLine(Out, "\tFragClr = texture(gTextureSampler, TexCoord) * vertColor;", GLSL_SHADER_COMPILER_TYPE_FRAGMENT);
	EXPECT_NE(Out.find("gl_FragColor = texture2D(gTextureSampler, TexCoord)"), std::string::npos);
}

TEST(AndroidPresets, PresetsAndFpsLimits)
{
	CConfig ConfigCopy = g_Config;

	ApplyAndroidPerfPreset(EAndroidPerfPreset::POTATO);
	EXPECT_EQ(g_Config.m_ClAndroidPerfPreset, (int)EAndroidPerfPreset::POTATO);
	EXPECT_EQ(g_Config.m_GfxHighDetail, 0);
	EXPECT_EQ(g_Config.m_ClShowQuads, 0);
	EXPECT_EQ(g_Config.m_GfxTextureQuality, 0);
	EXPECT_EQ(g_Config.m_GfxRefreshRate, 30);
	EXPECT_FLOAT_EQ(GetAndroidParticleScale(g_Config.m_ClAndroidPerfPreset), 0.25f);

	ApplyAndroidPerfPreset(EAndroidPerfPreset::HIGH);
	EXPECT_EQ(g_Config.m_GfxHighDetail, 1);
	EXPECT_EQ(g_Config.m_ClShowQuads, 1);
	EXPECT_EQ(g_Config.m_GfxTextureQuality, 2);
	EXPECT_EQ(g_Config.m_GfxRefreshRate, 120);
	EXPECT_FLOAT_EQ(GetAndroidParticleScale(g_Config.m_ClAndroidPerfPreset), 1.0f);

	ApplyAndroidFpsLimit(0);
	EXPECT_EQ(g_Config.m_GfxRefreshRate, 0);
	EXPECT_EQ(g_Config.m_ClRefreshRate, 0);

	ApplyAndroidFpsLimit(5);
	EXPECT_EQ(g_Config.m_GfxRefreshRate, 15);
	EXPECT_EQ(g_Config.m_ClRefreshRate, 60);

	g_Config = ConfigCopy;
}
