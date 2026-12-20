#include "wnkl_mod.h"

#include <engine/console.h>
#include <engine/shared/config.h>
#include <game/client/gameclient.h>

CWnklMod::CWnklMod() = default;

void CWnklMod::OnInit()
{
	m_Visuals.Init(GameClient());
	m_CursorTrail.Init(GameClient());
	m_Keystrokes.Init(GameClient());
	m_ChatBubbles.Init(GameClient());
	m_WeaponVfx.Init(GameClient());
	m_FastActions.Init(GameClient());
	m_FlyingNamePlates.Init(GameClient());
	m_3DParticles.Init(GameClient());
	m_HookVfx.Init(GameClient());
	m_AuraVfx.Init(GameClient());
	m_Background.Init(GameClient());
}

void CWnklMod::OnShutdown()
{
	m_Background.Shutdown();
}

void CWnklMod::OnReset()
{
	m_Visuals.Reset();
	m_CursorTrail.Reset();
	m_Keystrokes.Reset();
	m_ChatBubbles.Reset();
	m_WeaponVfx.Reset();
	m_FastActions.Reset();
	m_FlyingNamePlates.Reset();
	m_3DParticles.Reset();
	m_HookVfx.Reset();
	m_AuraVfx.Reset();
}

void CWnklMod::OnRender()
{
	if(!Graphics()->WindowActive())
		return;

	float aScreenPrev[4];
	Graphics()->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);

	if(g_Config.m_WnklExtEnable)
	{
		m_3DParticles.OnRender();
		m_HookVfx.OnRender();
		m_AuraVfx.OnRender();
		m_ChatBubbles.OnRender();
		m_FastActions.OnRender();
		CWnklModCornerIndicator::Render(GameClient());
	}

	if(g_Config.m_WnklModKeystrokes)
	{
		m_Keystrokes.OnRender();
	}

	// Render Keystrokes HUD Editor overlay when active
	m_Visuals.OnRender();

	Graphics()->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}

void CWnklMod::OnMessage(int MsgId, void *pRawMsg)
{
	if(g_Config.m_WnklExtEnable)
	{
		m_ChatBubbles.OnMessage(MsgId, pRawMsg);
	}
}

void CWnklMod::OnStateChange(int NewState, int OldState)
{
	if(NewState != IClient::STATE_ONLINE && NewState != IClient::STATE_DEMOPLAYBACK)
	{
		m_Visuals.DeactivateHudEditor();
	}
}

bool CWnklMod::OnInput(const IInput::CEvent &Event)
{
	if(!Graphics()->WindowActive())
		return false;

	if(m_Visuals.IsHudEditorActive() && m_Visuals.OnInput(Event))
		return true;

	if(g_Config.m_WnklExtEnable && m_FastActions.OnInput(Event))
		return true;

	return false;
}

bool CWnklMod::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!Graphics()->WindowActive())
		return false;

	if(m_Visuals.IsHudEditorActive())
		return m_Visuals.OnCursorMove(x, y, CursorType);

	return false;
}

void CWnklMod::OnConsoleInit()
{
	m_FastActions.OnConsoleInit(Console());
}
