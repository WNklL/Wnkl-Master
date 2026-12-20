#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FAST_ACTIONS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FAST_ACTIONS_H

#include <engine/console.h>
#include <engine/input.h>
#include <game/client/component.h>

#include <array>

class CGameClient;

enum
{
	FAST_ACTIONS_MAX_NAME = 64,
	FAST_ACTIONS_MAX_CMD = 256,
	FAST_ACTIONS_FIXED_SLOTS = 6
};

class CWnklModFastActions
{
public:
	struct CBind
	{
		char m_aName[FAST_ACTIONS_MAX_NAME] = "";
		char m_aCommand[FAST_ACTIONS_MAX_CMD] = "";
	};

	void Init(CGameClient *pClient);
	void Reset();
	void OnRender();
	bool OnInput(const IInput::CEvent &Event);
	void OnConsoleInit(IConsole *pConsole);

	void SetActive(bool Active);
	bool IsActive() const { return m_Active; }

	void SetBind(int Slot, const char *pName, const char *pCommand);
	void ClearBind(int Slot);
	void ClearAllBinds();
	const CBind &GetBind(int Slot) const;

	void ExecuteBind(int Slot);
	void ExecuteHovered();
	void SelectSlot(int Slot);

private:
	CGameClient *m_pClient = nullptr;
	bool m_Active = false;
	int m_SelectedBind = -1;
	int m_DisplayBind = -1;
	float m_AnimationTime = 0.0f;

	std::array<CBind, FAST_ACTIONS_FIXED_SLOTS> m_aBinds;

	void LoadFromConfig();
	void SaveToConfig();

	static void ConOpenFa(IConsole::IResult *pResult, void *pUserData);
	static void ConFaExecuteHover(IConsole::IResult *pResult, void *pUserData);
	static void ConAddFaLegacy(IConsole::IResult *pResult, void *pUserData);
	static void ConAddFa(IConsole::IResult *pResult, void *pUserData);
	static void ConRemoveFa(IConsole::IResult *pResult, void *pUserData);
	static void ConRemoveAllFaBinds(IConsole::IResult *pResult, void *pUserData);
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_FAST_ACTIONS_H
