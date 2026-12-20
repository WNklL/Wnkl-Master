#include "wnkl_cursor_trail.h"

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>

#include <algorithm>

void CWnklModCursorTrail::Init(CGameClient *pGameClient)
{
	m_pClient = pGameClient;
	Reset();
}

void CWnklModCursorTrail::Reset()
{
	m_vPoints.clear();
	m_SampleTime = 0.0f;
}

void CWnklModCursorTrail::Render(vec2 TrailTargetPos, float Scale, float Alpha, int CurWeapon, int HudQuadContainerIndex, const int *pCursorOffsets)
{
	if(!m_pClient || !g_Config.m_WnklExtEnable || !g_Config.m_WnklModCursorTrail)
	{
		m_vPoints.clear();
		m_SampleTime = 0.0f;
		return;
	}

	IGraphics *pGraphics = m_pClient->Graphics();
	const float Dt = m_pClient->Client()->RenderFrameTime();
	const float TrailSize = Scale * (g_Config.m_WnklModCursorTrailSize / 100.0f);
	constexpr float Lifetime = 0.25f;

	for(SCursorTrailPoint &Point : m_vPoints)
		Point.m_Age += Dt;

	m_vPoints.erase(std::remove_if(m_vPoints.begin(), m_vPoints.end(), [](const SCursorTrailPoint &Point) {
		return Point.m_Age >= Lifetime;
	}), m_vPoints.end());

	m_SampleTime += Dt;
	constexpr float SampleInterval = 1.0f / 120.0f;
	if(m_SampleTime >= SampleInterval && (m_vPoints.empty() || m_vPoints.front().m_Pos != TrailTargetPos))
	{
		m_vPoints.insert(m_vPoints.begin(), {TrailTargetPos, 0.0f});
		m_SampleTime = 0.0f;
	}

	while((int)m_vPoints.size() > g_Config.m_WnklModCursorTrailFrames)
		m_vPoints.pop_back();

	const float TrailAlphaMultiplier = g_Config.m_WnklModCursorTrailOpacity / 100.0f;
	for(int i = (int)m_vPoints.size() - 1; i >= 0; --i)
	{
		const SCursorTrailPoint &Point = m_vPoints[i];
		const float TrailAlpha = Alpha * TrailAlphaMultiplier * (1.0f - Point.m_Age / Lifetime);
		if(TrailAlpha <= 0.01f)
			continue;

		pGraphics->SetColor(1.0f, 1.0f, 1.0f, TrailAlpha);
		pGraphics->TextureSet(m_pClient->m_GameSkin.m_aSpriteWeaponCursors[CurWeapon]);
		pGraphics->RenderQuadContainerAsSprite(HudQuadContainerIndex, pCursorOffsets[CurWeapon], Point.m_Pos.x, Point.m_Pos.y, TrailSize, TrailSize);
	}
}
