#include "wnkl_flying_name_plates.h"

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>

void CWnklModFlyingNamePlates::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	Reset();
}

void CWnklModFlyingNamePlates::Reset()
{
	for(auto &State : m_aStates)
		State = CState();
}

void CWnklModFlyingNamePlates::Update(int ClientId, vec2 Position)
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return;

	auto &FlyingState = m_aStates[ClientId];
	const float Now = m_pClient->Client()->GlobalTime();
	if(FlyingState.m_LastUpdateTime == Now)
		return;

	const vec2 DefaultRenderPos = Position - vec2(0.0f, (float)g_Config.m_ClNamePlatesOffset);
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFlyingNamePlates)
	{
		FlyingState.m_CurrentPos = DefaultRenderPos;
		FlyingState.m_PrevPlayerPos = Position;
		FlyingState.m_Initialized = false;
		FlyingState.m_LastUpdateTime = Now;
		return;
	}

	const float Delta = std::clamp(m_pClient->Client()->RenderFrameTime(), 0.0f, 0.1f);
	const vec2 PlayerDelta = Position - FlyingState.m_PrevPlayerPos;
	const bool ResetState = !FlyingState.m_Initialized || distance(Position, FlyingState.m_PrevPlayerPos) > 256.0f;

	vec2 DragOffset = vec2(0.0f, 0.0f);
	if(!ResetState && Delta > 0.0001f)
	{
		const vec2 PlayerVelocity = PlayerDelta / Delta;
		const float Speed = length(PlayerVelocity);
		if(Speed > 0.001f)
		{
			const float DragScale = std::clamp(Speed / 1200.0f, 0.0f, 1.0f);
			DragOffset = normalize(PlayerVelocity) * ((float)g_Config.m_WnklModFlyingNamePlatesDrag * DragScale);
		}
	}

	const vec2 TargetPos = DefaultRenderPos - vec2(0.0f, (float)g_Config.m_WnklModFlyingNamePlatesLift) - DragOffset;
	if(ResetState)
	{
		FlyingState.m_CurrentPos = TargetPos;
	}
	else
	{
		const float FollowSpeed = 2.5f + (float)g_Config.m_WnklModFlyingNamePlatesFollow * 0.25f;
		FlyingState.m_CurrentPos += (TargetPos - FlyingState.m_CurrentPos) * std::min(Delta * FollowSpeed, 1.0f);

		const vec2 Anchor = Position;
		const vec2 RopeDelta = FlyingState.m_CurrentPos - Anchor;
		const float RopeLen = length(RopeDelta);
		const float MaxRopeLen = std::max(24.0f, (float)g_Config.m_ClNamePlatesOffset + (float)g_Config.m_WnklModFlyingNamePlatesLift + (float)g_Config.m_WnklModFlyingNamePlatesDrag * 1.2f);
		if(RopeLen > MaxRopeLen && RopeLen > 0.001f)
			FlyingState.m_CurrentPos = Anchor + RopeDelta * (MaxRopeLen / RopeLen);
	}

	FlyingState.m_PrevPlayerPos = Position;
	FlyingState.m_Initialized = true;
	FlyingState.m_LastUpdateTime = Now;
}

vec2 CWnklModFlyingNamePlates::GetRenderPos(int ClientId, vec2 Position) const
{
	const vec2 DefaultRenderPos = Position - vec2(0.0f, (float)g_Config.m_ClNamePlatesOffset);
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return DefaultRenderPos;
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFlyingNamePlates)
		return DefaultRenderPos;
	const auto &FlyingState = m_aStates[ClientId];
	if(!FlyingState.m_Initialized)
		return DefaultRenderPos;
	return FlyingState.m_CurrentPos;
}

void CWnklModFlyingNamePlates::RenderRope(int ClientId, vec2 TeePos, ColorRGBA Color)
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return;
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFlyingNamePlates || g_Config.m_WnklModFlyingNamePlatesHideLine)
		return;

	const auto &FlyingState = m_aStates[ClientId];
	if(!FlyingState.m_Initialized)
		return;

	if(distance(TeePos, FlyingState.m_CurrentPos) < 4.0f)
		return;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->LinesBegin();
	m_pClient->Graphics()->SetColor(ColorRGBA(Color.r, Color.g, Color.b, std::clamp(Color.a * 0.65f, 0.0f, 0.85f)));
	const IGraphics::CLineItem Line(TeePos, FlyingState.m_CurrentPos);
	m_pClient->Graphics()->LinesDraw(&Line, 1);
	m_pClient->Graphics()->LinesEnd();
	m_pClient->Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
}
