#include "wnkl_weapon_vfx.h"

#include <base/math.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <generated/client_data.h>
#include <generated/protocol.h>

#include <game/client/gameclient.h>
#include <game/collision.h>

#include <algorithm>
#include <cmath>

namespace
{
ColorRGBA BlendCol(const ColorRGBA &A, const ColorRGBA &B, float T)
{
	return ColorRGBA(mix(A.r, B.r, T), mix(A.g, B.g, T), mix(A.b, B.b, T), mix(A.a, B.a, T));
}
} // namespace

void CWnklModWeaponVfx::Init(CGameClient *pClient)
{
	m_pClient = pClient;
}

void CWnklModWeaponVfx::Reset()
{
}

bool CWnklModWeaponVfx::RenderWeaponLaser(vec2 From, vec2 Pos, ColorRGBA OuterColor, ColorRGBA InnerColor, float TicksBody, float TicksHead, int Type) const
{
	if(!g_Config.m_WnklExtEnable)
		return false;

	if(Type != LASERTYPE_RIFLE && Type != LASERTYPE_SHOTGUN && Type >= 0)
		return false;

	const bool Shotgun = Type == LASERTYPE_SHOTGUN;
	const int Enabled = Shotgun ? g_Config.m_WnklModShotgunGlow : g_Config.m_WnklModLaserGlow;
	const int Power = Shotgun ? g_Config.m_WnklModShotgunGlowPower : g_Config.m_WnklModLaserGlowPower;
	if(!Enabled || Power <= 0)
		return false;

	const int Mode = std::clamp(Shotgun ? g_Config.m_WnklModShotgunGlowMode : g_Config.m_WnklModLaserGlowMode, 0, (int)NUM_MODES - 1);
	const unsigned CustomColor = Shotgun ? g_Config.m_WnklModShotgunGlowColor : g_Config.m_WnklModLaserGlowColor;

	ColorRGBA DrawOuter = OuterColor;
	ColorRGBA DrawInner = InnerColor;

	if(CustomColor != 0)
	{
		DrawOuter = color_cast<ColorRGBA>(ColorHSLA(CustomColor)).WithAlpha(OuterColor.a);
		DrawInner = BlendCol(DrawOuter, ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), 0.65f).WithAlpha(InnerColor.a);
	}
	if(Mode == MODE_CRYSTAL)
	{
		DrawOuter = BlendCol(OuterColor, Shotgun ? ColorRGBA(0.96f, 0.82f, 0.45f, 1.0f) : ColorRGBA(0.65f, 0.92f, 1.0f, 1.0f), 0.75f).WithAlpha(OuterColor.a);
		DrawInner = BlendCol(InnerColor, Shotgun ? ColorRGBA(1.0f, 0.95f, 0.70f, 1.0f) : ColorRGBA(0.90f, 0.98f, 1.0f, 1.0f), 0.75f).WithAlpha(InnerColor.a);
	}

	const int TuneZone = (m_pClient->Client()->State() == IClient::STATE_ONLINE && m_pClient->m_GameWorld.m_WorldConfig.m_UseTuneZones) ? m_pClient->Collision()->IsTune(m_pClient->Collision()->GetMapIndex(From)) : 0;
	const float Delay = m_pClient->GetTuning(TuneZone)->m_LaserBounceDelay;
	const float Ms = TicksBody * 1000.0f / m_pClient->Client()->GameTickSpeed();
	const float Fade = 1.0f - std::clamp(Ms / std::max(Delay, 0.001f), 0.0f, 1.0f);

	RenderLaser(From, Pos, DrawOuter, DrawInner, Fade, TicksHead, Mode, (float)Power);

	const int Particle = ((int)TicksHead % 3 + 3) % 3;
	m_pClient->Graphics()->TextureSet(m_pClient->m_ParticlesSkin.m_aSpriteParticleSplat[Particle]);
	m_pClient->Graphics()->QuadsBegin();
	m_pClient->Graphics()->QuadsSetRotation((int)TicksHead);
	m_pClient->Graphics()->SetColor(DrawOuter.WithMultipliedAlpha(Fade));
	IGraphics::CQuadItem Outer(Pos.x, Pos.y, 24.0f, 24.0f);
	m_pClient->Graphics()->QuadsDraw(&Outer, 1);
	m_pClient->Graphics()->SetColor(DrawInner.WithMultipliedAlpha(Fade));
	IGraphics::CQuadItem Inner(Pos.x, Pos.y, 20.0f, 20.0f);
	m_pClient->Graphics()->QuadsDraw(&Inner, 1);
	m_pClient->Graphics()->QuadsEnd();

	RenderLaserRings(Pos, DrawOuter, Power * Fade, TicksHead, Mode);
	RenderImpactStar(Pos, DrawInner, Fade, TicksHead);
	m_pClient->Graphics()->QuadsSetRotation(0.0f);
	return true;
}

void CWnklModWeaponVfx::RenderLaser(vec2 From, vec2 Pos, const ColorRGBA &OuterColor, const ColorRGBA &InnerColor, float WidthScale, float, int Mode, float Power) const
{
	const float Len = distance(Pos, From);
	if(Len <= 0.0f || WidthScale <= 0.001f || Power <= 0.0f)
		return;

	const vec2 Dir = normalize(Pos - From);
	const vec2 Normal = vec2(Dir.y, -Dir.x);
	const float NormPower = std::clamp(Power / 50.0f, 0.05f, 2.0f);
	const float GlobalTime = m_pClient->Client()->GlobalTime();

	ColorRGBA GlowCol = InnerColor;
	ColorRGBA BloomCol = OuterColor;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	float BloomAlpha = 0.18f;
	float GlowAlpha = 0.72f;
	if(Mode == MODE_PULSE)
	{
		const float Wave = 0.70f + 0.30f * std::sin(GlobalTime * 12.0f);
		GlowCol = InnerColor.Multiply(Wave);
		BloomCol = BlendCol(OuterColor, ColorRGBA(0.20f, 0.90f, 1.0f, 1.0f), 0.70f).Multiply(Wave);
		BloomAlpha = 0.22f;
		GlowAlpha = 0.75f;
	}
	else if(Mode == MODE_CRYSTAL)
	{
		GlowCol = BlendCol(InnerColor, ColorRGBA(0.70f, 0.95f, 1.0f, 1.0f), 0.65f);
		BloomCol = BlendCol(OuterColor, ColorRGBA(0.35f, 0.85f, 1.0f, 1.0f), 0.55f);
		BloomAlpha = 0.20f;
		GlowAlpha = 0.75f;
	}
	else if(Mode == MODE_PRISM)
	{
		const float Hue = fmod(GlobalTime * 0.5f, 1.0f);
		GlowCol = color_cast<ColorRGBA>(ColorHSLA(Hue, 1.0f, 0.60f));
		BloomCol = color_cast<ColorRGBA>(ColorHSLA(fmod(Hue + 0.25f, 1.0f), 1.0f, 0.60f));
	}

	const float OuterBloomWidth = (8.0f + NormPower * 6.0f) * WidthScale;
	m_pClient->Graphics()->SetColor(BloomCol.WithAlpha(BloomAlpha * OuterColor.a * WidthScale));
	IGraphics::CFreeformItem FreeformOuter(
		From - Normal * OuterBloomWidth, From + Normal * OuterBloomWidth,
		Pos - Normal * OuterBloomWidth, Pos + Normal * OuterBloomWidth);
	m_pClient->Graphics()->QuadsDrawFreeform(&FreeformOuter, 1);

	const float MainGlowWidth = (4.0f + NormPower * 3.0f) * WidthScale;
	m_pClient->Graphics()->SetColor(GlowCol.WithAlpha(GlowAlpha * InnerColor.a * WidthScale));
	IGraphics::CFreeformItem FreeformMain(
		From - Normal * MainGlowWidth, From + Normal * MainGlowWidth,
		Pos - Normal * MainGlowWidth, Pos + Normal * MainGlowWidth);
	m_pClient->Graphics()->QuadsDrawFreeform(&FreeformMain, 1);

	const float CoreWidth = 1.8f * WidthScale;
	m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * InnerColor.a * WidthScale));
	IGraphics::CFreeformItem FreeformCore(
		From - Normal * CoreWidth, From + Normal * CoreWidth,
		Pos - Normal * CoreWidth, Pos + Normal * CoreWidth);
	m_pClient->Graphics()->QuadsDrawFreeform(&FreeformCore, 1);

	if(Mode == MODE_PULSE)
	{
		const int WaveSegments = std::clamp((int)(Len / 6.0f), 20, 80);
		const float WaveLength = 40.0f;
		const float WaveSpeed = 14.0f;
		const float WaveAmp = (3.8f + NormPower * 2.5f) * WidthScale;

		for(int wave = 0; wave < 2; ++wave)
		{
			const float WaveSign = (wave == 0) ? 1.0f : -1.0f;
			const float PhaseOffset = wave * pi;

			for(int i = 0; i < WaveSegments; ++i)
			{
				const float t0 = (float)i / (float)WaveSegments;
				const float t1 = (float)(i + 1) / (float)WaveSegments;

				const float d0 = t0 * Len;
				const float d1 = t1 * Len;

				const float Offset0 = std::sin((d0 / WaveLength) * 2.0f * pi - GlobalTime * WaveSpeed + PhaseOffset) * WaveAmp * WaveSign;
				const float Offset1 = std::sin((d1 / WaveLength) * 2.0f * pi - GlobalTime * WaveSpeed + PhaseOffset) * WaveAmp * WaveSign;

				const vec2 p0 = mix(From, Pos, t0) + Normal * Offset0;
				const vec2 p1 = mix(From, Pos, t1) + Normal * Offset1;
				const float CoilW = 1.3f * WidthScale;

				m_pClient->Graphics()->SetColor(ColorRGBA(0.85f, 0.98f, 1.0f, 0.85f * WidthScale * InnerColor.a));
				IGraphics::CFreeformItem CoilSeg(
					p0 - Normal * CoilW, p0 + Normal * CoilW,
					p1 - Normal * CoilW, p1 + Normal * CoilW);
				m_pClient->Graphics()->QuadsDrawFreeform(&CoilSeg, 1);
			}
		}
	}
	else if(Mode == MODE_CRYSTAL)
	{
		const int NumNodes = std::clamp((int)(Len / 45.0f), 3, 10);
		for(int i = 1; i < NumNodes; ++i)
		{
			const float t = (float)i / (float)NumNodes;
			const vec2 NodePos = mix(From, Pos, t);
			const float Shimmer = 0.65f + 0.35f * std::sin(GlobalTime * 9.0f + i * 1.85f);
			const float NodeR = (3.5f + 2.0f * Shimmer) * WidthScale * NormPower;

			m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f * WidthScale * Shimmer * InnerColor.a));
			IGraphics::CFreeformItem Diamond(
				NodePos - Dir * (NodeR * 1.6f),
				NodePos + Normal * NodeR,
				NodePos - Normal * NodeR,
				NodePos + Dir * (NodeR * 1.6f));
			m_pClient->Graphics()->QuadsDrawFreeform(&Diamond, 1);
		}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();
}

void CWnklModWeaponVfx::RenderImpactStar(vec2 Pos, const ColorRGBA &Color, float Scale, float) const
{
	if(Scale <= 0.05f)
		return;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	const float FlareR = 7.0f * Scale;
	m_pClient->Graphics()->SetColor(Color.WithAlpha(0.40f * Scale * Color.a));
	const int FlareSegs = 16;
	const float FlareStep = 2.0f * pi / (float)FlareSegs;
	for(int i = 0; i < FlareSegs; ++i)
	{
		const float a0 = i * FlareStep;
		const float a1 = (i + 1) * FlareStep;
		const vec2 p0 = Pos + vec2(std::cos(a0), std::sin(a0)) * FlareR;
		const vec2 p1 = Pos + vec2(std::cos(a1), std::sin(a1)) * FlareR;
		IGraphics::CFreeformItem Tri(Pos, Pos, p0, p1);
		m_pClient->Graphics()->QuadsDrawFreeform(&Tri, 1);
	}

	const float RayLen = 13.0f * Scale;
	const float RayThick = 1.6f * Scale;
	m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f * Scale * Color.a));

	IGraphics::CFreeformItem RayH(
		Pos.x - RayLen, Pos.y - RayThick * 0.5f,
		Pos.x + RayLen, Pos.y - RayThick * 0.5f,
		Pos.x - RayLen, Pos.y + RayThick * 0.5f,
		Pos.x + RayLen, Pos.y + RayThick * 0.5f);
	m_pClient->Graphics()->QuadsDrawFreeform(&RayH, 1);

	IGraphics::CFreeformItem RayV(
		Pos.x - RayThick * 0.5f, Pos.y - RayLen,
		Pos.x + RayThick * 0.5f, Pos.y - RayLen,
		Pos.x - RayThick * 0.5f, Pos.y + RayLen,
		Pos.x + RayThick * 0.5f, Pos.y + RayLen);
	m_pClient->Graphics()->QuadsDrawFreeform(&RayV, 1);

	const float DiagLen = 8.0f * Scale;
	const float DiagThick = 1.2f * Scale;
	const vec2 Diag1 = normalize(vec2(1.0f, 1.0f));
	const vec2 Diag1Norm = vec2(Diag1.y, -Diag1.x) * DiagThick;
	const vec2 Diag2 = normalize(vec2(-1.0f, 1.0f));
	const vec2 Diag2Norm = vec2(Diag2.y, -Diag2.x) * DiagThick;

	m_pClient->Graphics()->SetColor(Color.WithAlpha(0.65f * Scale * Color.a));
	IGraphics::CFreeformItem RayD1(
		Pos - Diag1 * DiagLen - Diag1Norm, Pos - Diag1 * DiagLen + Diag1Norm,
		Pos + Diag1 * DiagLen - Diag1Norm, Pos + Diag1 * DiagLen + Diag1Norm);
	m_pClient->Graphics()->QuadsDrawFreeform(&RayD1, 1);

	IGraphics::CFreeformItem RayD2(
		Pos - Diag2 * DiagLen - Diag2Norm, Pos - Diag2 * DiagLen + Diag2Norm,
		Pos + Diag2 * DiagLen - Diag2Norm, Pos + Diag2 * DiagLen + Diag2Norm);
	m_pClient->Graphics()->QuadsDrawFreeform(&RayD2, 1);

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();
}

void CWnklModWeaponVfx::RenderLaserRings(vec2 Pos, const ColorRGBA &Color, float PowerScale, float TicksHead, int Mode) const
{
	const float NormPower = std::clamp(PowerScale / 50.0f, 0.0f, 2.0f);
	const float BaseAlpha = std::clamp(Color.a * std::min(NormPower, 1.0f), 0.0f, 1.0f);
	if(BaseAlpha <= 0.001f)
		return;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	const auto DrawRing = [this, Pos](float Radius, float Thickness, int Segments) {
		const float Step = 2.0f * pi / Segments;
		for(int i = 0; i < Segments; ++i)
		{
			const vec2 Dir0 = direction(i * Step);
			const vec2 Dir1 = direction((i + 1) * Step);
			IGraphics::CFreeformItem Quad(
				Pos + Dir0 * (Radius - Thickness * 0.5f), Pos + Dir0 * (Radius + Thickness * 0.5f),
				Pos + Dir1 * (Radius - Thickness * 0.5f), Pos + Dir1 * (Radius + Thickness * 0.5f));
			m_pClient->Graphics()->QuadsDrawFreeform(&Quad, 1);
		}
	};

	if(Mode == MODE_CLASSIC)
	{
		const float aRadii[4] = {5.0f, 10.0f, 16.0f, 22.0f};
		const float aAlphas[4] = {0.50f, 0.32f, 0.18f, 0.08f};
		for(int ring = 0; ring < 4; ++ring)
		{
			const float R = aRadii[ring] * NormPower;
			const float Thickness = (1.2f + ring * 0.25f) * NormPower;
			const float Alpha = BaseAlpha * aAlphas[ring];
			m_pClient->Graphics()->SetColor(Color.WithAlpha(Alpha));

			DrawRing(R, Thickness, 32);
		}
	}
	else if(Mode == MODE_PULSE)
	{
		const float Phase = fmod(TicksHead * 0.08f, 1.0f);
		for(int ring = 0; ring < 3; ++ring)
		{
			const float RingPhase = fmod(Phase + ring * 0.33f, 1.0f);
			const float R = (3.0f + RingPhase * 20.0f) * NormPower;
			const float Thickness = 1.3f * NormPower;
			const float Alpha = BaseAlpha * (1.0f - RingPhase) * 0.45f;
			m_pClient->Graphics()->SetColor(Color.WithAlpha(Alpha));

			DrawRing(R, Thickness, 32);
		}
	}
	else if(Mode == MODE_CRYSTAL)
	{
		const float Shimmer = 0.88f + 0.12f * std::sin(TicksHead * 0.35f);
		const ColorRGBA CyanGold = BlendCol(Color, ColorRGBA(0.75f, 0.96f, 1.0f, 1.0f), 0.65f);
		const float aRadii[3] = {6.0f, 13.0f, 21.0f};
		for(int ring = 0; ring < 3; ++ring)
		{
			const float R = aRadii[ring] * NormPower * Shimmer;
			const float Thickness = (1.2f + ring * 0.3f) * NormPower;
			const float Alpha = BaseAlpha * (0.38f / (float)(ring + 1));
			m_pClient->Graphics()->SetColor(CyanGold.WithAlpha(Alpha));

			DrawRing(R, Thickness, 8 + ring * 4);
		}
	}
	else if(Mode == MODE_PRISM)
	{
		const float Phase = TicksHead * 0.04f;
		const ColorRGBA aPrismCols[4] = {
			ColorRGBA(0.70f, 0.15f, 0.95f, 1.0f),
			ColorRGBA(0.15f, 0.90f, 0.40f, 1.0f),
			ColorRGBA(0.10f, 0.85f, 0.95f, 1.0f),
			ColorRGBA(0.95f, 0.20f, 0.50f, 1.0f)};
		const float aRadii[4] = {6.0f, 12.0f, 18.0f, 24.0f};
		for(int ring = 0; ring < 4; ++ring)
		{
			const float HueShift = fmod(Phase + ring * 0.25f, 1.0f);
			const ColorRGBA PrismColor = BlendCol(aPrismCols[ring], color_cast<ColorRGBA>(ColorHSLA(HueShift, 1.0f, 0.65f)), 0.4f);
			const float R = aRadii[ring] * NormPower;
			const float Thickness = (1.2f + ring * 0.2f) * NormPower;
			const float Alpha = BaseAlpha * (0.35f - ring * 0.06f);
			m_pClient->Graphics()->SetColor(PrismColor.WithAlpha(Alpha));

			DrawRing(R, Thickness, 32);
		}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();
}

void CWnklModWeaponVfx::RenderRocketTrail(vec2 StartPos, vec2 StartVel, float Curvature, float Speed, float Time, float Alpha) const
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModRocketGlow || g_Config.m_WnklModRocketGlowPower <= 0)
		return;

	constexpr int NumSamples = 16;
	vec2 aPoints[NumSamples];
	float aAlphas[NumSamples];
	const float SampleTime = std::min(Time, 0.32f);

	for(int i = 0; i < NumSamples; ++i)
	{
		const float Sample = std::max(0.0f, Time - i / (float)(NumSamples - 1) * SampleTime);
		aPoints[i] = CalcPos(StartPos, StartVel, Curvature, Speed, Sample);
		aAlphas[i] = Alpha;
	}

	RenderRocketTrajectory(aPoints, aAlphas, NumSamples, g_Config.m_WnklModRocketGlowMode, (float)g_Config.m_WnklModRocketGlowPower);
}

void CWnklModWeaponVfx::RenderRocketTrajectory(const vec2 *pPoints, const float *pAlphas, int NumPoints, int Mode, float Power) const
{
	if(NumPoints < 2 || Power <= 0.01f)
		return;

	ColorRGBA UserRocketCol(1.0f, 0.55f, 0.15f, 1.0f);
	if(g_Config.m_WnklModRocketGlowColor != 0)
	{
		ColorHSLA Hsl(g_Config.m_WnklModRocketGlowColor);
		if(Hsl.l < 0.08f)
			Hsl.l = 0.55f;
		if(Hsl.s < 0.08f)
			Hsl.s = 0.85f;
		UserRocketCol = color_cast<ColorRGBA>(Hsl);
	}

	const float GlobalTime = m_pClient->Client()->GlobalTime();
	const float BaseWidth = (9.0f + (Power / 50.0f) * 5.0f);

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->BlendAdditive();
	m_pClient->Graphics()->QuadsBegin();

	switch(Mode)
	{
	case MODE_CLASSIC:
	{
		for(int i = 0; i < NumPoints - 1; ++i)
		{
			const float t0 = (float)i / (float)(NumPoints - 1);
			const float t1 = (float)(i + 1) / (float)(NumPoints - 1);

			const vec2 P0 = pPoints[i];
			const vec2 P1 = pPoints[i + 1];
			const float SegLen = distance(P0, P1);
			if(SegLen <= 0.001f)
				continue;

			const vec2 SegDir = (P1 - P0) / SegLen;
			const vec2 SegNorm = vec2(-SegDir.y, SegDir.x);

			const float W0 = BaseWidth * (1.0f - t0 * 0.85f);
			const float W1 = BaseWidth * (1.0f - t1 * 0.85f);
			const float CoreW0 = W0 * 0.38f;
			const float CoreW1 = W1 * 0.38f;

			ColorRGBA Col0 = (t0 < 0.35f) ? BlendCol(ColorRGBA(1.0f, 0.95f, 0.80f, 1.0f), UserRocketCol, t0 / 0.35f) :
							BlendCol(UserRocketCol, ColorRGBA(0.85f, 0.25f, 0.05f, 0.6f), (t0 - 0.35f) / 0.65f);

			const float Fade0 = (1.0f - t0) * pAlphas[i];

			m_pClient->Graphics()->SetColor(Col0.WithAlpha(Col0.a * Fade0 * 0.90f));
			IGraphics::CFreeformItem OuterQuad(
				P0 - SegNorm * W0, P0 + SegNorm * W0,
				P1 - SegNorm * W1, P1 + SegNorm * W1);
			m_pClient->Graphics()->QuadsDrawFreeform(&OuterQuad, 1);

			if(t0 < 0.6f)
			{
				m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, Fade0 * 0.95f));
				IGraphics::CFreeformItem CoreQuad(
					P0 - SegNorm * CoreW0, P0 + SegNorm * CoreW0,
					P1 - SegNorm * CoreW1, P1 + SegNorm * CoreW1);
				m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);
			}
		}
		break;
	}
	case MODE_PULSE:
	{
		const ColorRGBA PulseCyan = BlendCol(UserRocketCol, ColorRGBA(0.15f, 0.90f, 1.0f, 1.0f), 0.75f);
		for(int i = 0; i < NumPoints - 1; ++i)
		{
			const float t0 = (float)i / (float)(NumPoints - 1);
			const float t1 = (float)(i + 1) / (float)(NumPoints - 1);

			const vec2 P0 = pPoints[i];
			const vec2 P1 = pPoints[i + 1];
			const float SegLen = distance(P0, P1);
			if(SegLen <= 0.001f)
				continue;

			const vec2 SegDir = (P1 - P0) / SegLen;
			const vec2 SegNorm = vec2(-SegDir.y, SegDir.x);

			const float Pulse0 = 0.5f + 0.5f * std::sin(GlobalTime * 20.0f + t0 * 12.0f);
			const float Pulse1 = 0.5f + 0.5f * std::sin(GlobalTime * 20.0f + t1 * 12.0f);

			const float W0 = (BaseWidth * 0.65f + BaseWidth * 0.35f * Pulse0) * (1.0f - t0 * 0.80f);
			const float W1 = (BaseWidth * 0.65f + BaseWidth * 0.35f * Pulse1) * (1.0f - t1 * 0.80f);

			const float Fade0 = (1.0f - t0) * pAlphas[i];

			m_pClient->Graphics()->SetColor(PulseCyan.WithAlpha(Fade0 * 0.88f));
			IGraphics::CFreeformItem BloomQuad(
				P0 - SegNorm * W0, P0 + SegNorm * W0,
				P1 - SegNorm * W1, P1 + SegNorm * W1);
			m_pClient->Graphics()->QuadsDrawFreeform(&BloomQuad, 1);

			m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, Fade0 * 0.95f));
			IGraphics::CFreeformItem CoreQuad(
				P0 - SegNorm * (W0 * 0.35f), P0 + SegNorm * (W0 * 0.35f),
				P1 - SegNorm * (W1 * 0.35f), P1 + SegNorm * (W1 * 0.35f));
			m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);

			if(i % 2 == 0)
			{
				const float Jitter = std::sin(GlobalTime * 70.0f + i * 9.2f) * (6.5f * (Power / 50.0f));
				const vec2 SparkPos = mix(P0, P1, 0.5f) + SegNorm * Jitter;
				const float SparkW = 1.3f;

				m_pClient->Graphics()->SetColor(ColorRGBA(0.85f, 0.98f, 1.0f, Fade0 * 0.90f));
				IGraphics::CFreeformItem SparkSeg(
					P0 - SegNorm * SparkW, P0 + SegNorm * SparkW,
					SparkPos - SegNorm * SparkW, SparkPos + SegNorm * SparkW);
				m_pClient->Graphics()->QuadsDrawFreeform(&SparkSeg, 1);
			}
		}
		break;
	}
	case MODE_PRISM:
	{
		for(int i = 0; i < NumPoints - 1; ++i)
		{
			const float t0 = (float)i / (float)(NumPoints - 1);
			const float t1 = (float)(i + 1) / (float)(NumPoints - 1);

			const vec2 P0 = pPoints[i];
			const vec2 P1 = pPoints[i + 1];
			const float SegLen = distance(P0, P1);
			if(SegLen <= 0.001f)
				continue;

			const vec2 SegDir = (P1 - P0) / SegLen;
			const vec2 SegNorm = vec2(-SegDir.y, SegDir.x);

			const float W0 = BaseWidth * (1.0f - t0 * 0.80f);
			const float W1 = BaseWidth * (1.0f - t1 * 0.80f);

			const float Hue0 = fmod(GlobalTime * 0.8f + t0 * 0.8f, 1.0f);
			const ColorRGBA Col0 = color_cast<ColorRGBA>(ColorHSLA(Hue0, 1.0f, 0.60f));

			const float Fade0 = (1.0f - t0) * pAlphas[i];

			m_pClient->Graphics()->SetColor(Col0.WithAlpha(Fade0 * 0.85f));
			IGraphics::CFreeformItem RainbowQuad(
				P0 - SegNorm * W0, P0 + SegNorm * W0,
				P1 - SegNorm * W1, P1 + SegNorm * W1);
			m_pClient->Graphics()->QuadsDrawFreeform(&RainbowQuad, 1);

			m_pClient->Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, Fade0 * 0.90f));
			IGraphics::CFreeformItem CoreQuad(
				P0 - SegNorm * (W0 * 0.28f), P0 + SegNorm * (W0 * 0.28f),
				P1 - SegNorm * (W1 * 0.28f), P1 + SegNorm * (W1 * 0.28f));
			m_pClient->Graphics()->QuadsDrawFreeform(&CoreQuad, 1);
		}
		break;
	}
	case MODE_CRYSTAL:
	{
		for(int i = 0; i < NumPoints; ++i)
		{
			const float t = (float)i / (float)(NumPoints - 1);
			const vec2 Center = pPoints[i];
			const float ShardSize = (BaseWidth * 0.75f) * (1.0f - t * 0.75f);
			const float OrbAngle = GlobalTime * 8.0f + i * 0.85f;
			const vec2 Dir = vec2(std::cos(OrbAngle), std::sin(OrbAngle));
			const vec2 Norm = vec2(-Dir.y, Dir.x);

			const float Fade = (1.0f - t) * pAlphas[i];
			const ColorRGBA Shimmer = (i % 2 == 0) ? UserRocketCol : ColorRGBA(0.85f, 0.95f, 1.0f, 1.0f);

			m_pClient->Graphics()->SetColor(Shimmer.WithAlpha(Fade * 0.90f));
			IGraphics::CFreeformItem ShardRhombus(
				Center - Dir * (ShardSize * 1.5f),
				Center + Norm * (ShardSize * 0.85f),
				Center - Norm * (ShardSize * 0.85f),
				Center + Dir * (ShardSize * 1.5f));
			m_pClient->Graphics()->QuadsDrawFreeform(&ShardRhombus, 1);
		}
		break;
	}
	}

	m_pClient->Graphics()->QuadsEnd();
	m_pClient->Graphics()->BlendNormal();
}
