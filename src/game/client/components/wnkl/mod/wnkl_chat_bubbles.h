#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CHAT_BUBBLES_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CHAT_BUBBLES_H

#include <base/vmath.h>
#include <engine/shared/protocol.h>
#include <generated/protocol.h>
#include <vector>

class CGameClient;

class CWnklModChatBubbles
{
public:
	struct SBubble
	{
		char m_aText[256];
		int64_t m_CreatedTime;
	};

	void Init(CGameClient *pGameClient);
	void Reset();
	void OnMessage(int MsgId, void *pRawMsg);
	void OnRender();

private:
	CGameClient *m_pClient = nullptr;
	std::vector<SBubble> m_aBubbles[MAX_CLIENTS];
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CHAT_BUBBLES_H
