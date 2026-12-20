#ifndef GAME_CLIENT_COMPONENTS_ANDROID_PRESETS_H
#define GAME_CLIENT_COMPONENTS_ANDROID_PRESETS_H

enum class EAndroidPerfPreset
{
	CUSTOM = 0,
	POTATO = 1,
	LOW = 2,
	MEDIUM = 3,
	HIGH = 4,
};

struct SAndroidPresetMeta
{
	EAndroidPerfPreset m_Preset;
	const char *m_pLabel;
	const char *m_pDescription;
	float m_ParticleScale;
};

const SAndroidPresetMeta &GetAndroidPresetMeta(EAndroidPerfPreset Preset);
void ApplyAndroidPerfPreset(EAndroidPerfPreset Preset);
float GetAndroidParticleScale(int PresetValue);

// Clamps and updates frame rate limits for both render (gfx_refresh_rate) and client loop (cl_refresh_rate).
// Passing 0 sets unlimited rendering FPS while keeping network loop fast.
void ApplyAndroidFpsLimit(int TargetFps);

#endif // GAME_CLIENT_COMPONENTS_ANDROID_PRESETS_H
