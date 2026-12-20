#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CURSOR_TRAIL_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CURSOR_TRAIL_H

#include <base/vmath.h>
#include <vector>

class CGameClient;

class CWnklModCursorTrail
{
public:
	struct SCursorTrailPoint
	{
		vec2 m_Pos;
		float m_Age;
	};

	void Init(CGameClient *pGameClient);
	void Reset();
	void Render(vec2 TrailTargetPos, float Scale, float Alpha, int CurWeapon, int HudQuadContainerIndex, const int *pCursorOffsets);

private:
	CGameClient *m_pClient = nullptr;
	std::vector<SCursorTrailPoint> m_vPoints;
	float m_SampleTime = 0.0f;
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_CURSOR_TRAIL_H
