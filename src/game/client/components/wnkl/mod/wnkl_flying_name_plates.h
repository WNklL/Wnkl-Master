#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FLYING_NAME_PLATES_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FLYING_NAME_PLATES_H

#include <base/color.h>
#include <base/vmath.h>
#include <engine/shared/protocol.h>

#include <array>

class CGameClient;

class CWnklModFlyingNamePlates
{
public:
	void Init(CGameClient *pClient);
	void Reset();

	void Update(int ClientId, vec2 Position);
	vec2 GetRenderPos(int ClientId, vec2 Position) const;
	void RenderRope(int ClientId, vec2 TeePos, ColorRGBA Color);

private:
	struct CState
	{
		bool m_Initialized = false;
		vec2 m_CurrentPos = vec2(0.0f, 0.0f);
		vec2 m_PrevPlayerPos = vec2(0.0f, 0.0f);
		float m_LastUpdateTime = -1.0f;
	};

	CGameClient *m_pClient = nullptr;
	std::array<CState, MAX_CLIENTS> m_aStates{};
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FLYING_NAME_PLATES_H
