#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_BROWSER_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_BROWSER_H

static void RenderServerBrowserSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuSliderState s_RefreshIntervalSlider;

	CUIRect Section, Content, Label, Button;
	WnklMenuBeginSection(View, Section, Content, 94.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Server Browser"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklServerBrowserAutoRefresh, WNKLLocalize("Auto Refresh"), &g_Config.m_WnklServerBrowserAutoRefresh, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	WnklMenuDoSliderOption(pUi, &g_Config.m_WnklServerBrowserRefreshInterval, &s_RefreshIntervalSlider, &g_Config.m_WnklServerBrowserRefreshInterval, Button, 1, 30, &CUi::ms_LinearScrollbarScale, false, [](char *pBuf, size_t BufSize, int Value) {
		str_format(pBuf, BufSize, "%s: %ds", WNKLLocalize("Refresh Every"), Value);
	});
}

static void RenderAutoLagMessageSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuSliderState s_PingSlider;
	static CWnklMenuSliderState s_ThresholdSlider;
	static CLineInput s_MessageInput;

	CUIRect Section, Content, Label, Button;
	WnklMenuBeginSection(View, Section, Content, 145.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Auto Lag Message"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklAutoLagMessage, WNKLLocalize("Enable"), &g_Config.m_WnklAutoLagMessage, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	Button.VSplitLeft(100.0f, &Label, &Button);
	pUi->DoLabel(&Label, WNKLLocalize("Message"), 13.0f, TEXTALIGN_ML);
	s_MessageInput.SetBuffer(g_Config.m_WnklAutoLagMessageText, sizeof(g_Config.m_WnklAutoLagMessageText));
	s_MessageInput.SetEmptyText("lag");
	pUi->DoClearableEditBox(&s_MessageInput, &Button, 13.0f);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	WnklMenuDoSliderOption(pUi, &g_Config.m_WnklAutoLagMessagePing, &s_PingSlider, &g_Config.m_WnklAutoLagMessagePing, Button, 100, 500, &CUi::ms_LinearScrollbarScale, false, [](char *pBuf, size_t BufSize, int Value) {
		str_format(pBuf, BufSize, "%s: %dms", WNKLLocalize("Min Ping"), Value);
	});
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	WnklMenuDoSliderOption(pUi, &g_Config.m_WnklAutoLagMessageThreshold, &s_ThresholdSlider, &g_Config.m_WnklAutoLagMessageThreshold, Button, 100, 500, &CUi::ms_LinearScrollbarScale, false, [](char *pBuf, size_t BufSize, int Value) {
		str_format(pBuf, BufSize, "%s: %dms", WNKLLocalize("Lag Threshold"), Value);
	});
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_BROWSER_H
