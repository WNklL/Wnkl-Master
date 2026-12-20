#include "wnkl_aura_vfx.h"

#include <base/math.h>
#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>

void CWnklModAuraVfx::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	Reset();
}

void CWnklModAuraVfx::Reset()
{
	for(auto &Ring : m_aRings)
		Ring.m_Age = 0.0f;
	m_vWeatherParticles.clear();
	m_LastWeatherType = -1;
}

void CWnklModAuraVfx::TriggerAirJump(vec2 Pos)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModAirJumpShockwave)
		return;

	for(auto &Ring : m_aRings)
	{
		if(Ring.m_Age <= 0.0f)
		{
			Ring.m_Pos = Pos;
			Ring.m_MaxAge = 0.35f;
			Ring.m_Age = 0.35f;
			Ring.m_MaxRadius = 42.0f;
			Ring.m_Color = ColorRGBA(0.40f, 0.85f, 1.0f, 0.75f);
			return;
		}
	}
}

void CWnklModAuraVfx::RenderTeeAura(vec2 Pos, ColorRGBA BodyColor, float Alpha)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModTeeAura || Alpha <= 0.01f)
		return;

	const float GlobalTime = m_pClient->Client()->GlobalTime();
	const float Pulse = 0.85f + 0.15f * std::sin(GlobalTime * 7.0f);

	ColorRGBA AuraColor = BodyColor;
	if(g_Config.m_WnklModTeeAuraColor != 0)
		AuraColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_WnklModTeeAuraColor, true));

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	// Draw multi-layer expanding radiant aura
	constexpr int Segments = 24;
	const float AngleStep = 2.0f * pi / (float)Segments;

	const float aLayers[3] = {32.0f * Pulse, 44.0f * Pulse, 56.0f * Pulse};
	const float aAlphas[3] = {0.35f, 0.20f, 0.08f};

	for(int L = 0; L < 3; ++L)
	{
		const float R = aLayers[L];
		const float LayAlpha = aAlphas[L] * Alpha * AuraColor.a;
		m_pClient->Graphics()->SetColor(AuraColor.WithAlpha(LayAlpha));

		for(int i = 0; i < Segments; ++i)
		{
			const float a0 = i * AngleStep;
			const float a1 = (i + 1) * AngleStep;
			const vec2 p0 = Pos + vec2(std::cos(a0), std::sin(a0)) * R;
			const vec2 p1 = Pos + vec2(std::cos(a1), std::sin(a1)) * R;
			IGraphics::CFreeformItem Tri(Pos, Pos, p0, p1);
			m_pClient->Graphics()->QuadsDrawFreeform(&Tri, 1);
		}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();
}

void CWnklModAuraVfx::RenderShockwaves()
{
	const float Delta = std::clamp(m_pClient->Client()->RenderFrameTime(), 0.0f, 0.1f);
	if(Delta <= 0.0f)
		return;

	bool HasActiveRings = false;
	for(const auto &Ring : m_aRings)
	{
		if(Ring.m_Age > 0.0f)
		{
			HasActiveRings = true;
			break;
		}
	}
	if(!HasActiveRings)
		return;

	float aScreenPrev[4];
	m_pClient->Graphics()->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const vec2 Center = m_pClient->m_Camera.m_Center;
	const float CamZoom = m_pClient->m_Camera.m_Zoom;
	float aWorld[4];
	m_pClient->Graphics()->MapScreenToWorld(Center.x, Center.y, 100.0f, 100.0f, 100.0f, 0, 0, m_pClient->Graphics()->ScreenAspect(), CamZoom, aWorld);
	m_pClient->Graphics()->MapScreen(aWorld[0], aWorld[1], aWorld[2], aWorld[3]);

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	constexpr int Segments = 24;
	const float Step = 2.0f * pi / (float)Segments;

	for(auto &Ring : m_aRings)
	{
		if(Ring.m_Age <= 0.0f)
			continue;

		Ring.m_Age -= Delta;
		const float Progress = 1.0f - std::clamp(Ring.m_Age / Ring.m_MaxAge, 0.0f, 1.0f);
		const float R = Ring.m_MaxRadius * Progress;
		const float Thickness = 3.5f * (1.0f - Progress * 0.5f);
		const float Alpha = Ring.m_Color.a * (1.0f - Progress);

		m_pClient->Graphics()->SetColor(Ring.m_Color.WithAlpha(Alpha));

		for(int i = 0; i < Segments; ++i)
		{
			const float a0 = i * Step;
			const float a1 = (i + 1) * Step;
			const vec2 dir0(std::cos(a0), std::sin(a0));
			const vec2 dir1(std::cos(a1), std::sin(a1));

			IGraphics::CFreeformItem Quad(
				Ring.m_Pos + dir0 * (R - Thickness * 0.5f),
				Ring.m_Pos + dir0 * (R + Thickness * 0.5f),
				Ring.m_Pos + dir1 * (R - Thickness * 0.5f),
				Ring.m_Pos + dir1 * (R + Thickness * 0.5f));
			m_pClient->Graphics()->QuadsDrawFreeform(&Quad, 1);
		}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();

	m_pClient->Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}

void CWnklModAuraVfx::InitWeather(int Type)
{
	m_vWeatherParticles.clear();
	if(Type == WEATHER_OFF)
		return;

	float aScreen[4];
	m_pClient->Graphics()->GetScreen(&aScreen[0], &aScreen[1], &aScreen[2], &aScreen[3]);
	const float W = std::abs(aScreen[1] - aScreen[0]);
	const float H = std::abs(aScreen[3] - aScreen[2]);
	const vec2 Cam = m_pClient->m_Camera.m_Center;

	m_vWeatherParticles.resize(MAX_WEATHER_PARTICLES);
	for(auto &P : m_vWeatherParticles)
	{
		P.m_Pos = vec2(Cam.x - W * 0.6f + random_float() * W * 1.2f, Cam.y - H * 0.6f + random_float() * H * 1.2f);
		P.m_Phase = random_float(0.0f, 2.0f * pi);

		if(Type == WEATHER_SNOW)
		{
			P.m_Vel = vec2(random_float(-15.0f, 15.0f), random_float(40.0f, 90.0f));
			P.m_Size = random_float(2.0f, 5.0f);
			P.m_Color = ColorRGBA(1.0f, 1.0f, 1.0f, random_float(0.5f, 0.85f));
		}
		else if(Type == WEATHER_RAIN)
		{
			P.m_Vel = vec2(random_float(-40.0f, -20.0f), random_float(450.0f, 750.0f));
			P.m_Size = random_float(2.0f, 3.0f);
			P.m_Color = ColorRGBA(0.65f, 0.85f, 1.0f, random_float(0.4f, 0.75f));
		}
		else if(Type == WEATHER_STARS)
		{
			P.m_Vel = vec2(random_float(-5.0f, 5.0f), random_float(-5.0f, 5.0f));
			P.m_Size = random_float(1.5f, 4.0f);
			P.m_Color = ColorRGBA(1.0f, 0.95f, 0.65f, random_float(0.5f, 0.9f));
		}
	}
}

void CWnklModAuraVfx::RenderWeather()
{
	const int Type = g_Config.m_WnklModWeatherEffect;
	if(Type <= WEATHER_OFF || Type >= NUM_WEATHERS)
	{
		m_vWeatherParticles.clear();
		m_LastWeatherType = -1;
		return;
	}

	if(Type != m_LastWeatherType || m_vWeatherParticles.empty())
	{
		InitWeather(Type);
		m_LastWeatherType = Type;
	}

	const float Delta = std::clamp(m_pClient->Client()->RenderFrameTime(), 0.0f, 0.1f);
	if(Delta <= 0.0f)
		return;

	float aScreenPrev[4];
	m_pClient->Graphics()->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const vec2 Cam = m_pClient->m_Camera.m_Center;
	const float CamZoom = m_pClient->m_Camera.m_Zoom;
	float aWorld[4];
	m_pClient->Graphics()->MapScreenToWorld(Cam.x, Cam.y, 100.0f, 100.0f, 100.0f, 0, 0, m_pClient->Graphics()->ScreenAspect(), CamZoom, aWorld);
	m_pClient->Graphics()->MapScreen(aWorld[0], aWorld[1], aWorld[2], aWorld[3]);

	const float ScreenMinX = std::min(aWorld[0], aWorld[2]);
	const float ScreenMaxX = std::max(aWorld[0], aWorld[2]);
	const float ScreenMinY = std::min(aWorld[1], aWorld[3]);
	const float ScreenMaxY = std::max(aWorld[1], aWorld[3]);
	const float W = ScreenMaxX - ScreenMinX;

	const float GlobalTime = m_pClient->Client()->GlobalTime();

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	for(auto &P : m_vWeatherParticles)
	{
		if(Type == WEATHER_SNOW)
		{
			P.m_Pos += P.m_Vel * Delta;
			P.m_Pos.x += std::sin(GlobalTime * 2.5f + P.m_Phase) * 20.0f * Delta;
		}
		else if(Type == WEATHER_RAIN)
		{
			P.m_Pos += P.m_Vel * Delta;
		}
		else if(Type == WEATHER_STARS)
		{
			P.m_Pos += P.m_Vel * Delta;
		}

		// Screen wrapping
		if(P.m_Pos.y > ScreenMaxY + 20.0f)
		{
			P.m_Pos.y = ScreenMinY - 20.0f;
			P.m_Pos.x = ScreenMinX + random_float() * W;
		}
		else if(P.m_Pos.y < ScreenMinY - 20.0f)
		{
			P.m_Pos.y = ScreenMaxY + 20.0f;
			P.m_Pos.x = ScreenMinX + random_float() * W;
		}

		if(P.m_Pos.x > ScreenMaxX + 20.0f)
			P.m_Pos.x = ScreenMinX - 20.0f;
		else if(P.m_Pos.x < ScreenMinX - 20.0f)
			P.m_Pos.x = ScreenMaxX + 20.0f;

		float Alpha = P.m_Color.a;
		if(Type == WEATHER_STARS)
			Alpha *= 0.5f + 0.5f * std::sin(GlobalTime * 6.0f + P.m_Phase);

		m_pClient->Graphics()->SetColor(P.m_Color.WithAlpha(Alpha));

		if(Type == WEATHER_RAIN)
		{
			// Rain streaks
			const vec2 Normal = normalize(vec2(-P.m_Vel.y, P.m_Vel.x)) * 0.8f;
			const vec2 Dir = normalize(P.m_Vel) * 14.0f;
			IGraphics::CFreeformItem Streak(
				P.m_Pos - Normal, P.m_Pos + Normal,
				P.m_Pos - Dir - Normal, P.m_Pos - Dir + Normal);
			m_pClient->Graphics()->QuadsDrawFreeform(&Streak, 1);
		}
		else
		{
			IGraphics::CQuadItem Quad(P.m_Pos.x, P.m_Pos.y, P.m_Size, P.m_Size);
			m_pClient->Graphics()->QuadsDraw(&Quad, 1);
		}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();

	m_pClient->Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}

void CWnklModAuraVfx::OnRender()
{
	if(!g_Config.m_WnklExtEnable)
		return;

	if(m_pClient->Graphics()->ScreenWidth() <= 0 || m_pClient->Graphics()->ScreenHeight() <= 0 || m_pClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	RenderShockwaves();
	RenderWeather();
}
