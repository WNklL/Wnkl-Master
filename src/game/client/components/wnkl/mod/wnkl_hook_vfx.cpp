#include "wnkl_hook_vfx.h"

#include <base/math.h>
#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>

namespace
{
float Noise(float Seed)
{
	const float x = std::sin(Seed * 12.9898f + 78.233f) * 43758.5453f;
	return x - std::floor(x);
}
} // namespace

void CWnklModHookVfx::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	Reset();
}

void CWnklModHookVfx::Reset()
{
	for(auto &Spark : m_aSparks)
		Spark.m_Life = 0.0f;
}

void CWnklModHookVfx::AddSpark(vec2 Pos, vec2 Vel, float Size, float Life, ColorRGBA Color)
{
	for(auto &Spark : m_aSparks)
	{
		if(Spark.m_Life <= 0.0f)
		{
			Spark.m_Pos = Pos;
			Spark.m_Vel = Vel;
			Spark.m_Size = Size;
			Spark.m_MaxLife = Life;
			Spark.m_Life = Life;
			Spark.m_Color = Color;
			return;
		}
	}
}

void CWnklModHookVfx::OnRender()
{
	if(!g_Config.m_WnklExtEnable)
		return;

	if(m_pClient->Graphics()->ScreenWidth() <= 0 || m_pClient->Graphics()->ScreenHeight() <= 0 || m_pClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	RenderSparks();
}

void CWnklModHookVfx::RenderSparks()
{
	const float Delta = std::clamp(m_pClient->Client()->RenderFrameTime(), 0.0f, 0.1f);
	if(Delta <= 0.0f)
		return;

	bool HasActiveSparks = false;
	for(const auto &Spark : m_aSparks)
	{
		if(Spark.m_Life > 0.0f)
		{
			HasActiveSparks = true;
			break;
		}
	}
	if(!HasActiveSparks)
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

	for(auto &Spark : m_aSparks)
	{
		if(Spark.m_Life <= 0.0f)
			continue;

		Spark.m_Pos += Spark.m_Vel * Delta;
		Spark.m_Life -= Delta;

		const float Progress = std::clamp(Spark.m_Life / Spark.m_MaxLife, 0.0f, 1.0f);
		const float Size = Spark.m_Size * (0.3f + 0.7f * Progress);
		const float Alpha = Spark.m_Color.a * Progress;

		m_pClient->Graphics()->SetColor(Spark.m_Color.WithAlpha(Alpha));
		IGraphics::CQuadItem Quad(Spark.m_Pos.x, Spark.m_Pos.y, Size, Size);
		m_pClient->Graphics()->QuadsDraw(&Quad, 1);
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();

	m_pClient->Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}

bool CWnklModHookVfx::RenderCustomHook(vec2 Pos, vec2 HookPos, vec2 Dir, float Distance, int ClientId, float Alpha)
{
	if(!g_Config.m_WnklExtEnable)
		return false;

	int Mode = g_Config.m_WnklModHookVfx ? g_Config.m_WnklModHookVfxMode : MODE_STANDARD;
	if(Mode == MODE_STANDARD)
		return false;

	const bool IsLocal = ClientId == m_pClient->m_Snap.m_LocalClientId;
	if(g_Config.m_WnklModHookVfxOwnOnly && !IsLocal)
		return false;

	if(Distance <= 4.0f)
		return false;

	const float GlobalTime = m_pClient->Client()->GlobalTime();
	const vec2 Normal = vec2(-Dir.y, Dir.x);

	switch(Mode)
	{
	case MODE_RAINBOW:
	{
		// Render glowing rainbow beam with moving hue
		const int Segments = std::clamp((int)(Distance / 16.0f), 4, 64);
		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->BlendAdditive();
		m_pClient->Graphics()->QuadsBegin();

		for(int i = 0; i < Segments; ++i)
		{
			const float t0 = (float)i / (float)Segments;
			const float t1 = (float)(i + 1) / (float)Segments;
			const vec2 p0 = mix(HookPos, Pos, t0);
			const vec2 p1 = mix(HookPos, Pos, t1);

			const float Hue0 = fmod(GlobalTime * 0.8f + t0 * 1.5f, 1.0f);
			const ColorRGBA Col0 = color_cast<ColorRGBA>(ColorHSLA(Hue0, 1.0f, 0.60f)).WithAlpha(0.65f * Alpha);

			const float Thick = 3.5f;
			m_pClient->Graphics()->SetColor(Col0);
			IGraphics::CFreeformItem OuterQuad(
				p0 - Normal * Thick, p0 + Normal * Thick,
				p1 - Normal * Thick, p1 + Normal * Thick);
			m_pClient->Graphics()->QuadsDrawFreeform(&OuterQuad, 1);

			// Bright core
			const float CoreThick = 1.2f;
			m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f * Alpha));
			IGraphics::CFreeformItem CoreQuad(
				p0 - Normal * CoreThick, p0 + Normal * CoreThick,
				p1 - Normal * CoreThick, p1 + Normal * CoreThick);
			m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);
		}

		m_pClient->Graphics()->QuadsEnd();
		m_pClient->Graphics()->BlendNormal();

		if(g_Config.m_WnklModHookVfxSparks && random_float() < 0.25f)
		{
			const float RandT = random_float(0.1f, 0.9f);
			const vec2 SparkPos = mix(HookPos, Pos, RandT) + Normal * random_float(-4.0f, 4.0f);
			const vec2 SparkVel = Normal * random_float(-15.0f, 15.0f) + vec2(random_float(-10.0f, 10.0f), random_float(-10.0f, 10.0f));
			const float Hue = fmod(GlobalTime + RandT, 1.0f);
			AddSpark(SparkPos, SparkVel, random_float(2.0f, 5.0f), 0.35f, color_cast<ColorRGBA>(ColorHSLA(Hue, 1.0f, 0.7f)));
		}
		return true;
	}

	case MODE_FIRE:
	{
		// Render fiery orange/red flame beam with burning embers
		const int Segments = std::clamp((int)(Distance / 14.0f), 4, 64);
		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->BlendAdditive();
		m_pClient->Graphics()->QuadsBegin();

		for(int i = 0; i < Segments; ++i)
		{
			const float t0 = (float)i / (float)Segments;
			const float t1 = (float)(i + 1) / (float)Segments;
			const vec2 p0 = mix(HookPos, Pos, t0);
			const vec2 p1 = mix(HookPos, Pos, t1);

			const float Flick0 = 0.85f + 0.15f * std::sin(GlobalTime * 25.0f + i * 3.1f);
			const float Flick1 = 0.85f + 0.15f * std::sin(GlobalTime * 25.0f + (i + 1) * 3.1f);

			const ColorRGBA FireOuter(1.0f, 0.40f * Flick0, 0.05f, 0.70f * Alpha);
			const ColorRGBA FireCore(1.0f, 0.92f * Flick1, 0.45f, 0.90f * Alpha);

			const float Thick = (4.0f + 1.5f * std::sin(GlobalTime * 18.0f + t0 * 10.0f));
			m_pClient->Graphics()->SetColor(FireOuter);
			IGraphics::CFreeformItem FlameQuad(
				p0 - Normal * Thick, p0 + Normal * Thick,
				p1 - Normal * Thick, p1 + Normal * Thick);
			m_pClient->Graphics()->QuadsDrawFreeform(&FlameQuad, 1);

			const float CoreThick = 1.5f;
			m_pClient->Graphics()->SetColor(FireCore);
			IGraphics::CFreeformItem CoreQuad(
				p0 - Normal * CoreThick, p0 + Normal * CoreThick,
				p1 - Normal * CoreThick, p1 + Normal * CoreThick);
			m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);
		}

		m_pClient->Graphics()->QuadsEnd();
		m_pClient->Graphics()->BlendNormal();

		if(g_Config.m_WnklModHookVfxSparks && random_float() < 0.35f)
		{
			const float RandT = random_float(0.05f, 0.95f);
			const vec2 SparkPos = mix(HookPos, Pos, RandT);
			const vec2 SparkVel = vec2(random_float(-12.0f, 12.0f), random_float(-35.0f, -10.0f));
			AddSpark(SparkPos, SparkVel, random_float(2.5f, 5.0f), 0.4f, ColorRGBA(1.0f, 0.65f, 0.15f, 0.95f));
		}
		return true;
	}

	case MODE_LIGHTNING:
	{
		// Render electric crackling lightning arcs
		const int Segments = std::clamp((int)(Distance / 18.0f), 6, 48);
		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->BlendAdditive();
		m_pClient->Graphics()->LinesBegin();

		vec2 PrevPoint = HookPos;
		for(int i = 1; i <= Segments; ++i)
		{
			const float t = (float)i / (float)Segments;
			const vec2 BasePoint = mix(HookPos, Pos, t);

			float Offset = 0.0f;
			if(i < Segments)
			{
				const float Jitter = (Noise(GlobalTime * 35.0f + i * 7.19f) - 0.5f) * 16.0f;
				Offset = Jitter * std::sin(t * pi);
			}

			const vec2 CurPoint = BasePoint + Normal * Offset;

			// Cyan outer arc
			m_pClient->Graphics()->SetColor(ColorRGBA(0.20f, 0.85f, 1.0f, 0.75f * Alpha));
			const IGraphics::CLineItem LineOuter(PrevPoint, CurPoint);
			m_pClient->Graphics()->LinesDraw(&LineOuter, 1);

			// Bright white-blue inner arc
			m_pClient->Graphics()->SetColor(ColorRGBA(0.90f, 0.98f, 1.0f, 0.95f * Alpha));
			const IGraphics::CLineItem LineCore(PrevPoint + Normal * 0.5f, CurPoint + Normal * 0.5f);
			m_pClient->Graphics()->LinesDraw(&LineCore, 1);

			PrevPoint = CurPoint;
		}

		m_pClient->Graphics()->LinesEnd();
		m_pClient->Graphics()->BlendNormal();

		if(g_Config.m_WnklModHookVfxSparks && random_float() < 0.30f)
		{
			const float RandT = random_float(0.1f, 0.9f);
			const vec2 SparkPos = mix(HookPos, Pos, RandT);
			const vec2 SparkVel = Normal * random_float(-30.0f, 30.0f) + vec2(random_float(-15.0f, 15.0f), random_float(-15.0f, 15.0f));
			AddSpark(SparkPos, SparkVel, random_float(2.0f, 4.5f), 0.25f, ColorRGBA(0.40f, 0.95f, 1.0f, 0.9f));
		}
		return true;
	}

	case MODE_COSMIC:
	{
		// Render cosmic purple/magenta gravitational energy stream
		const int Segments = std::clamp((int)(Distance / 16.0f), 4, 64);
		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->BlendAdditive();
		m_pClient->Graphics()->QuadsBegin();

		for(int i = 0; i < Segments; ++i)
		{
			const float t0 = (float)i / (float)Segments;
			const float t1 = (float)(i + 1) / (float)Segments;
			const vec2 p0 = mix(HookPos, Pos, t0);
			const vec2 p1 = mix(HookPos, Pos, t1);

			const float Pulse0 = 0.8f + 0.2f * std::sin(GlobalTime * 14.0f + t0 * 8.0f);
			const float Pulse1 = 0.8f + 0.2f * std::sin(GlobalTime * 14.0f + t1 * 8.0f);

			const ColorRGBA CosmicOuter(0.75f, 0.15f, 0.95f, 0.65f * Alpha * Pulse0);
			const ColorRGBA CosmicCore(0.20f, 0.90f, 1.0f, 0.85f * Alpha * Pulse1);

			const float Thick = 4.2f * Pulse0;
			m_pClient->Graphics()->SetColor(CosmicOuter);
			IGraphics::CFreeformItem OuterQuad(
				p0 - Normal * Thick, p0 + Normal * Thick,
				p1 - Normal * Thick, p1 + Normal * Thick);
			m_pClient->Graphics()->QuadsDrawFreeform(&OuterQuad, 1);

			const float CoreThick = 1.4f;
			m_pClient->Graphics()->SetColor(CosmicCore);
			IGraphics::CFreeformItem CoreQuad(
				p0 - Normal * CoreThick, p0 + Normal * CoreThick,
				p1 - Normal * CoreThick, p1 + Normal * CoreThick);
			m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);
		}

		m_pClient->Graphics()->QuadsEnd();
		m_pClient->Graphics()->BlendNormal();
		return true;
	}

	default:
		return false;
	}
}
