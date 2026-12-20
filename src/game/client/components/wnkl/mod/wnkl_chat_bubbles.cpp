#include "wnkl_chat_bubbles.h"

#include <base/color.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>

#include <algorithm>

void CWnklModChatBubbles::Init(CGameClient *pGameClient)
{
	m_pClient = pGameClient;
	Reset();
}

void CWnklModChatBubbles::Reset()
{
	for(int i = 0; i < MAX_CLIENTS; i++)
		m_aBubbles[i].clear();
}

void CWnklModChatBubbles::OnMessage(int MsgId, void *pRawMsg)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModChatBubbles || !pRawMsg)
		return;

	if(MsgId == NETMSGTYPE_SV_CHAT)
	{
		const auto *pMsg = (CNetMsg_Sv_Chat *)pRawMsg;
		if(pMsg->m_ClientId < 0 || pMsg->m_ClientId >= MAX_CLIENTS)
			return;

		if(pMsg->m_pMessage && pMsg->m_pMessage[0] != '\0')
		{
			SBubble Bubble;
			str_copy(Bubble.m_aText, pMsg->m_pMessage, sizeof(Bubble.m_aText));
			Bubble.m_CreatedTime = time_get();

			m_aBubbles[pMsg->m_ClientId].push_back(Bubble);
			while(m_aBubbles[pMsg->m_ClientId].size() > 3)
				m_aBubbles[pMsg->m_ClientId].erase(m_aBubbles[pMsg->m_ClientId].begin());
		}
	}
}

void CWnklModChatBubbles::OnRender()
{
	if(!m_pClient || !g_Config.m_WnklExtEnable || !g_Config.m_WnklModChatBubbles)
		return;

	if(m_pClient->Graphics()->ScreenWidth() <= 0 || m_pClient->Graphics()->ScreenHeight() <= 0 || m_pClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	IGraphics *pGraphics = m_pClient->Graphics();
	ITextRender *pTextRender = m_pClient->TextRender();
	const int64_t Now = time_get();
	const int64_t Freq = time_freq();
	const float Duration = (float)g_Config.m_WnklModChatBubbleDuration;

	float aScreenPrev[4];
	pGraphics->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const vec2 Center = m_pClient->m_Camera.m_Center;
	const float CamZoom = m_pClient->m_Camera.m_Zoom;
	float aWorld[4];
	pGraphics->MapScreenToWorld(Center.x, Center.y, 100.0f, 100.0f, 100.0f, 0, 0, pGraphics->ScreenAspect(), CamZoom, aWorld);
	pGraphics->MapScreen(aWorld[0], aWorld[1], aWorld[2], aWorld[3]);

	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(m_aBubbles[i].empty())
			continue;

		// Clean up expired bubbles
		m_aBubbles[i].erase(std::remove_if(m_aBubbles[i].begin(), m_aBubbles[i].end(), [Now, Freq, Duration](const SBubble &B) {
			const float Age = (float)(Now - B.m_CreatedTime) / (float)Freq;
			return Age >= Duration;
		}), m_aBubbles[i].end());

		if(m_aBubbles[i].empty())
			continue;

		if(!m_pClient->m_Snap.m_aCharacters[i].m_Active)
			continue;

		const vec2 PlayerPos = m_pClient->m_aClients[i].m_RenderPos;
		float BaseY = PlayerPos.y - 48.0f;

		const float FontSize = (float)g_Config.m_WnklModChatBubbleSize;
		for(int b = (int)m_aBubbles[i].size() - 1; b >= 0; --b)
		{
			const SBubble &Bubble = m_aBubbles[i][b];
			const float Age = (float)(Now - Bubble.m_CreatedTime) / (float)Freq;
			float Alpha = 1.0f;
			if(Age > Duration - 1.0f)
				Alpha = std::clamp(Duration - Age, 0.0f, 1.0f);

			const float TextW = pTextRender->TextWidth(FontSize, Bubble.m_aText, -1, -1.0f);
			const float PadX = 6.0f;
			const float PadY = 3.0f;
			const float BoxW = TextW + PadX * 2.0f;
			const float BoxH = FontSize + PadY * 2.0f;
			const float BoxX = PlayerPos.x - BoxW * 0.5f;
			const float BoxY = BaseY - BoxH;

			// Background bubble
			pGraphics->DrawRect(BoxX, BoxY, BoxW, BoxH, ColorRGBA(0.0f, 0.0f, 0.0f, 0.65f * Alpha), IGraphics::CORNER_ALL, 4.0f);

			// Text
			pTextRender->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, Alpha));
			pTextRender->Text(BoxX + PadX, BoxY + PadY, FontSize, Bubble.m_aText);
			pTextRender->TextColor(pTextRender->DefaultTextColor());

			BaseY -= BoxH + 2.0f;
		}
	}

	pGraphics->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}
