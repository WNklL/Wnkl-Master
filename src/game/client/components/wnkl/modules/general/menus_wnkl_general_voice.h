#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_VOICE_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_VOICE_H

#include <engine/shared/config.h>

#include <game/client/gameclient.h>

static void RenderVoiceChatSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	CUIRect Section, Content, Row;
	WnklMenuBeginSection(View, Section, Content, 420.0f);

	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Row, &Content);
	pUi->DoLabel(&Row, WNKLLocalize("Voice Chat"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	pMenus->MenuGameClient()->m_VoiceChat.RenderSettingsPage(Content);
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_VOICE_H
