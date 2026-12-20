#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_HOOK_VFX_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_HOOK_VFX_H

#include <base/color.h>
#include <base/vmath.h>

class CGameClient;

class CWnklModHookVfx
{
public:
	enum EMode
	{
		MODE_STANDARD = 0,
		MODE_RAINBOW = 1,
		MODE_FIRE = 2,
		MODE_LIGHTNING = 3,
		MODE_COSMIC = 4,
		NUM_MODES
	};

	void Init(CGameClient *pClient);
	void Reset();
	void OnRender();

	bool RenderCustomHook(vec2 Pos, vec2 HookPos, vec2 Dir, float Distance, int ClientId, float Alpha);

private:
	struct CSpark
	{
		vec2 m_Pos;
		vec2 m_Vel;
		float m_Life;
		float m_MaxLife;
		float m_Size;
		ColorRGBA m_Color;
	};

	static constexpr int MAX_SPARKS = 128;
	CSpark m_aSparks[MAX_SPARKS]{};
	CGameClient *m_pClient = nullptr;

	void AddSpark(vec2 Pos, vec2 Vel, float Size, float Life, ColorRGBA Color);
	void RenderSparks();
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_HOOK_VFX_H
