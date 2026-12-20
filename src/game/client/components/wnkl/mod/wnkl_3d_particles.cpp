#include "wnkl_3d_particles.h"

#include <base/math.h>
#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>
#include <game/collision.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float MAX_DELTA = 0.1f;
constexpr float PROJ_DIST = 600.0f;
constexpr float PROJ_SCALE_MIN = 0.5f;
constexpr float PROJ_SCALE_MAX = 1.6f;
constexpr int PARTICLE_MAX_CUBE = 150;
constexpr int PARTICLE_MAX_HEART = 100;
constexpr float GLOW_ALPHA = 0.35f;
constexpr float GLOW_OFFSET = 2.0f;
constexpr float HEART_SIZE_SCALE = 0.09f;

const std::array<vec3, 8> g_aCubeVertices = {{
	vec3(-1.0f, -1.0f, -1.0f),
	vec3(1.0f, -1.0f, -1.0f),
	vec3(1.0f, 1.0f, -1.0f),
	vec3(-1.0f, 1.0f, -1.0f),
	vec3(-1.0f, -1.0f, 1.0f),
	vec3(1.0f, -1.0f, 1.0f),
	vec3(1.0f, 1.0f, 1.0f),
	vec3(-1.0f, 1.0f, 1.0f),
}};

const std::array<std::array<int, 2>, 12> g_aCubeEdges = {{
	{{0, 1}},
	{{1, 2}},
	{{2, 3}},
	{{3, 0}},
	{{4, 5}},
	{{5, 6}},
	{{6, 7}},
	{{7, 4}},
	{{0, 4}},
	{{1, 5}},
	{{2, 6}},
	{{3, 7}},
}};

constexpr int HEART_POINTS = 8;
constexpr int HEART_LAYERS = 2;
constexpr float HEART_THICKNESS = 0.28f;

struct SRotation
{
	float m_Cx, m_Sx, m_Cy, m_Sy, m_Cz, m_Sz;
};

SRotation MakeRotation(const vec3 &Rot)
{
	return SRotation{
		std::cos(Rot.x), std::sin(Rot.x),
		std::cos(Rot.y), std::sin(Rot.y),
		std::cos(Rot.z), std::sin(Rot.z)};
}

vec3 RotateVec3(const vec3 &V, const SRotation &Rot)
{
	vec3 R = vec3(V.x * Rot.m_Cz - V.y * Rot.m_Sz, V.x * Rot.m_Sz + V.y * Rot.m_Cz, V.z);
	R = vec3(R.x, R.y * Rot.m_Cx - R.z * Rot.m_Sx, R.y * Rot.m_Sx + R.z * Rot.m_Cx);
	R = vec3(R.x * Rot.m_Cy + R.z * Rot.m_Sy, R.y, -R.x * Rot.m_Sy + R.z * Rot.m_Cy);
	return R;
}

vec2 ProjectPoint(const vec3 &Pos, const vec2 &Center)
{
	const float Scale = std::clamp(PROJ_DIST / (PROJ_DIST + Pos.z), PROJ_SCALE_MIN, PROJ_SCALE_MAX);
	const vec2 Rel = vec2(Pos.x - Center.x, Pos.y - Center.y);
	return Center + Rel * Scale;
}

const std::array<vec3, HEART_POINTS> &HeartVertices()
{
	static std::array<vec3, HEART_POINTS> s_aVerts;
	static bool s_Initialized = false;
	if(!s_Initialized)
	{
		for(int i = 0; i < HEART_POINTS; i++)
		{
			const float T = 2.0f * pi * (float)i / (float)HEART_POINTS;
			const float X = 16.0f * std::pow(std::sin(T), 3.0f);
			const float Y = 13.0f * std::cos(T) - 5.0f * std::cos(2.0f * T) - 2.0f * std::cos(3.0f * T) - std::cos(4.0f * T);
			s_aVerts[i] = vec3(X, -Y, 0.0f);
		}
		s_Initialized = true;
	}
	return s_aVerts;
}

int PickType(int ConfigType)
{
	if(ConfigType == CWnklMod3DParticles::SHAPE_MIXED)
		return random_float() > 0.5f ? (int)CWnklMod3DParticles::SHAPE_CUBE : (int)CWnklMod3DParticles::SHAPE_HEART;
	return ConfigType;
}
} // namespace

void CWnklMod3DParticles::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	m_HasConfigSnapshot = false;
	ResetParticles();
}

void CWnklMod3DParticles::Reset()
{
	m_HasConfigSnapshot = false;
	ResetParticles();
}

void CWnklMod3DParticles::ResetParticles()
{
	m_vParticles.clear();
	m_HasLastLocalPos = false;
	m_LastLocalPos = vec2(0.0f, 0.0f);
}

ColorRGBA CWnklMod3DParticles::MakeParticleColor()
{
	ColorRGBA BaseColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_WnklMod3DParticlesColor, true));
	if(g_Config.m_WnklMod3DParticlesColorMode == 2)
	{
		const ColorHSLA RandomColor(random_float(), 0.85f, 0.65f, BaseColor.a);
		BaseColor = color_cast<ColorRGBA>(RandomColor);
	}
	return BaseColor;
}

void CWnklMod3DParticles::OnRender()
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklMod3DParticles)
	{
		if(!m_vParticles.empty())
			ResetParticles();
		return;
	}

	if(m_pClient->Client()->State() != IClient::STATE_ONLINE && m_pClient->Client()->State() != IClient::STATE_DEMOPLAYBACK)
	{
		ResetParticles();
		return;
	}

	const int CurType = g_Config.m_WnklMod3DParticlesType;
	const int CurSizeMax = g_Config.m_WnklMod3DParticlesSizeMax;
	const int CurDensity = g_Config.m_WnklMod3DParticlesDensity;
	const int CurColorMode = g_Config.m_WnklMod3DParticlesColorMode;
	const unsigned CurColor = g_Config.m_WnklMod3DParticlesColor;

	const bool StructuralChanged = !m_HasConfigSnapshot ||
		CurType != m_LastType ||
		CurSizeMax != m_LastSizeMax ||
		CurDensity != m_LastDensity;

	if(StructuralChanged)
	{
		m_LastType = CurType;
		m_LastSizeMax = CurSizeMax;
		m_LastDensity = CurDensity;
		m_LastColorMode = CurColorMode;
		m_LastColor = CurColor;
		m_HasConfigSnapshot = true;
		ResetParticles();
		m_LastAutoCount = 0;
	}
	else if(CurColorMode != m_LastColorMode || CurColor != m_LastColor)
	{
		for(auto &Part : m_vParticles)
		{
			if(CurColorMode == 2)
				Part.m_Color = MakeParticleColor();
			else
				Part.m_Color = color_cast<ColorRGBA>(ColorHSLA(CurColor, true));
		}
		m_LastColorMode = CurColorMode;
		m_LastColor = CurColor;
	}

	if(m_pClient->Graphics()->ScreenWidth() <= 0 || m_pClient->Graphics()->ScreenHeight() <= 0 || m_pClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	const float Delta = std::clamp(m_pClient->Client()->RenderFrameTime(), 0.0f, MAX_DELTA);
	if(Delta <= 0.0f)
		return;

	vec2 LocalPos = m_pClient->m_Camera.m_Center;
	if(m_pClient->m_Snap.m_pLocalCharacter != nullptr)
		LocalPos = m_pClient->m_LocalCharacterPos;

	vec2 LocalVel(0.0f, 0.0f);
	if(m_HasLastLocalPos)
		LocalVel = (LocalPos - m_LastLocalPos) / Delta;
	m_LastLocalPos = LocalPos;
	m_HasLastLocalPos = true;

	const float Depth = std::clamp((float)g_Config.m_WnklMod3DParticlesDepth, 50.0f, 800.0f);
	const float BaseAlpha = std::clamp(g_Config.m_WnklMod3DParticlesAlpha / 100.0f, 0.0f, 1.0f);

	float aScreenPrev[4];
	m_pClient->Graphics()->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const vec2 Center = m_pClient->m_Camera.m_Center;
	const float CamZoom = m_pClient->m_Camera.m_Zoom;
	float aWorld[4];
	m_pClient->Graphics()->MapScreenToWorld(Center.x, Center.y, 100.0f, 100.0f, 100.0f, 0, 0, m_pClient->Graphics()->ScreenAspect(), CamZoom, aWorld);
	m_pClient->Graphics()->MapScreen(aWorld[0], aWorld[1], aWorld[2], aWorld[3]);

	const float ScreenMinX = std::min(aWorld[0], aWorld[2]);
	const float ScreenMaxX = std::max(aWorld[0], aWorld[2]);
	const float ScreenMinY = std::min(aWorld[1], aWorld[3]);
	const float ScreenMaxY = std::max(aWorld[1], aWorld[3]);
	const float ScreenCenterX = m_pClient->m_Camera.m_Center.x;
	const float ScreenCenterY = m_pClient->m_Camera.m_Center.y;

	const float MapMinX = 0.0f;
	const float MapMinY = 0.0f;
	const float MapMaxX = m_pClient->Collision()->GetWidth() * 32.0f;
	const float MapMaxY = m_pClient->Collision()->GetHeight() * 32.0f;
	const float MapW = MapMaxX - MapMinX;
	const float MapH = MapMaxY - MapMinY;
	if(MapW <= 0.0f || MapH <= 0.0f)
	{
		m_pClient->Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
		return;
	}

	int ConfigType = std::clamp(g_Config.m_WnklMod3DParticlesType, (int)SHAPE_CUBE, (int)SHAPE_MIXED);
	const int MaxHardLimit = (ConfigType == SHAPE_HEART) ? PARTICLE_MAX_HEART : PARTICLE_MAX_CUBE;
	const int TargetCount = std::clamp((int)(MapW * MapH / 100000.0f * (g_Config.m_WnklMod3DParticlesDensity / 100.0f)), 15, MaxHardLimit);

	const float Speed = (float)g_Config.m_WnklMod3DParticlesSpeed;
	const float SizeMax = std::max(4.0f, (float)g_Config.m_WnklMod3DParticlesSizeMax);

	if((int)m_vParticles.size() != TargetCount)
	{
		m_vParticles.resize(TargetCount);
		for(int i = 0; i < TargetCount; ++i)
		{
			auto &P = m_vParticles[i];
			P.m_Pos = vec3(
				MapMinX + random_float() * MapW,
				MapMinY + random_float() * MapH,
				random_float(-Depth, Depth));

			const float Ang = random_float(0.0f, 2.0f * pi);
			const float Spd = random_float(0.2f, 1.0f) * Speed;
			P.m_Vel = vec3(std::cos(Ang) * Spd, std::sin(Ang) * Spd, random_float(-0.3f, 0.3f) * Spd);

			P.m_Rot = vec3(random_float(0.0f, 2.0f * pi), random_float(0.0f, 2.0f * pi), random_float(0.0f, 2.0f * pi));
			P.m_RotVel = vec3(random_float(-2.0f, 2.0f), random_float(-2.0f, 2.0f), random_float(-2.0f, 2.0f));

			P.m_Size = random_float(SizeMax * 0.4f, SizeMax);
			P.m_Type = PickType(ConfigType);
			P.m_Color = MakeParticleColor();
		}
	}

	const float PushRadius = 350.0f;
	const float PushStrength = (float)g_Config.m_WnklMod3DParticlesPushStrength;
	const float PushRadiusSq = PushRadius * PushRadius;

	const float CullMargin = 200.0f;
	const float CullMinX = ScreenMinX - CullMargin;
	const float CullMaxX = ScreenMaxX + CullMargin;
	const float CullMinY = ScreenMinY - CullMargin;
	const float CullMaxY = ScreenMaxY + CullMargin;

	for(size_t i = 0; i < m_vParticles.size(); i++)
	{
		auto &Part = m_vParticles[i];

		Part.m_Pos += Part.m_Vel * Delta;
		Part.m_Rot += Part.m_RotVel * Delta;

		if(PushStrength > 0.0f)
		{
			const vec3 Diff = Part.m_Pos - vec3(LocalPos.x, LocalPos.y, 0.0f);
			const float DistSq = dot(Diff, Diff);
			if(DistSq > 0.0001f && DistSq < PushRadiusSq)
			{
				const float Dist = std::sqrt(DistSq);
				const float Factor = 1.0f - Dist / PushRadius;
				const vec3 Dir = Diff / Dist;
				Part.m_Vel += Dir * (PushStrength * Factor) * Delta;
			}
		}

		Part.m_Pos.z = std::clamp(Part.m_Pos.z, -Depth, Depth);

		// Wrap around / bounce off map borders
		if(Part.m_Pos.x < MapMinX)
			Part.m_Pos.x += MapW;
		else if(Part.m_Pos.x > MapMaxX)
			Part.m_Pos.x -= MapW;

		if(Part.m_Pos.y < MapMinY)
			Part.m_Pos.y += MapH;
		else if(Part.m_Pos.y > MapMaxY)
			Part.m_Pos.y -= MapH;
	}

	RenderParticles(CullMinX, CullMaxX, CullMinY, CullMaxY, BaseAlpha);
	m_pClient->Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}

void CWnklMod3DParticles::RenderParticles(float CullMinX, float CullMaxX, float CullMinY, float CullMaxY, float BaseAlpha)
{
	if(m_vParticles.empty() || BaseAlpha <= 0.001f)
		return;

	m_pClient->Graphics()->TextureClear();

	const bool GlowEnabled = g_Config.m_WnklMod3DParticlesGlow != 0;
	const vec3 GlowOffsetVec(-GLOW_OFFSET, -GLOW_OFFSET, 0.0f);
	const vec2 CameraCenter = m_pClient->m_Camera.m_Center;

	auto DrawCube = [&](const SParticle &Part, const vec3 &RenderPos, float RenderSize, float FinalAlpha) {
		m_pClient->Graphics()->SetColor(ColorRGBA(Part.m_Color.r, Part.m_Color.g, Part.m_Color.b, Part.m_Color.a * FinalAlpha));

		const SRotation Rot = MakeRotation(Part.m_Rot);
		std::array<vec2, g_aCubeVertices.size()> aProjected;
		for(size_t i = 0; i < g_aCubeVertices.size(); i++)
		{
			const vec3 Local = g_aCubeVertices[i] * RenderSize;
			aProjected[i] = ProjectPoint(RotateVec3(Local, Rot) + RenderPos, CameraCenter);
		}

		std::array<IGraphics::CLineItem, g_aCubeEdges.size()> aLines;
		for(size_t i = 0; i < g_aCubeEdges.size(); i++)
		{
			const auto &Edge = g_aCubeEdges[i];
			aLines[i] = IGraphics::CLineItem(aProjected[Edge[0]], aProjected[Edge[1]]);
		}
		m_pClient->Graphics()->LinesDraw(aLines.data(), aLines.size());
	};

	auto DrawHeart = [&](const SParticle &Part, const vec3 &RenderPos, float RenderSize, float FinalAlpha) {
		m_pClient->Graphics()->SetColor(ColorRGBA(Part.m_Color.r, Part.m_Color.g, Part.m_Color.b, Part.m_Color.a * FinalAlpha));

		const SRotation Rot = MakeRotation(Part.m_Rot);
		const auto &Verts = HeartVertices();
		const float Scale = RenderSize * HEART_SIZE_SCALE;
		std::array<std::array<vec2, HEART_POINTS>, HEART_LAYERS> aProjected;
		for(int L = 0; L < HEART_LAYERS; L++)
		{
			const float LayerT = L == 0 ? -1.0f : 1.0f;
			const float Z = LayerT * (RenderSize * HEART_THICKNESS);
			const float LayerScale = 1.0f - std::abs(LayerT) * 0.06f;
			for(int i = 0; i < HEART_POINTS; i++)
			{
				const vec3 Local = vec3(Verts[i].x * Scale * LayerScale, Verts[i].y * Scale * LayerScale, Z);
				aProjected[L][i] = ProjectPoint(RotateVec3(Local, Rot) + RenderPos, CameraCenter);
			}
		}

		std::array<IGraphics::CLineItem, HEART_POINTS * 3> aLines;
		size_t LineCount = 0;
		for(int L = 0; L < HEART_LAYERS; L++)
		{
			for(int i = 0; i < HEART_POINTS; i++)
			{
				const int Next = (i + 1) % HEART_POINTS;
				aLines[LineCount++] = IGraphics::CLineItem(aProjected[L][i], aProjected[L][Next]);
			}
		}
		for(int i = 0; i < HEART_POINTS; i++)
			aLines[LineCount++] = IGraphics::CLineItem(aProjected[0][i], aProjected[1][i]);
		m_pClient->Graphics()->LinesDraw(aLines.data(), LineCount);
	};

	auto DrawParticle = [&](const SParticle &Part, const vec3 &ExtraOffset, float AlphaMul) {
		if(Part.m_Pos.x < CullMinX || Part.m_Pos.x > CullMaxX || Part.m_Pos.y < CullMinY || Part.m_Pos.y > CullMaxY)
			return;

		const float FinalAlpha = BaseAlpha * AlphaMul;
		if(FinalAlpha <= 0.0f)
			return;

		const vec3 RenderPos = Part.m_Pos + ExtraOffset;
		if(Part.m_Type == SHAPE_CUBE)
			DrawCube(Part, RenderPos, Part.m_Size, FinalAlpha);
		else
			DrawHeart(Part, RenderPos, Part.m_Size, FinalAlpha);
	};

	m_pClient->Graphics()->LinesBegin();
	for(const auto &Part : m_vParticles)
	{
		if(GlowEnabled)
			DrawParticle(Part, GlowOffsetVec, GLOW_ALPHA);
		DrawParticle(Part, vec3(0.0f, 0.0f, 0.0f), 1.0f);
	}
	m_pClient->Graphics()->LinesEnd();
	m_pClient->Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
}
