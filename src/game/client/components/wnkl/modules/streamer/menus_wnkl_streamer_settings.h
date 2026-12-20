#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_MENUS_WNKL_STREAMER_SETTINGS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_MENUS_WNKL_STREAMER_SETTINGS_H

static bool DoStreamerFlagCheckBox(CMenus *pMenus, const void *pId, const char *pLabel, int Flag, int &Flags, CUIRect &Content)
{
	CUIRect Button;
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	const int Checked = (Flags & Flag) != 0;
	if(pMenus->DoButton_CheckBox(pId, pLabel, Checked, &Button))
	{
		Flags ^= Flag;
		return true;
	}
	return false;
}

static void RenderStreamerSettingsSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	CUIRect Section, Content, Label;
	WnklMenuBeginSection(View, Section, Content, 145.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Streamer Mode"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklStreamerMode, WNKLLocalize("Enable Streamer Mode"), &g_Config.m_WnklStreamerMode, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	DoStreamerFlagCheckBox(pMenus, (void *)(intptr_t)1001, WNKLLocalize("Hide Server IP"), CWnklClient::STREAMER_HIDE_SERVER_IP, g_Config.m_WnklStreamerFlags, Content);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	DoStreamerFlagCheckBox(pMenus, (void *)(intptr_t)1002, WNKLLocalize("Hide Chat"), CWnklClient::STREAMER_HIDE_CHAT, g_Config.m_WnklStreamerFlags, Content);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	DoStreamerFlagCheckBox(pMenus, (void *)(intptr_t)1003, WNKLLocalize("Hide Friend/Whisper Info"), CWnklClient::STREAMER_HIDE_FRIEND_WHISPER, g_Config.m_WnklStreamerFlags, Content);
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_MENUS_WNKL_STREAMER_SETTINGS_H
