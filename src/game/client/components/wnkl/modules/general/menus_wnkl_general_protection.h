#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_PROTECTION_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_PROTECTION_H

static void RenderTeamProtectionSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuSliderState s_LockDelaySlider;

	CUIRect Section, Content, Label, Button;
	WnklMenuBeginSection(View, Section, Content, 94.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Team Protection"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklAutoTeamLock, WNKLLocalize("Auto Team Lock"), &g_Config.m_WnklAutoTeamLock, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	WnklMenuDoSliderOption(pUi, &g_Config.m_WnklAutoTeamLockDelay, &s_LockDelaySlider, &g_Config.m_WnklAutoTeamLockDelay, Button, 0, 60, &CUi::ms_LinearScrollbarScale, false, [](char *pBuf, size_t BufSize, int Value) {
		str_format(pBuf, BufSize, "%s: %ds", WNKLLocalize("Lock Delay"), Value);
	});
}

static void RenderAntiQuitSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	CUIRect Section, Content, Label;
	WnklMenuBeginSection(View, Section, Content, 69.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Anti Quit"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklAntiQuit, WNKLLocalize("Ask before quitting"), &g_Config.m_WnklAntiQuit, &Content, WNKL_MENU_LINE_SIZE);
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_PROTECTION_H
