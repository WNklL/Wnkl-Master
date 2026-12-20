#include "wnkl_corner_indicator.h"

#include <base/color.h>
#include <base/math.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <generated/protocol.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>

#include <algorithm>

namespace
{
bool IsFrozen(const CGameClient::CClientData &Client, int CurTick)
{
	return Client.m_DeepFrozen || Client.m_LiveFrozen || (Client.m_FreezeEnd != 0 && Client.m_FreezeEnd > CurTick);
}

bool RenderLivePlayerIcon(CGameClient *pGameClient, int ClientId, vec2 Pos, float Size, float Alpha, const CTeeRenderInfo *pRenderInfoOverride)
{
	if(!in_range(ClientId, MAX_CLIENTS - 1) || !pGameClient->m_Snap.m_apPlayerInfos[ClientId] || !pGameClient->m_Snap.m_aCharacters[ClientId].m_Active)
		return false;

	CTeeRenderInfo RenderInfo = pRenderInfoOverride ? *pRenderInfoOverride : pGameClient->m_aClients[ClientId].m_RenderInfo;
	RenderInfo.m_Size = Size;
	const CNetObj_Character &Player = pGameClient->m_aClients[ClientId].m_RenderCur;
	const CNetObj_Character &Prev = pGameClient->m_aClients[ClientId].m_RenderPrev;
	const float Intra = pGameClient->m_aClients[ClientId].m_IsPredicted ? pGameClient->Client()->PredIntraGameTick(g_Config.m_ClDummy) : pGameClient->Client()->IntraGameTick(g_Config.m_ClDummy);
	const float Angle = pGameClient->m_Players.GetPlayerTargetAngle(&Prev, &Player, ClientId, Intra);
	RenderInfo.m_GotAirJump = !(Player.m_Jumped & 2);
	RenderInfo.m_FeetFlipped = false;
	pGameClient->RenderTools()->RenderTee(CAnimState::GetIdle(), &RenderInfo, Player.m_Emote, direction(Angle), Pos, Alpha);
	return true;
}
}

void CWnklModCornerIndicator::Render(CGameClient *pGameClient)
{
	if(!pGameClient || !g_Config.m_WnklExtEnable || !g_Config.m_WnklModCornerIndicator)
		return;

	if(pGameClient->Graphics()->ScreenWidth() <= 0 || pGameClient->Graphics()->ScreenHeight() <= 0 || pGameClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	const int LocalId = pGameClient->m_Snap.m_LocalClientId;
	if(LocalId < 0 || pGameClient->m_Snap.m_SpecInfo.m_Active || !pGameClient->m_Snap.m_aCharacters[LocalId].m_Active)
		return;

	const int LocalTeam = pGameClient->m_Teams.Team(LocalId);
	if(LocalTeam >= TEAM_SUPER || (g_Config.m_WnklModCornerIndicatorOnlyInTeam && LocalTeam <= TEAM_FLOCK))
		return;

	const int CurTick = pGameClient->Client()->GameTick(g_Config.m_ClDummy);
	const bool LocalAlive = !IsFrozen(pGameClient->m_aClients[LocalId], CurTick);

	struct SIndicatorEntry
	{
		int m_ClientId;
		vec2 m_Pos;
		bool m_Frozen;
	};
	SIndicatorEntry aIndicators[MAX_CLIENTS];
	int Num = 0;
	bool AnyOtherAlive = false;
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == LocalId || !pGameClient->m_Snap.m_apPlayerInfos[i] || pGameClient->m_Teams.Team(i) != LocalTeam)
			continue;
		if(!pGameClient->m_Snap.m_aCharacters[i].m_Active)
			continue;

		SIndicatorEntry Entry;
		Entry.m_ClientId = i;
		Entry.m_Pos = pGameClient->m_aClients[i].m_RenderPos;
		Entry.m_Frozen = IsFrozen(pGameClient->m_aClients[i], CurTick);
		if(!Entry.m_Frozen)
			AnyOtherAlive = true;
		aIndicators[Num++] = Entry;
	}
	if(Num == 0)
		return;

	const bool LastManStanding = LocalAlive && !AnyOtherAlive;
	IGraphics *pGraphics = pGameClient->Graphics();
	float aScreenPrev[4];
	pGraphics->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const vec2 Center = pGameClient->m_Camera.m_Center;
	const float CamZoom = pGameClient->m_Camera.m_Zoom;
	float aWorld[4];
	pGraphics->MapScreenToWorld(Center.x, Center.y, 100.0f, 100.0f, 100.0f, 0, 0, pGraphics->ScreenAspect(), CamZoom, aWorld);
	pGraphics->MapScreen(aWorld[0], aWorld[1], aWorld[2], aWorld[3]);

	const float ScreenL = aWorld[0];
	const float ScreenT = aWorld[1];
	const float ScreenR = aWorld[2];
	const float ScreenB = aWorld[3];
	const float ScreenCx = (ScreenL + ScreenR) * 0.5f;
	const float ScreenCy = (ScreenT + ScreenB) * 0.5f;
	const float ScreenHalfW = (ScreenR - ScreenL) * 0.5f;
	const float ScreenHalfH = (ScreenB - ScreenT) * 0.5f;
	const float SizeAlive = (float)g_Config.m_WnklModCornerIndicatorSizeAlive * CamZoom;
	const float SizeFrozen = (float)g_Config.m_WnklModCornerIndicatorSizeFrozen * CamZoom;
	const float SizeLastTeammate = (float)g_Config.m_WnklModCornerIndicatorLastTeammateSize * CamZoom;
	const float Margin = std::max(SizeAlive, std::max(SizeFrozen, SizeLastTeammate)) * 0.55f;
	const float MaxX = ScreenHalfW - Margin;
	const float MaxY = ScreenHalfH - Margin;
	if(MaxX <= 1.0f || MaxY <= 1.0f)
	{
		pGraphics->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
		return;
	}

	for(int i = 0; i < Num; i++)
	{
		const vec2 PlayerPos = aIndicators[i].m_Pos;
		if(PlayerPos.x > ScreenL + Margin && PlayerPos.x < ScreenR - Margin && PlayerPos.y > ScreenT + Margin && PlayerPos.y < ScreenB - Margin)
			continue;

		const vec2 Delta = PlayerPos - vec2(ScreenCx, ScreenCy);
		if(Delta.x == 0.0f && Delta.y == 0.0f)
			continue;

		const vec2 Dir = normalize(Delta);
		const float Tx = Dir.x == 0.0f ? 1e30f : MaxX / absolute(Dir.x);
		const float Ty = Dir.y == 0.0f ? 1e30f : MaxY / absolute(Dir.y);
		const float DistanceToEdge = std::min(Tx, Ty);
		const float IconX = ScreenCx + Dir.x * DistanceToEdge;
		const float IconY = ScreenCy + Dir.y * DistanceToEdge;

		float IconSize;
		if(!aIndicators[i].m_Frozen)
		{
			if(!g_Config.m_WnklModCornerIndicatorShowAlive)
				continue;
			IconSize = SizeAlive;
		}
		else if(LastManStanding)
		{
			if(!g_Config.m_WnklModCornerIndicatorIndicateLastTeammate)
				continue;
			IconSize = SizeLastTeammate;
		}
		else
		{
			if(!g_Config.m_WnklModCornerIndicatorShowFrozen)
				continue;
			IconSize = SizeFrozen;
		}

		const int ClientId = aIndicators[i].m_ClientId;
		CTeeRenderInfo TeeInfo = pGameClient->m_aClients[ClientId].m_RenderInfo;
		TeeInfo.m_Size = IconSize;
		if(aIndicators[i].m_Frozen)
			TeeInfo.m_TeeRenderFlags |= TEE_NO_WEAPON;

		const CAnimState *pIdleState = CAnimState::GetIdle();
		vec2 OffsetToMid;
		CRenderTools::GetRenderTeeOffsetToRenderedTee(pIdleState, &TeeInfo, OffsetToMid);
		const vec2 Pos(IconX, IconY + OffsetToMid.y);
		if(!RenderLivePlayerIcon(pGameClient, ClientId, Pos, IconSize, 0.95f, &TeeInfo))
			pGameClient->RenderTools()->RenderTee(pIdleState, &TeeInfo, aIndicators[i].m_Frozen ? EMOTE_PAIN : EMOTE_NORMAL, -Dir, Pos, 0.95f);
	}
	pGraphics->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}
