/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "controls.h"

#include <base/math.h>
#include <base/time.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/shared/config.h>

#include <generated/protocol.h>

#include <game/client/components/camera.h>
#include <game/client/components/chat.h>
#include <game/client/components/menus.h>
#include <game/client/components/scoreboard.h>
#include <game/client/components/wnkl/ext/inputs.h>
#include <game/client/components/wnkl/ext/snap_tap.h>
#include <game/client/components/wnkl/ext/cloud_input.h>
#include <game/client/gameclient.h>
#include <game/collision.h>

namespace
{
void NormalizeWnklAutoSwitchWeapons(int &First, int &Second)
{
	First = maximum<int>(WEAPON_HAMMER, minimum<int>(WEAPON_LASER, First));
	Second = maximum<int>(WEAPON_HAMMER, minimum<int>(WEAPON_LASER, Second));
	if(First == Second)
		Second = First == WEAPON_LASER ? WEAPON_HAMMER : First + 1;
}
}

int CControls::GetScaleMouseDistanceTarget()
{
	return 1000;
}

void CControls::ApplyScaleMouseDistance(vec2 &Pos)
{
	const int MaxDistance = g_Config.m_ClDyncam ? g_Config.m_ClDyncamMaxDistance : g_Config.m_ClMouseMaxDistance;
	const int ScaleTarget = GetScaleMouseDistanceTarget();
	if(MaxDistance > 5 && MaxDistance < ScaleTarget) // Don't scale if angle bind or reduces precision
		Pos *= (float)ScaleTarget / (float)MaxDistance;
}

CControls::CControls()
{
	mem_zero(&m_aLastData, sizeof(m_aLastData));
	mem_zero(&m_aInputHook, sizeof(m_aInputHook));
	mem_zero(&m_aInputFire, sizeof(m_aInputFire));
	mem_zero(&m_aInputFireTapped, sizeof(m_aInputFireTapped));
	mem_zero(&m_aFastInput, sizeof(m_aFastInput));
	mem_zero(&m_SaikoFastInput, sizeof(m_SaikoFastInput));
	std::fill(std::begin(m_aMousePos), std::end(m_aMousePos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aUserMousePos), std::end(m_aUserMousePos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMousePosOnAction), std::end(m_aMousePosOnAction), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aTargetPos), std::end(m_aTargetPos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMouseInputType), std::end(m_aMouseInputType), EMouseInputType::ABSOLUTE);
	std::fill(std::begin(m_aAutoSwitchUseFirst), std::end(m_aAutoSwitchUseFirst), true);
}

void CControls::OnReset()
{
	for(int d = 0; d < NUM_DUMMIES; d++)
		ResetInput(d);

	for(int &AmmoCount : m_aAmmoCount)
		AmmoCount = 0;

	mem_zero(&m_aFastInput, sizeof(m_aFastInput));
	mem_zero(&m_SaikoFastInput, sizeof(m_SaikoFastInput));
	std::fill(std::begin(m_aAutoSwitchUseFirst), std::end(m_aAutoSwitchUseFirst), true);
	m_AutoSwitchBindHeld = false;
	m_OldClDummyCopyMoves = 0;
	m_LastSendTime = 0;
}

void CControls::ResetInput(int Dummy)
{
	GameClient()->m_SnapTap.Reset(Dummy);
	m_aLastData[Dummy].m_Direction = 0;
	// simulate releasing the fire button
	if((m_aLastData[Dummy].m_Fire & 1) != 0)
		m_aLastData[Dummy].m_Fire++;
	m_aLastData[Dummy].m_Fire &= INPUT_STATE_MASK;
	m_aLastData[Dummy].m_Jump = 0;
	m_aLastData[Dummy].m_Hook = 0;
	m_aInputData[Dummy] = m_aLastData[Dummy];

	m_aInputDirectionLeft[Dummy] = 0;
	m_aInputDirectionRight[Dummy] = 0;
	m_aInputHook[Dummy] = 0;
	m_aInputFire[Dummy] = 0;
	m_aInputFireTapped[Dummy] = false;
}

void CControls::ResetDirection(int Dummy)
{
	GameClient()->m_SnapTap.Reset(Dummy);
	m_aInputDirectionLeft[Dummy] = 0;
	m_aInputDirectionRight[Dummy] = 0;
	m_aInputData[Dummy].m_Direction = 0;
	m_aLastData[Dummy].m_Direction = 0;
}

void CControls::OnPlayerDeath()
{
	for(int &AmmoCount : m_aAmmoCount)
		AmmoCount = 0;
}

struct CInputState
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
};

void CControls::ConKeyInputState(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if(pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active)
		return;

	const int Dummy = g_Config.m_ClDummy;
	if(Dummy < 0 || Dummy >= NUM_DUMMIES)
		return;
	int *pVariable = pState->m_apVariables[Dummy];
	if(!pVariable)
		return;

	const int Value = pResult->GetInteger(0);

	if(g_Config.m_WnklInputDebounce > 0)
	{
		static struct {
			const void *m_pVar;
			int m_LastVal;
			int64_t m_LastTime;
		} s_DebounceStates[32] = {};

		const void *pVar = pVariable;
		const int64_t Now = time_get();
		const int64_t Window = (time_freq() * (int64_t)g_Config.m_WnklInputDebounce) / 1000;

		for(auto &Entry : s_DebounceStates)
		{
			if(Entry.m_pVar == pVar)
			{
				if(*pVariable == Value)
					return;
				// Never drop a release event (Value == 0) to prevent keys from getting stuck!
				if(Value != 0 && (Now - Entry.m_LastTime < Window))
					return;
				Entry.m_LastVal = Value;
				Entry.m_LastTime = Now;
				break;
			}
			else if(Entry.m_pVar == nullptr)
			{
				Entry.m_pVar = pVar;
				Entry.m_LastVal = Value;
				Entry.m_LastTime = Now;
				break;
			}
		}
	}

	*pVariable = Value;

	if(pVariable == &pState->m_pControls->m_aInputHook[Dummy] ||
	   pVariable == &pState->m_pControls->m_aInputData[Dummy].m_Hook)
	{
		pState->m_pControls->m_aInputHook[Dummy] = Value;
		pState->m_pControls->m_aInputData[Dummy].m_Hook = Value;
	}
}

void CControls::ConKeyInputCounter(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if((pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active) || pState->m_pControls->GameClient()->m_Spectator.IsActive())
		return;

	const int Dummy = g_Config.m_ClDummy;
	if(Dummy < 0 || Dummy >= NUM_DUMMIES)
		return;
	int *pVariable = pState->m_apVariables[Dummy];
	if(!pVariable)
		return;

	if(pVariable == &pState->m_pControls->m_aInputData[Dummy].m_Fire)
	{
		const int Value = pResult->GetInteger(0);
		const bool WasHeld = pState->m_pControls->m_aInputFire[Dummy] != 0;
		pState->m_pControls->m_aInputFire[Dummy] = Value != 0 ? 1 : 0;
		if(Value != 0 && !WasHeld)
		{
			pState->m_pControls->m_aInputFireTapped[Dummy] = true;
			if((*pVariable & 1) != 0)
			{
				// A bot left m_Fire odd without a physical press; advance by 2 so this click still emits a press edge.
				*pVariable = (*pVariable + 2) & INPUT_STATE_MASK;
			}
		}
	}

	if(pResult->GetInteger(0) == 0)
	{
		if((*pVariable & 1) != 0)
		{
			(*pVariable)++;
			*pVariable &= INPUT_STATE_MASK;
		}
	}
	else
	{
		if(((*pVariable) & 1) != 1)
			(*pVariable)++;
		*pVariable &= INPUT_STATE_MASK;
	}
}

struct CInputSet
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
	int m_Value;
};

void CControls::ConKeyInputSet(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	const int Dummy = g_Config.m_ClDummy;
	if(Dummy < 0 || Dummy >= NUM_DUMMIES || !pSet->m_apVariables[Dummy])
		return;
	if(pResult->GetInteger(0))
	{
		*pSet->m_apVariables[Dummy] = pSet->m_Value;
	}
}

void CControls::ConKeyInputNextPrevWeapon(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	const int Dummy = g_Config.m_ClDummy;
	if(Dummy < 0 || Dummy >= NUM_DUMMIES || !pSet->m_apVariables[Dummy])
		return;
	ConKeyInputCounter(pResult, pSet);
	pSet->m_pControls->m_aInputData[Dummy].m_WantedWeapon = 0;
}

void CControls::ConKeyInputAutoSwitchWeapon(IConsole::IResult *pResult, void *pUserData)
{
	CControls *pControls = (CControls *)pUserData;
	if(!pResult->GetInteger(0))
	{
		pControls->m_AutoSwitchBindHeld = false;
		return;
	}

	if(pControls->m_AutoSwitchBindHeld)
		return;
	pControls->m_AutoSwitchBindHeld = true;

	int FirstWeapon = g_Config.m_WnklAutoSwitchFirstWeapon;
	int SecondWeapon = g_Config.m_WnklAutoSwitchSecondWeapon;
	NormalizeWnklAutoSwitchWeapons(FirstWeapon, SecondWeapon);
	g_Config.m_WnklAutoSwitchFirstWeapon = FirstWeapon;
	g_Config.m_WnklAutoSwitchSecondWeapon = SecondWeapon;

	const int Dummy = g_Config.m_ClDummy;
	if(Dummy < 0 || Dummy >= NUM_DUMMIES)
		return;
	const int Weapon = pControls->m_aAutoSwitchUseFirst[Dummy] ? FirstWeapon : SecondWeapon;
	pControls->m_aInputData[Dummy].m_WantedWeapon = Weapon + 1;
	pControls->m_aAutoSwitchUseFirst[Dummy] = !pControls->m_aAutoSwitchUseFirst[Dummy];
}

void CControls::OnConsoleInit()
{
	// game commands
	{
		static CInputState s_State = {this, {&m_aInputDirectionLeft[0], &m_aInputDirectionLeft[1]}};
		Console()->Register("+left", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move left");
	}
	{
		static CInputState s_State = {this, {&m_aInputDirectionRight[0], &m_aInputDirectionRight[1]}};
		Console()->Register("+right", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move right");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Jump, &m_aInputData[1].m_Jump}};
		Console()->Register("+jump", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Jump");
	}
	{
		static CInputState s_State = {this, {&m_aInputHook[0], &m_aInputHook[1]}};
		Console()->Register("+hook", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Hook");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Fire, &m_aInputData[1].m_Fire}};
		Console()->Register("+fire", "", CFGFLAG_CLIENT, ConKeyInputCounter, &s_State, "Fire");
	}
	{
		static CInputState s_State = {this, {&m_aShowHookColl[0], &m_aShowHookColl[1]}};
		Console()->Register("+showhookcoll", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Show Hook Collision");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 1};
		Console()->Register("+weapon1", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to hammer");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 2};
		Console()->Register("+weapon2", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to gun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 3};
		Console()->Register("+weapon3", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to shotgun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 4};
		Console()->Register("+weapon4", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to grenade");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 5};
		Console()->Register("+weapon5", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to laser");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_NextWeapon, &m_aInputData[1].m_NextWeapon}, 0};
		Console()->Register("+nextweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to next weapon");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_PrevWeapon, &m_aInputData[1].m_PrevWeapon}, 0};
		Console()->Register("+prevweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to previous weapon");
	}
	Console()->Register("+wnkl_auto_switch_weapon", "", CFGFLAG_CLIENT, ConKeyInputAutoSwitchWeapon, this, "Alternate between the configured WNKL auto switch weapons");
}

void CControls::OnMessage(int Msg, void *pRawMsg)
{
	if(Msg == NETMSGTYPE_SV_WEAPONPICKUP)
	{
		CNetMsg_Sv_WeaponPickup *pMsg = (CNetMsg_Sv_WeaponPickup *)pRawMsg;
		if(g_Config.m_ClAutoswitchWeapons)
			m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = pMsg->m_Weapon + 1;
		// We don't really know ammo count, until we'll switch to that weapon, but any non-zero count will suffice here
		m_aAmmoCount[maximum(0, pMsg->m_Weapon % NUM_WEAPONS)] = 10;
	}
}

int CControls::SnapInput(int *pData)
{
	// update player state
	if(GameClient()->m_Chat.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_CHATTING;
	else if(GameClient()->m_Menus.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_IN_MENU;
	else
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_PLAYING;

	if(GameClient()->m_Scoreboard.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SCOREBOARD;

	if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Controls.m_aShowHookColl[g_Config.m_ClDummy])
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_AIM;

	if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Camera.CamType() == CCamera::CAMTYPE_SPEC)
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SPEC_CAM;

	switch(m_aMouseInputType[g_Config.m_ClDummy])
	{
	case CControls::EMouseInputType::AUTOMATED:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE;
		break;
	case CControls::EMouseInputType::ABSOLUTE:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE | PLAYERFLAG_INPUT_MANUAL;
		break;
	case CControls::EMouseInputType::RELATIVE:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_MANUAL;
		break;
	}

	// TClient
	if(g_Config.m_TcHideChatBubbles && Client()->RconAuthed())
		for(auto &InputData : m_aInputData)
			InputData.m_PlayerFlags &= ~PLAYERFLAG_CHATTING;

	bool Send = m_aLastData[g_Config.m_ClDummy].m_PlayerFlags != m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;

	m_aLastData[g_Config.m_ClDummy].m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;

	// we freeze the input if chat, console or menu is activated
	const bool InChat = GameClient()->m_Chat.IsActive();
	const bool InConsole = GameClient()->m_GameConsole.IsActive();
	const bool InMenu = GameClient()->m_Menus.IsActive();
	if(InChat || InConsole || InMenu)
	{
		m_AutoSwitchBindHeld = false;

		const int Active = g_Config.m_ClDummy;
		if(InChat)
		{
			// Chat open: ONLY stop A and D (direction)!
			// If Hook is held, do NOT release hook! If Fire/Laser is active, do NOT release fire!
			ResetDirection(Active);
			m_aInputData[Active].m_Jump = 0;

			// Preserve Hook if physically held
			m_aInputData[Active].m_Hook = m_aInputHook[Active] != 0 ? 1 : 0;
		}
		else if(!GameClient()->m_GameInfo.m_BugDDRaceInput)
		{
			ResetInput(Active);
			m_aInputData[Active].m_Direction = 0;
			m_aInputData[Active].m_Jump = 0;
			m_aInputData[Active].m_Hook = 0;
			if((m_aInputData[Active].m_Fire & 1) != 0)
				m_aInputData[Active].m_Fire++;
			m_aInputFire[Active] = 0;
			m_aInputFireTapped[Active] = false;
		}

		// set the target anyway though so that we can keep seeing our surroundings,
		// even if chat or menu are activated
		vec2 Pos = GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy];
		if(g_Config.m_TcScaleMouseDistance && !GameClient()->m_Snap.m_SpecInfo.m_Active)
		{
			ApplyScaleMouseDistance(Pos);
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)Pos.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)Pos.y;
		}
		else
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)Pos.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)Pos.y;
		}

		if(!m_aInputData[g_Config.m_ClDummy].m_TargetX && !m_aInputData[g_Config.m_ClDummy].m_TargetY)
			m_aInputData[g_Config.m_ClDummy].m_TargetX = 1;

		mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));

		// send once a second just to be sure
		Send = Send || time_get() > m_LastSendTime + time_freq();
	}
	else
	{
		// TClient
		vec2 Pos;
		if(g_Config.m_ClSubTickAiming && m_aMousePosOnAction[g_Config.m_ClDummy] != vec2(0.0f, 0.0f))
		{
			Pos = GameClient()->m_Controls.m_aMousePosOnAction[g_Config.m_ClDummy];
			m_aMousePosOnAction[g_Config.m_ClDummy] = vec2(0.0f, 0.0f);
		}
		else
			Pos = GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy];

		m_FastInputHookAction = false;
		m_FastInputFireAction = false;

		if(g_Config.m_TcScaleMouseDistance && !GameClient()->m_Snap.m_SpecInfo.m_Active)
		{
			ApplyScaleMouseDistance(Pos);
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)Pos.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)Pos.y;
		}
		else
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)Pos.x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)Pos.y;
		}

		if(!m_aInputData[g_Config.m_ClDummy].m_TargetX && !m_aInputData[g_Config.m_ClDummy].m_TargetY)
			m_aInputData[g_Config.m_ClDummy].m_TargetX = 1;

		m_aInputData[g_Config.m_ClDummy].m_Hook = m_aInputHook[g_Config.m_ClDummy] != 0 ? 1 : 0;

		// set direction
		if(g_Config.m_WnklSnapTap)
		{
			m_aInputData[g_Config.m_ClDummy].m_Direction = GameClient()->m_SnapTap.ResolveMovementDirection(
				g_Config.m_ClDummy,
				m_aInputDirectionLeft[g_Config.m_ClDummy] != 0,
				m_aInputDirectionRight[g_Config.m_ClDummy] != 0,
				true);
		}
		else
		{
			m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
			if(m_aInputDirectionLeft[g_Config.m_ClDummy] && !m_aInputDirectionRight[g_Config.m_ClDummy])
				m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
			if(!m_aInputDirectionLeft[g_Config.m_ClDummy] && m_aInputDirectionRight[g_Config.m_ClDummy])
				m_aInputData[g_Config.m_ClDummy].m_Direction = 1;
		}

		// dummy copy moves
		if(g_Config.m_ClDummyCopyMoves)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;

			// Don't copy any input to dummy when spectating others
			if(!GameClient()->m_Snap.m_SpecInfo.m_Active || GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
			{
				m_aMousePos[!g_Config.m_ClDummy] = m_aMousePos[g_Config.m_ClDummy];
				m_aUserMousePos[!g_Config.m_ClDummy] = m_aUserMousePos[g_Config.m_ClDummy];

				pDummyInput->m_Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;
				pDummyInput->m_Hook = m_aInputData[g_Config.m_ClDummy].m_Hook;
				pDummyInput->m_Jump = m_aInputData[g_Config.m_ClDummy].m_Jump;
				pDummyInput->m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;
				pDummyInput->m_TargetX = m_aInputData[g_Config.m_ClDummy].m_TargetX;
				pDummyInput->m_TargetY = m_aInputData[g_Config.m_ClDummy].m_TargetY;
				pDummyInput->m_WantedWeapon = m_aInputData[g_Config.m_ClDummy].m_WantedWeapon;

				if(!g_Config.m_ClDummyControl)
					pDummyInput->m_Fire += m_aInputData[g_Config.m_ClDummy].m_Fire - m_aLastData[g_Config.m_ClDummy].m_Fire;

				pDummyInput->m_NextWeapon += m_aInputData[g_Config.m_ClDummy].m_NextWeapon - m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
				pDummyInput->m_PrevWeapon += m_aInputData[g_Config.m_ClDummy].m_PrevWeapon - m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
			}

			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		if(g_Config.m_ClDummyControl)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
			pDummyInput->m_Jump = g_Config.m_ClDummyJump;

			if(g_Config.m_ClDummyFire)
				pDummyInput->m_Fire = g_Config.m_ClDummyFire;
			else if((pDummyInput->m_Fire & 1) != 0)
				pDummyInput->m_Fire++;

			pDummyInput->m_Hook = g_Config.m_ClDummyHook;
			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		// stress testing
		if(g_Config.m_DbgStress)
		{
			float t = Client()->LocalTime();
			mem_zero(&m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));

			m_aInputData[g_Config.m_ClDummy].m_Direction = ((int)t / 2) & 1;
			m_aInputData[g_Config.m_ClDummy].m_Jump = ((int)t);
			m_aInputData[g_Config.m_ClDummy].m_Fire = ((int)(t * 10));
			m_aInputData[g_Config.m_ClDummy].m_Hook = ((int)(t * 2)) & 1;
			m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = ((int)t) % NUM_WEAPONS;
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)(std::sin(t * 3) * 100.0f);
		}

		m_aInputFireTapped[g_Config.m_ClDummy] = false;

		// Keep fast-input buffers synchronized
		m_aFastInput[g_Config.m_ClDummy] = m_aInputData[g_Config.m_ClDummy];
		m_SaikoFastInput = m_aInputData[g_Config.m_ClDummy];

		if(g_Config.m_ClFastRespawn && !GameClient()->m_Snap.m_pLocalCharacter && GameClient()->m_Snap.m_pLocalInfo && GameClient()->m_Snap.m_pLocalInfo->m_Team != TEAM_SPECTATORS)
		{
			m_aInputData[g_Config.m_ClDummy].m_Fire++;
			Send = true;
		}

		// check if we need to send input
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Direction != m_aLastData[g_Config.m_ClDummy].m_Direction;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Jump != m_aLastData[g_Config.m_ClDummy].m_Jump;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Fire != m_aLastData[g_Config.m_ClDummy].m_Fire;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Hook != m_aLastData[g_Config.m_ClDummy].m_Hook;
		Send = Send || ((m_aInputData[g_Config.m_ClDummy].m_Hook != 0 || (m_aInputData[g_Config.m_ClDummy].m_Fire & 1) != 0) &&
			(m_aInputData[g_Config.m_ClDummy].m_TargetX != m_aLastData[g_Config.m_ClDummy].m_TargetX ||
			 m_aInputData[g_Config.m_ClDummy].m_TargetY != m_aLastData[g_Config.m_ClDummy].m_TargetY));
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_WantedWeapon != m_aLastData[g_Config.m_ClDummy].m_WantedWeapon;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_NextWeapon != m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_PrevWeapon != m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
		Send = Send || (g_Config.m_WnklInputs != 0 && CheckNewInput());
		Send = Send || time_get() > m_LastSendTime + time_freq() / 25; // send at least 25 Hz
		Send = Send || (GameClient()->m_Snap.m_pLocalCharacter && GameClient()->m_Snap.m_pLocalCharacter->m_Weapon == WEAPON_NINJA && (m_aInputData[g_Config.m_ClDummy].m_Direction || m_aInputData[g_Config.m_ClDummy].m_Jump || m_aInputData[g_Config.m_ClDummy].m_Hook));
	}

	// copy and return size
	m_aLastData[g_Config.m_ClDummy] = m_aInputData[g_Config.m_ClDummy];

	if(!Send)
		return 0;

	m_LastSendTime = time_get();
	mem_copy(pData, &m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));
	return sizeof(m_aInputData[0]);
}

void CControls::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	if(g_Config.m_ClAutoswitchWeaponsOutOfAmmo && !GameClient()->m_GameInfo.m_UnlimitedAmmo && GameClient()->m_Snap.m_pLocalCharacter)
	{
		// Keep track of ammo count, we know weapon ammo only when we switch to that weapon, this is tracked on server and protocol does not track that
		m_aAmmoCount[maximum(0, GameClient()->m_Snap.m_pLocalCharacter->m_Weapon % NUM_WEAPONS)] = GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount;
		// Autoswitch weapon if we're out of ammo
		if(m_aInputData[g_Config.m_ClDummy].m_Fire % 2 != 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount == 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_HAMMER &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_NINJA)
		{
			int Weapon;
			for(Weapon = WEAPON_LASER; Weapon > WEAPON_GUN; Weapon--)
			{
				if(Weapon == GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
					continue;
				if(m_aAmmoCount[Weapon] > 0)
					break;
			}
			if(Weapon != GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
				m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = Weapon + 1;
		}
	}

	// update target pos
	if(GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		// make sure to compensate for smooth dyncam to ensure the cursor stays still in world space if zoomed
		vec2 DyncamOffsetDelta = GameClient()->m_Camera.m_DyncamTargetCameraOffset - GameClient()->m_Camera.m_aDyncamCurrentCameraOffset[g_Config.m_ClDummy];
		float Zoom = GameClient()->m_Camera.m_Zoom;
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_LocalCharacterPos + m_aMousePos[g_Config.m_ClDummy] - DyncamOffsetDelta + DyncamOffsetDelta / Zoom;
	}
	else if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_UsePosition)
	{
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_Snap.m_SpecInfo.m_Position + m_aMousePos[g_Config.m_ClDummy];
	}
	else
	{
		m_aTargetPos[g_Config.m_ClDummy] = m_aMousePos[g_Config.m_ClDummy];
	}
}

bool CControls::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(GameClient()->m_Snap.m_pGameInfoObj && (GameClient()->m_Snap.m_pGameInfoObj->m_GameStateFlags & GAMESTATEFLAG_PAUSED))
		return false;

	if(CursorType == IInput::CURSOR_JOYSTICK && g_Config.m_InpControllerAbsolute && GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		vec2 AbsoluteDirection;
		if(Input()->GetActiveJoystick()->Absolute(&AbsoluteDirection.x, &AbsoluteDirection.y))
		{
			m_aMousePos[g_Config.m_ClDummy] = AbsoluteDirection * GetMaxMouseDistance();
			m_aUserMousePos[g_Config.m_ClDummy] = m_aMousePos[g_Config.m_ClDummy];
			GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::ABSOLUTE;
		}
		return true;
	}

	float Factor = 1.0f;
	if(g_Config.m_ClDyncam && g_Config.m_ClDyncamMousesens)
	{
		Factor = g_Config.m_ClDyncamMousesens / 100.0f;
	}
	else
	{
		switch(CursorType)
		{
		case IInput::CURSOR_MOUSE:
			Factor = g_Config.m_InpMousesens / 100.0f;
			break;
		case IInput::CURSOR_JOYSTICK:
			Factor = g_Config.m_InpControllerSens / 100.0f;
			break;
		default:
			dbg_assert_failed("CControls::OnCursorMove CursorType %d", (int)CursorType);
		}
	}

	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
		Factor *= GameClient()->m_Camera.m_Zoom;

	const vec2 Delta = vec2(x, y) * Factor;
	m_aMousePos[g_Config.m_ClDummy] += Delta;
	m_aUserMousePos[g_Config.m_ClDummy] += Delta;
	GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::RELATIVE;
	ClampMousePos();
	return true;
}

void CControls::ClampMousePosVec(vec2 &MousePos)
{
	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
	{
		MousePos.x = std::clamp(MousePos.x, -201.0f * 32, (Collision()->GetWidth() + 201.0f) * 32.0f);
		MousePos.y = std::clamp(MousePos.y, -201.0f * 32, (Collision()->GetHeight() + 201.0f) * 32.0f);
	}
	else
	{
		const float MouseMin = GetMinMouseDistance();
		const float MouseMax = GetMaxMouseDistance();

		float MouseDistance = length(MousePos);
		if(MouseDistance < 0.001f)
		{
			MousePos.x = 0.001f;
			MousePos.y = 0;
			MouseDistance = 0.001f;
		}
		if(MouseDistance < MouseMin)
			MousePos = normalize_pre_length(MousePos, MouseDistance) * MouseMin;
		MouseDistance = length(MousePos);
		if(MouseDistance > MouseMax)
			MousePos = normalize_pre_length(MousePos, MouseDistance) * MouseMax;

		if(g_Config.m_TcLimitMouseToScreen)
		{
			float Width, Height;
			Graphics()->CalcScreenParams(Graphics()->ScreenAspect(), 1.0f, &Width, &Height);
			Height /= 2.0f;
			Width /= 2.0f;
			if(g_Config.m_TcLimitMouseToScreen == 2)
				Width = Height;
			MousePos.y = std::clamp(MousePos.y, -Height, Height);
			MousePos.x = std::clamp(MousePos.x, -Width, Width);
		}
	}
}

void CControls::ClampMousePos()
{
	ClampMousePosVec(m_aMousePos[g_Config.m_ClDummy]);
	ClampMousePosVec(m_aUserMousePos[g_Config.m_ClDummy]);
}

float CControls::GetMinMouseDistance() const
{
	return g_Config.m_ClDyncam ? g_Config.m_ClDyncamMinDistance : g_Config.m_ClMouseMinDistance;
}

float CControls::GetMaxMouseDistance() const
{
	float CameraMaxDistance = 200.0f;
	float FollowFactor = (g_Config.m_ClDyncam ? g_Config.m_ClDyncamFollowFactor : g_Config.m_ClMouseFollowfactor) / 100.0f;
	float DeadZone = g_Config.m_ClDyncam ? g_Config.m_ClDyncamDeadzone : g_Config.m_ClMouseDeadzone;
	float MaxDistance = g_Config.m_ClDyncam ? g_Config.m_ClDyncamMaxDistance : g_Config.m_ClMouseMaxDistance;
	return minimum((FollowFactor != 0 ? CameraMaxDistance / FollowFactor + DeadZone : MaxDistance), MaxDistance);
}

bool CControls::CheckNewInput()
{
	if(GameClient()->m_CloudInput.IsActive())
	{
		return GameClient()->m_CloudInput.CheckNewInput(*this);
	}

	if(g_Config.m_WnklInputs == WNKL_INPUTS_SAIKO && g_Config.m_WnklSaikoInputAmount > 0)
	{
		CNetObj_PlayerInput TestInput = m_aInputData[g_Config.m_ClDummy];
		TestInput.m_Hook = m_aInputHook[g_Config.m_ClDummy] != 0 ? 1 : 0;

		if(g_Config.m_WnklSnapTap)
		{
			TestInput.m_Direction = GameClient()->m_SnapTap.ResolveMovementDirection(
				g_Config.m_ClDummy,
				m_aInputDirectionLeft[g_Config.m_ClDummy] != 0,
				m_aInputDirectionRight[g_Config.m_ClDummy] != 0,
				false);
		}
		else
		{
			TestInput.m_Direction = 0;
			if(m_aInputDirectionLeft[g_Config.m_ClDummy] && !m_aInputDirectionRight[g_Config.m_ClDummy])
				TestInput.m_Direction = -1;
			if(!m_aInputDirectionLeft[g_Config.m_ClDummy] && m_aInputDirectionRight[g_Config.m_ClDummy])
				TestInput.m_Direction = 1;
		}

		bool NewInput = false;
		if(m_SaikoFastInput.m_Direction != TestInput.m_Direction)
			NewInput = true;
		if(m_SaikoFastInput.m_Hook != TestInput.m_Hook)
			NewInput = true;
		if(m_SaikoFastInput.m_Fire != TestInput.m_Fire)
			NewInput = true;
		if(m_SaikoFastInput.m_Jump != TestInput.m_Jump)
			NewInput = true;
		if(m_SaikoFastInput.m_NextWeapon != TestInput.m_NextWeapon)
			NewInput = true;
		if(m_SaikoFastInput.m_PrevWeapon != TestInput.m_PrevWeapon)
			NewInput = true;
		if(m_SaikoFastInput.m_WantedWeapon != TestInput.m_WantedWeapon)
			NewInput = true;

		if(g_Config.m_ClSubTickAiming)
		{
			TestInput.m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
			TestInput.m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;
		}

		m_SaikoFastInput = TestInput;

		return NewInput;
	}

	bool NewInput[NUM_DUMMIES] = {};
	for(int Dummy = 0; Dummy < NUM_DUMMIES; Dummy++)
	{
		if(Dummy != g_Config.m_ClDummy)
		{
			const CNetObj_PlayerInput &DummyInput = GameClient()->m_DummyInput;
			if(Client()->DummyConnected())
			{
				if(m_aFastInput[Dummy].m_Direction != DummyInput.m_Direction ||
					m_aFastInput[Dummy].m_Hook != DummyInput.m_Hook ||
					m_aFastInput[Dummy].m_Fire != DummyInput.m_Fire ||
					m_aFastInput[Dummy].m_Jump != DummyInput.m_Jump ||
					m_aFastInput[Dummy].m_NextWeapon != DummyInput.m_NextWeapon ||
					m_aFastInput[Dummy].m_PrevWeapon != DummyInput.m_PrevWeapon ||
					m_aFastInput[Dummy].m_WantedWeapon != DummyInput.m_WantedWeapon)
				{
					NewInput[Dummy] = true;
				}
			}
			m_aFastInput[Dummy] = DummyInput;
			continue;
		}

		CNetObj_PlayerInput TestInput = m_aInputData[Dummy];
		TestInput.m_Hook = m_aInputHook[Dummy] != 0 ? 1 : 0;

		if(g_Config.m_WnklSnapTap)
		{
			TestInput.m_Direction = GameClient()->m_SnapTap.ResolveMovementDirection(
				Dummy,
				m_aInputDirectionLeft[Dummy] != 0,
				m_aInputDirectionRight[Dummy] != 0,
				false);
		}
		else
		{
			TestInput.m_Direction = 0;
			if(m_aInputDirectionLeft[Dummy] && !m_aInputDirectionRight[Dummy])
				TestInput.m_Direction = -1;
			if(!m_aInputDirectionLeft[Dummy] && m_aInputDirectionRight[Dummy])
				TestInput.m_Direction = 1;
		}

		if(m_aFastInput[Dummy].m_Direction != TestInput.m_Direction)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_Hook != TestInput.m_Hook)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_Fire != TestInput.m_Fire)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_Jump != TestInput.m_Jump)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_NextWeapon != TestInput.m_NextWeapon)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_PrevWeapon != TestInput.m_PrevWeapon)
			NewInput[Dummy] = true;
		if(m_aFastInput[Dummy].m_WantedWeapon != TestInput.m_WantedWeapon)
			NewInput[Dummy] = true;

		const bool RefreshHookAim = g_Config.m_TcFastInputRepredictHook && !g_Config.m_ClSubTickAiming &&
					    TestInput.m_Hook && !m_aLastData[Dummy].m_Hook;
		bool SetMousePos = RefreshHookAim;
		// We need to be careful about how we manage the mouse position to avoid mispredicted hooks and fires
		// on the first tick that they activate before we know what mouse position we actually sent to the server
		if(m_aFastInput[Dummy].m_Hook == 0 && TestInput.m_Hook == 1)
		{
			m_FastInputHookAction = true;
			SetMousePos = true;
		}
		if(m_aFastInput[Dummy].m_Fire != TestInput.m_Fire && TestInput.m_Fire % 2 == 1)
		{
			m_FastInputFireAction = true;
			SetMousePos = true;
		}
		if(!m_FastInputHookAction && !m_FastInputFireAction)
		{
			SetMousePos = true;
		}

		if(SetMousePos)
		{
			TestInput.m_TargetX = (int)m_aMousePos[Dummy].x;
			TestInput.m_TargetY = (int)m_aMousePos[Dummy].y;
			if(RefreshHookAim && (TestInput.m_TargetX != m_aFastInput[Dummy].m_TargetX || TestInput.m_TargetY != m_aFastInput[Dummy].m_TargetY))
				NewInput[Dummy] = true;
		}
		else
		{
			TestInput.m_TargetX = m_aFastInput[Dummy].m_TargetX;
			TestInput.m_TargetY = m_aFastInput[Dummy].m_TargetY;
		}

		m_aFastInput[Dummy] = TestInput;
	}

	return NewInput[0] || NewInput[1];
}
