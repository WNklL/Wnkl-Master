#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_AURA_VFX_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_AURA_VFX_H

#include <base/color.h>
#include <base/vmath.h>

#include <vector>

class CGameClient;

class CWnklModAuraVfx
{
public:
	enum EWeather
	{
		WEATHER_OFF = 0,
		WEATHER_SNOW = 1,
		WEATHER_RAIN = 2,
		WEATHER_STARS = 3,
		NUM_WEATHERS
	};

	void Init(CGameClient *pClient);
	void Reset();
	void OnRender();

	void RenderTeeAura(vec2 Pos, ColorRGBA BodyColor, float Alpha);
	void TriggerAirJump(vec2 Pos);

private:
	struct CJumpRing
	{
		vec2 m_Pos;
		float m_Age;
		float m_MaxAge;
		float m_MaxRadius;
		ColorRGBA m_Color;
	};

	struct CWeatherParticle
	{
		vec2 m_Pos;
		vec2 m_Vel;
		float m_Size;
		float m_Phase;
		ColorRGBA m_Color;
	};

	static constexpr int MAX_RINGS = 16;
	static constexpr int MAX_WEATHER_PARTICLES = 160;

	CJumpRing m_aRings[MAX_RINGS]{};
	std::vector<CWeatherParticle> m_vWeatherParticles;

	CGameClient *m_pClient = nullptr;
	int m_LastWeatherType = -1;

	void RenderShockwaves();
	void RenderWeather();
	void InitWeather(int Type);
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_AURA_VFX_H
