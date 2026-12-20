#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_MOD_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_MOD_H

#include <engine/console.h>
#include <game/client/component.h>

#include "wnkl_3d_particles.h"
#include "wnkl_aura_vfx.h"
#include "wnkl_background.h"
#include "wnkl_chat_bubbles.h"
#include "wnkl_corner_indicator.h"
#include "wnkl_cursor_trail.h"
#include "wnkl_fast_actions.h"
#include "wnkl_flying_name_plates.h"
#include "wnkl_hook_vfx.h"
#include "wnkl_keystrokes.h"
#include "wnkl_visuals.h"
#include "wnkl_weapon_vfx.h"

class CWnklMod : public CComponent
{
public:
	CWnklMod();

	int Sizeof() const override { return sizeof(*this); }
	void OnInit() override;
	void OnReset() override;
	void OnRender() override;
	void OnMessage(int MsgId, void *pRawMsg) override;
	void OnConsoleInit() override;
	void OnShutdown() override;
	void OnStateChange(int NewState, int OldState) override;
	bool OnInput(const IInput::CEvent &Event) override;
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;

	// Falconia VFX & UI sub-modules (used by Falconia Settings menu)
	CWnklModVisuals m_Visuals;
	CWnklModCursorTrail m_CursorTrail;
	CWnklModKeystrokes m_Keystrokes;
	CWnklModChatBubbles m_ChatBubbles;
	CWnklModWeaponVfx m_WeaponVfx;
	CWnklModFastActions m_FastActions;
	CWnklModFlyingNamePlates m_FlyingNamePlates;
	CWnklMod3DParticles m_3DParticles;
	CWnklModHookVfx m_HookVfx;
	CWnklModAuraVfx m_AuraVfx;
	CWnklBackground m_Background;
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_MOD_H
