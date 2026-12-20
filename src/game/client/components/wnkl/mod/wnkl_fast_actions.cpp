#include "wnkl_fast_actions.h"

#include <base/str.h>
#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
int SlotFromName(const char *pName)
{
	if(!pName || pName[0] == '\0')
		return -1;
	char *pEnd = nullptr;
	const long Value = std::strtol(pName, &pEnd, 10);
	if(*pEnd != '\0')
		return -1;
	const int Index = (int)Value - 1;
	return Index >= 0 && Index < FAST_ACTIONS_FIXED_SLOTS ? Index : -1;
}

int KeyToSlotIndex(int Key)
{
	switch(Key)
	{
	case KEY_1:
	case KEY_KP_1:
		return 0;
	case KEY_2:
	case KEY_KP_2:
		return 1;
	case KEY_3:
	case KEY_KP_3:
		return 2;
	case KEY_4:
	case KEY_KP_4:
		return 3;
	case KEY_5:
	case KEY_KP_5:
		return 4;
	case KEY_6:
	case KEY_KP_6:
		return 5;
	default:
		return -1;
	}
}

float EaseInOutQuad(float t)
{
	t = std::clamp(t, 0.0f, 1.0f);
	if(t < 0.5f)
		return 2.0f * t * t;
	return 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;
}
} // namespace

void CWnklModFastActions::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	LoadFromConfig();
	Reset();
}

void CWnklModFastActions::Reset()
{
	m_Active = false;
	m_SelectedBind = -1;
	m_DisplayBind = -1;
	m_AnimationTime = 0.0f;
}

void CWnklModFastActions::LoadFromConfig()
{
	str_copy(m_aBinds[0].m_aName, g_Config.m_WnklModFastActionSlot1Name);
	str_copy(m_aBinds[0].m_aCommand, g_Config.m_WnklModFastActionSlot1Cmd);

	str_copy(m_aBinds[1].m_aName, g_Config.m_WnklModFastActionSlot2Name);
	str_copy(m_aBinds[1].m_aCommand, g_Config.m_WnklModFastActionSlot2Cmd);

	str_copy(m_aBinds[2].m_aName, g_Config.m_WnklModFastActionSlot3Name);
	str_copy(m_aBinds[2].m_aCommand, g_Config.m_WnklModFastActionSlot3Cmd);

	str_copy(m_aBinds[3].m_aName, g_Config.m_WnklModFastActionSlot4Name);
	str_copy(m_aBinds[3].m_aCommand, g_Config.m_WnklModFastActionSlot4Cmd);

	str_copy(m_aBinds[4].m_aName, g_Config.m_WnklModFastActionSlot5Name);
	str_copy(m_aBinds[4].m_aCommand, g_Config.m_WnklModFastActionSlot5Cmd);

	str_copy(m_aBinds[5].m_aName, g_Config.m_WnklModFastActionSlot6Name);
	str_copy(m_aBinds[5].m_aCommand, g_Config.m_WnklModFastActionSlot6Cmd);
}

void CWnklModFastActions::SaveToConfig()
{
	str_copy(g_Config.m_WnklModFastActionSlot1Name, m_aBinds[0].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot1Cmd, m_aBinds[0].m_aCommand);

	str_copy(g_Config.m_WnklModFastActionSlot2Name, m_aBinds[1].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot2Cmd, m_aBinds[1].m_aCommand);

	str_copy(g_Config.m_WnklModFastActionSlot3Name, m_aBinds[2].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot3Cmd, m_aBinds[2].m_aCommand);

	str_copy(g_Config.m_WnklModFastActionSlot4Name, m_aBinds[3].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot4Cmd, m_aBinds[3].m_aCommand);

	str_copy(g_Config.m_WnklModFastActionSlot5Name, m_aBinds[4].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot5Cmd, m_aBinds[4].m_aCommand);

	str_copy(g_Config.m_WnklModFastActionSlot6Name, m_aBinds[5].m_aName);
	str_copy(g_Config.m_WnklModFastActionSlot6Cmd, m_aBinds[5].m_aCommand);
}

const CWnklModFastActions::CBind &CWnklModFastActions::GetBind(int Slot) const
{
	static const CBind s_Empty;
	if(Slot < 0 || Slot >= FAST_ACTIONS_FIXED_SLOTS)
		return s_Empty;
	return m_aBinds[Slot];
}

void CWnklModFastActions::SetBind(int Slot, const char *pName, const char *pCommand)
{
	if(Slot < 0 || Slot >= FAST_ACTIONS_FIXED_SLOTS)
		return;
	if(pName)
		str_copy(m_aBinds[Slot].m_aName, pName);
	if(pCommand)
		str_copy(m_aBinds[Slot].m_aCommand, pCommand);
	SaveToConfig();
}

void CWnklModFastActions::ClearBind(int Slot)
{
	if(Slot < 0 || Slot >= FAST_ACTIONS_FIXED_SLOTS)
		return;
	m_aBinds[Slot].m_aName[0] = '\0';
	m_aBinds[Slot].m_aCommand[0] = '\0';
	SaveToConfig();
}

void CWnklModFastActions::ClearAllBinds()
{
	for(int i = 0; i < FAST_ACTIONS_FIXED_SLOTS; ++i)
	{
		m_aBinds[i].m_aName[0] = '\0';
		m_aBinds[i].m_aCommand[0] = '\0';
	}
	SaveToConfig();
}

void CWnklModFastActions::SetActive(bool Active)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFastActions)
	{
		m_Active = false;
		m_SelectedBind = -1;
		return;
	}

	if(m_pClient->Client()->State() != IClient::STATE_ONLINE && m_pClient->Client()->State() != IClient::STATE_DEMOPLAYBACK)
	{
		m_Active = false;
		return;
	}

	if(!Active && m_SelectedBind >= 0)
	{
		ExecuteBind(m_SelectedBind);
	}

	if(Active && !m_Active)
		m_SelectedBind = -1;

	if(!Active)
		m_SelectedBind = -1;

	m_Active = Active;
}

void CWnklModFastActions::SelectSlot(int Slot)
{
	if(Slot >= 0 && Slot < FAST_ACTIONS_FIXED_SLOTS)
	{
		m_SelectedBind = Slot;
		m_DisplayBind = Slot;
	}
}

void CWnklModFastActions::ExecuteBind(int Slot)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFastActions)
		return;

	if(Slot < 0 || Slot >= FAST_ACTIONS_FIXED_SLOTS)
		return;

	LoadFromConfig();
	const char *pCommand = m_aBinds[Slot].m_aCommand;
	if(pCommand[0] == '\0')
		return;

	if(pCommand[0] == '/')
	{
		m_pClient->m_Chat.SendChat(0, pCommand);
	}
	else
	{
		m_pClient->Console()->ExecuteLine(pCommand, IConsole::CLIENT_ID_UNSPECIFIED);
	}
}

void CWnklModFastActions::ExecuteHovered()
{
	if(m_SelectedBind >= 0)
		ExecuteBind(m_SelectedBind);
}

bool CWnklModFastActions::OnInput(const IInput::CEvent &Event)
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFastActions || !m_Active)
		return false;

	if(Event.m_Flags & IInput::FLAG_PRESS)
	{
		if(Event.m_Key == KEY_ESCAPE)
		{
			m_Active = false;
			m_SelectedBind = -1;
			return true;
		}

		if(Event.m_Key == KEY_MOUSE_1 && m_SelectedBind >= 0 && m_SelectedBind < FAST_ACTIONS_FIXED_SLOTS)
		{
			ExecuteBind(m_SelectedBind);
			m_Active = false;
			m_SelectedBind = -1;
			return true;
		}

		const int Slot = KeyToSlotIndex(Event.m_Key);
		if(Slot >= 0 && Slot < FAST_ACTIONS_FIXED_SLOTS)
		{
			SelectSlot(Slot);
			ExecuteBind(Slot);
			m_Active = false;
			m_SelectedBind = -1;
			return true;
		}
	}
	return false;
}

void CWnklModFastActions::OnRender()
{
	if(!g_Config.m_WnklExtEnable || !g_Config.m_WnklModFastActions)
	{
		m_Active = false;
		m_SelectedBind = -1;
		m_DisplayBind = -1;
		m_AnimationTime = 0.0f;
		return;
	}

	if(m_pClient->Client()->State() != IClient::STATE_ONLINE && m_pClient->Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	LoadFromConfig();

	const float MaxAnimTime = (float)g_Config.m_WnklModFastActionsAnimTime / 1000.0f;
	const bool SelectedValid = m_SelectedBind >= 0 && m_SelectedBind < FAST_ACTIONS_FIXED_SLOTS;
	const bool ShouldBeVisible = m_Active || SelectedValid;

	if(MaxAnimTime <= 0.0f)
	{
		if(!ShouldBeVisible)
		{
			m_DisplayBind = -1;
			m_AnimationTime = 0.0f;
			return;
		}
		m_DisplayBind = m_SelectedBind;
	}
	else
	{
		const float Delta = m_pClient->Client()->RenderFrameTime();
		if(ShouldBeVisible)
		{
			m_AnimationTime = std::min(MaxAnimTime, m_AnimationTime + Delta);
			if(m_SelectedBind >= 0)
				m_DisplayBind = m_SelectedBind;
		}
		else
		{
			m_AnimationTime = std::max(0.0f, m_AnimationTime - Delta);
			if(m_AnimationTime <= 0.0f)
			{
				m_DisplayBind = -1;
				return;
			}
		}
	}

	const float Progress = MaxAnimTime > 0.0f ? std::clamp(m_AnimationTime / MaxAnimTime, 0.0f, 1.0f) : 1.0f;
	const float Alpha = EaseInOutQuad(Progress);

	if(Alpha <= 0.01f)
		return;

	const CUIRect Screen = *m_pClient->Ui()->Screen();
	m_pClient->Ui()->MapScreen();

	const float SlotW = 120.0f;
	const float SlotH = 50.0f;
	const float Spacing = 10.0f;
	const float TotalW = (float)FAST_ACTIONS_FIXED_SLOTS * SlotW + ((float)FAST_ACTIONS_FIXED_SLOTS - 1.0f) * Spacing;
	const float StartX = (Screen.w - TotalW) / 2.0f;
	const float StartY = Screen.h * 0.78f;

	// Update hovered slot while Fast Actions bar is active
	if(m_Active)
	{
		const vec2 UiMouse = m_pClient->Ui()->MousePos();
		int HoveredSlot = -1;
		for(int i = 0; i < FAST_ACTIONS_FIXED_SLOTS; ++i)
		{
			const float X = StartX + i * (SlotW + Spacing);
			if(UiMouse.x >= X && UiMouse.x <= X + SlotW && UiMouse.y >= StartY && UiMouse.y <= StartY + SlotH)
			{
				HoveredSlot = i;
				break;
			}
		}

		// Also allow selecting slot by horizontal aim offset when in-game cursor is locked
		if(HoveredSlot < 0)
		{
			const vec2 AimPos = m_pClient->m_Controls.m_aMousePos[g_Config.m_ClDummy];
			if(length(AimPos) > 24.0f)
			{
				const float NormX = std::clamp((AimPos.x + 240.0f) / 480.0f, 0.0f, 0.999f);
				HoveredSlot = std::clamp((int)(NormX * FAST_ACTIONS_FIXED_SLOTS), 0, FAST_ACTIONS_FIXED_SLOTS - 1);
			}
		}

		if(HoveredSlot >= 0)
		{
			m_SelectedBind = HoveredSlot;
			m_DisplayBind = HoveredSlot;
		}
	}

	// If a specific slot is selected, display prominent card above the bar
	if(m_DisplayBind >= 0 && m_DisplayBind < FAST_ACTIONS_FIXED_SLOTS)
	{
		const CBind &Bind = m_aBinds[m_DisplayBind];
		char aText[256];
		if(Bind.m_aName[0] != '\0')
			str_format(aText, sizeof(aText), "[%d] %s  (%s)", m_DisplayBind + 1, Bind.m_aName, Bind.m_aCommand);
		else if(Bind.m_aCommand[0] != '\0')
			str_format(aText, sizeof(aText), "[%d] %s", m_DisplayBind + 1, Bind.m_aCommand);
		else
			str_format(aText, sizeof(aText), "[%d] %s", m_DisplayBind + 1, Localize("Empty Slot"));

		const float FontSize = 16.0f;
		const float TextWidth = m_pClient->TextRender()->TextWidth(FontSize, aText);
		const float BoxW = std::clamp(TextWidth + 48.0f, 200.0f, 600.0f);
		const float BoxH = 46.0f;
		const float BoxX = (Screen.w - BoxW) / 2.0f;
		const float BoxY = Screen.h * 0.70f - BoxH / 2.0f;

		m_pClient->Graphics()->DrawRect(BoxX, BoxY, BoxW, BoxH, ColorRGBA(0.08f, 0.09f, 0.12f, 0.75f * Alpha), IGraphics::CORNER_ALL, 10.0f);
		m_pClient->Graphics()->DrawRect(BoxX + 2.0f, BoxY + 2.0f, BoxW - 4.0f, BoxH - 4.0f, ColorRGBA(0.18f, 0.40f, 0.85f, 0.35f * Alpha), IGraphics::CORNER_ALL, 8.0f);

		CUIRect TextRect{BoxX, BoxY + 12.0f, BoxW, BoxH - 12.0f};
		m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, Alpha);
		m_pClient->Ui()->DoLabel(&TextRect, aText, FontSize, TEXTALIGN_MC);
		m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	if(m_Active)
	{
		// Draw full 6-slot radial HUD bar across bottom
		for(int i = 0; i < FAST_ACTIONS_FIXED_SLOTS; ++i)
		{
			const float X = StartX + i * (SlotW + Spacing);
			const CBind &Bind = m_aBinds[i];
			const bool IsSelected = (m_SelectedBind == i);

			m_pClient->Graphics()->DrawRect(X, StartY, SlotW, SlotH,
				IsSelected ? ColorRGBA(0.14f, 0.22f, 0.38f, 0.92f * Alpha) : ColorRGBA(0.08f, 0.09f, 0.12f, 0.80f * Alpha),
				IGraphics::CORNER_ALL, 8.0f);
			m_pClient->Graphics()->DrawRect(X + 1.5f, StartY + 1.5f, SlotW - 3.0f, SlotH - 3.0f,
				IsSelected ? ColorRGBA(0.35f, 0.70f, 1.0f, 0.65f * Alpha) : ColorRGBA(0.25f, 0.50f, 0.90f, 0.30f * Alpha),
				IGraphics::CORNER_ALL, 7.0f);

			char aSlotKey[16];
			str_format(aSlotKey, sizeof(aSlotKey), "[%d]", i + 1);
			CUIRect KeyRect{X + 6.0f, StartY + 4.0f, SlotW - 12.0f, 16.0f};
			m_pClient->TextRender()->TextColor(0.4f, 0.8f, 1.0f, Alpha);
			m_pClient->Ui()->DoLabel(&KeyRect, aSlotKey, 11.0f, TEXTALIGN_MC);

			const char *pLabel = Bind.m_aName[0] != '\0' ? Bind.m_aName : (Bind.m_aCommand[0] != '\0' ? Bind.m_aCommand : Localize("Empty"));
			CUIRect LabelRect{X + 4.0f, StartY + 22.0f, SlotW - 8.0f, 22.0f};
			m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, Alpha);
			m_pClient->Ui()->DoLabel(&LabelRect, pLabel, 12.0f, TEXTALIGN_MC);
		}
		m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}
}

void CWnklModFastActions::OnConsoleInit(IConsole *pConsole)
{
	pConsole->Register("+wnkl_mod_fa", "", CFGFLAG_CLIENT, ConOpenFa, this, "Open Fast Actions selector (hold key)");
	pConsole->Register("+fa", "", CFGFLAG_CLIENT, ConOpenFa, this, "Open Fast Actions selector");
	pConsole->Register("+fa_execute_hover", "", CFGFLAG_CLIENT, ConFaExecuteHover, this, "Execute hovered Fast Actions bind");

	pConsole->Register("fa", "i[slot 1-6] s[name] s[command]", CFGFLAG_CLIENT, ConAddFaLegacy, this, "Set Fast Actions slot bind");
	pConsole->Register("wnkl_mod_fa", "i[slot 1-6] s[name] s[command]", CFGFLAG_CLIENT, ConAddFaLegacy, this, "Set Fast Actions slot bind");
	pConsole->Register("add_fa", "s[name] s[command]", CFGFLAG_CLIENT, ConAddFa, this, "Add a bind to Fast Actions");
	pConsole->Register("remove_fa", "s[name]", CFGFLAG_CLIENT, ConRemoveFa, this, "Remove a bind from Fast Actions");
	pConsole->Register("delete_all_fa_binds", "", CFGFLAG_CLIENT, ConRemoveAllFaBinds, this, "Removes all Fast Actions binds");
}

void CWnklModFastActions::ConOpenFa(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	const bool Active = pResult->GetInteger(0) != 0;
	pThis->SetActive(Active);
}

void CWnklModFastActions::ConFaExecuteHover(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	pThis->ExecuteHovered();
}

void CWnklModFastActions::ConAddFaLegacy(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	const int SlotInput = pResult->GetInteger(0);
	const int Slot = (SlotInput >= 1 && SlotInput <= FAST_ACTIONS_FIXED_SLOTS) ? SlotInput - 1 : SlotInput;
	if(Slot < 0 || Slot >= FAST_ACTIONS_FIXED_SLOTS)
		return;

	const char *pName = pResult->GetString(1);
	const char *pCmd = pResult->GetString(2);
	pThis->SetBind(Slot, pName, pCmd);
}

void CWnklModFastActions::ConAddFa(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	const char *pName = pResult->GetString(0);
	const char *pCmd = pResult->GetString(1);

	for(int i = 0; i < FAST_ACTIONS_FIXED_SLOTS; ++i)
	{
		if(pThis->m_aBinds[i].m_aCommand[0] == '\0')
		{
			pThis->SetBind(i, pName, pCmd);
			return;
		}
	}
}

void CWnklModFastActions::ConRemoveFa(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	const char *pName = pResult->GetString(0);
	const int Slot = SlotFromName(pName);
	if(Slot >= 0 && Slot < FAST_ACTIONS_FIXED_SLOTS)
	{
		pThis->ClearBind(Slot);
		return;
	}

	for(int i = 0; i < FAST_ACTIONS_FIXED_SLOTS; ++i)
	{
		if(str_comp(pThis->m_aBinds[i].m_aName, pName) == 0 || str_comp(pThis->m_aBinds[i].m_aCommand, pName) == 0)
		{
			pThis->ClearBind(i);
			return;
		}
	}
}

void CWnklModFastActions::ConRemoveAllFaBinds(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CWnklModFastActions *>(pUserData);
	pThis->ClearAllBinds();
}
