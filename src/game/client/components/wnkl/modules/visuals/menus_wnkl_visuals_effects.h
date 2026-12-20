#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_EFFECTS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_EFFECTS_H

static const SWnklMenuFlagOption gs_aHideEffectOptions[] = {
	{WNKLLocalizable("Freeze Flakes"), CWnklClient::HIDE_EFFECT_FREEZE_FLAKES},
	{WNKLLocalizable("Hammer hits"), CWnklClient::HIDE_EFFECT_HAMMER_HITS},
	{WNKLLocalizable("Jumps"), CWnklClient::HIDE_EFFECT_JUMPS},
};

static const SWnklMenuFlagOption gs_aChatAnimationOptions[] = {
	{WNKLLocalizable("Open and close"), CWnklClient::CHAT_ANIM_OPEN_CLOSE},
	{WNKLLocalizable("Typing"), CWnklClient::CHAT_ANIM_TYPING},
};

static void RenderHideEffectsSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuBitmaskButtonState s_HideEffectsButtons;

	CUIRect Section, Content, Label;
	WnklMenuBeginSection(View, Section, Content, 94.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Hide Effects"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	WnklMenuDoBitmaskButtonGroup(pMenus, Content, &s_HideEffectsButtons, &g_Config.m_WnklHideEffects, gs_aHideEffectOptions, std::size(gs_aHideEffectOptions), 2);
}

static void RenderChatAnimationsSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuBitmaskButtonState s_ChatAnimationsButtons;

	CUIRect Section, Content, Label;
	WnklMenuBeginSection(View, Section, Content, 69.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Chat Animations"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	WnklMenuDoBitmaskButtonGroup(pMenus, Content, &s_ChatAnimationsButtons, &g_Config.m_WnklChatAnimations, gs_aChatAnimationOptions, std::size(gs_aChatAnimationOptions), 2);
}

static void RenderModernUiSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CWnklMenuSliderState s_UiScaleSlider;

	CUIRect Section, Content, Label, Button;
	WnklMenuBeginSection(View, Section, Content, 119.0f);
	if(pMenus->IsFirstRunSetupStepActive(CMenus::FIRST_RUN_SETUP_UI_SCALE))
		pMenus->RegisterFirstRunFocus(CMenus::FIRST_RUN_SETUP_UI_SCALE, Section);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Modern UI"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklHorizontalSettingsTabs, WNKLLocalize("New settings menu"), &g_Config.m_WnklHorizontalSettingsTabs, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklNewMainMenu, WNKLLocalize("New start menu"), &g_Config.m_WnklNewMainMenu, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
	WnklMenuDoSliderOption(pUi, &g_Config.m_WnklUiScale, &s_UiScaleSlider, &g_Config.m_WnklUiScale, Button, 50, 100, &CUi::ms_LinearScrollbarScale, true, [](char *pBuf, size_t BufSize, int Value) {
		str_format(pBuf, BufSize, "%s: %d%%", WNKLLocalize("UI Scale"), Value);
	});
}

static void RenderEnhancedLaserSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	CUIRect Section, Content, Label;
	WnklMenuBeginSection(View, Section, Content, 69.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Enhanced Laser"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklEnhancedLaser, WNKLLocalize("Enable"), &g_Config.m_WnklEnhancedLaser, &Content, WNKL_MENU_LINE_SIZE);
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_EFFECTS_H
