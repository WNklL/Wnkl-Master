#include "android_presets.h"

#include <engine/shared/config.h>

#include <algorithm>

static constexpr SAndroidPresetMeta gs_aPresetMetas[] = {
	{EAndroidPerfPreset::CUSTOM, "Özel", "Kullanıcı tarafından özelleştirilmiş grafik ayarları", 1.0f},
	{EAndroidPerfPreset::POTATO, "Patates", "Eski ve ısınan cihazlar için maksimum FPS: detay/quad/glow kapalı, düşük doku & %25 partikül", 0.25f},
	{EAndroidPerfPreset::LOW, "Düşük", "Giriş segment cihazlarda akıcı 60 FPS: ağır efektler kapalı, orta doku & %50 partikül", 0.50f},
	{EAndroidPerfPreset::MEDIUM, "Orta", "Dengeli DDNet kalitesi: yüksek detay açık, tam doku & 60 FPS", 1.0f},
	{EAndroidPerfPreset::HIGH, "Yüksek", "Amiral gemisi cihazlar için tam detay ve 120 FPS akıcılık", 1.0f},
};

const SAndroidPresetMeta &GetAndroidPresetMeta(EAndroidPerfPreset Preset)
{
	const int Idx = std::clamp(static_cast<int>(Preset), 0, 4);
	return gs_aPresetMetas[Idx];
}

float GetAndroidParticleScale(int PresetValue)
{
	if(PresetValue == static_cast<int>(EAndroidPerfPreset::POTATO))
		return 0.25f;
	if(PresetValue == static_cast<int>(EAndroidPerfPreset::LOW))
		return 0.50f;
	return 1.0f;
}

void ApplyAndroidFpsLimit(int TargetFps)
{
	if(TargetFps <= 0)
	{
		g_Config.m_GfxRefreshRate = 0;
		g_Config.m_ClRefreshRate = 0;
	}
	else
	{
		const int Clamped = std::clamp(TargetFps, 15, 240);
		g_Config.m_GfxRefreshRate = Clamped;
		g_Config.m_ClRefreshRate = std::max(Clamped, 60);
	}
}

void ApplyAndroidPerfPreset(EAndroidPerfPreset Preset)
{
	g_Config.m_ClAndroidPerfPreset = static_cast<int>(Preset);
	if(Preset == EAndroidPerfPreset::CUSTOM)
		return;

	// Always protect network/input stability in background pause
	g_Config.m_SndNonactiveMute = 1;

	switch(Preset)
	{
	case EAndroidPerfPreset::POTATO:
		g_Config.m_GfxHighDetail = 0;
		g_Config.m_ClShowQuads = 0;
		g_Config.m_GfxTextureQuality = 0;
		g_Config.m_GfxFsaaSamples = 0;
		g_Config.m_GfxVsync = 0;
		g_Config.m_ClSkinsLoadedMax = 128;
		g_Config.m_WnklHideEffects = 7; // freeze flakes + hammer hits + air jumps
		g_Config.m_ClFreezeStars = 0;
		g_Config.m_TcTeeTrail = 0;
		g_Config.m_WnklEnhancedLaser = 0;
		g_Config.m_WnklCustomBackgroundGame = 0;
		g_Config.m_WnklModLaserGlow = 0;
		g_Config.m_WnklModShotgunGlow = 0;
		g_Config.m_WnklModRocketGlow = 0;
		g_Config.m_WnklModHookVfx = 0;
		g_Config.m_WnklModTeeAura = 0;
		g_Config.m_WnklModAirJumpShockwave = 0;
		g_Config.m_WnklModWeatherEffect = 0;
		g_Config.m_WnklModCursorTrail = 0;
		g_Config.m_WnklMod3DParticles = 0;
		ApplyAndroidFpsLimit(30);
		break;

	case EAndroidPerfPreset::LOW:
		g_Config.m_GfxHighDetail = 0;
		g_Config.m_ClShowQuads = 0;
		g_Config.m_GfxTextureQuality = 1;
		g_Config.m_GfxFsaaSamples = 0;
		g_Config.m_GfxVsync = 0;
		g_Config.m_ClSkinsLoadedMax = 256;
		g_Config.m_WnklHideEffects = 7;
		g_Config.m_ClFreezeStars = 0;
		g_Config.m_TcTeeTrail = 0;
		g_Config.m_WnklEnhancedLaser = 0;
		g_Config.m_WnklModLaserGlow = 0;
		g_Config.m_WnklModShotgunGlow = 0;
		g_Config.m_WnklModRocketGlow = 0;
		g_Config.m_WnklModHookVfx = 0;
		g_Config.m_WnklModTeeAura = 0;
		g_Config.m_WnklModAirJumpShockwave = 0;
		g_Config.m_WnklModWeatherEffect = 0;
		g_Config.m_WnklModCursorTrail = 0;
		g_Config.m_WnklMod3DParticles = 0;
		ApplyAndroidFpsLimit(60);
		break;

	case EAndroidPerfPreset::MEDIUM:
		g_Config.m_GfxHighDetail = 1;
		g_Config.m_ClShowQuads = 1;
		g_Config.m_GfxTextureQuality = 2;
		g_Config.m_GfxFsaaSamples = 0;
		g_Config.m_GfxVsync = 0;
		g_Config.m_ClSkinsLoadedMax = 512;
		g_Config.m_WnklHideEffects = 0;
		g_Config.m_ClFreezeStars = 1;
		g_Config.m_WnklMod3DParticles = 0;
		ApplyAndroidFpsLimit(60);
		break;

	case EAndroidPerfPreset::HIGH:
		g_Config.m_GfxHighDetail = 1;
		g_Config.m_ClShowQuads = 1;
		g_Config.m_GfxTextureQuality = 2;
		g_Config.m_GfxVsync = 0;
		g_Config.m_ClSkinsLoadedMax = 512;
		g_Config.m_WnklHideEffects = 0;
		g_Config.m_ClFreezeStars = 1;
		ApplyAndroidFpsLimit(120);
		break;

	case EAndroidPerfPreset::CUSTOM:
		break;
	}
}
