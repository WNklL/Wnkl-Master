#include "menus_wnkl_common.h"
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/storage.h>
#include <game/client/components/menus.h>
#include <game/localization.h>
#include <game/version.h>

void CMenus::RenderSettingsWnklInfo(CUIRect MainView)
{
	CUIRect Section, Content, Label;
	MainView.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &MainView);
	WnklMenuConstrainWidth(MainView, MainView, 460.0f);

	const float SectionHeight = WNKL_MENU_HEADLINE_HEIGHT + WNKL_MENU_MARGIN +
		(WNKL_MENU_DEVELOPER_CARD_SIZE + WNKL_MENU_MARGIN_SMALL) * 3 + WNKL_MENU_SECTION_PADDING * 2;
	WnklMenuBeginSection(MainView, Section, Content, SectionHeight);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	Ui()->DoLabel(&Label, WNKLLocalize("Falconia Developer"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_MC);
	Content.HSplitTop(WNKL_MENU_MARGIN, nullptr, &Content);

	CUIRect TeeRect, DevCardRect;

	// 1. Monchug
	Content.HSplitTop(WNKL_MENU_DEVELOPER_CARD_SIZE, &DevCardRect, &Content);
	DevCardRect.VSplitLeft(WNKL_MENU_DEVELOPER_CARD_SIZE, &TeeRect, &Label);
	Label.VSplitLeft(10.0f, nullptr, &Label);
	Ui()->DoLabel(&Label, "Monchug", WNKL_MENU_LINE_SIZE, TEXTALIGN_ML);
	RenderDevSkin(TeeRect.Center(), WNKL_MENU_DEVELOPER_TEE_SIZE, "twinbop", "default", true, 9633702, 15257783, EMOTE_NORMAL, false, true);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 2. ☆nyxlie☆
	Content.HSplitTop(WNKL_MENU_DEVELOPER_CARD_SIZE, &DevCardRect, &Content);
	DevCardRect.VSplitLeft(WNKL_MENU_DEVELOPER_CARD_SIZE, &TeeRect, &Label);
	Label.VSplitLeft(10.0f, nullptr, &Label);
	Ui()->DoLabel(&Label, "☆nyxlie☆", WNKL_MENU_LINE_SIZE, TEXTALIGN_ML);
	const ColorRGBA NymoriaBodyColor(236.0f / 255.0f, 203.0f / 255.0f, 245.0f / 255.0f, 1.0f);
	const ColorRGBA NymoriaFeetColor(198.0f / 255.0f, 157.0f / 255.0f, 239.0f / 255.0f, 1.0f);
	RenderDevSkin(TeeRect.Center(), WNKL_MENU_DEVELOPER_TEE_SIZE, "greyfox", "default", true, 0, 0, EMOTE_NORMAL, false, true, NymoriaFeetColor, NymoriaBodyColor);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 3. Kayn
	Content.HSplitTop(WNKL_MENU_DEVELOPER_CARD_SIZE, &DevCardRect, &Content);
	DevCardRect.VSplitLeft(WNKL_MENU_DEVELOPER_CARD_SIZE, &TeeRect, &Label);
	Label.VSplitLeft(10.0f, nullptr, &Label);
	Ui()->DoLabel(&Label, "Kayn", WNKL_MENU_LINE_SIZE, TEXTALIGN_ML);
	RenderDevSkin(TeeRect.Center(), WNKL_MENU_DEVELOPER_TEE_SIZE, "IceWitch_Snow", "default", false, 0, 0, EMOTE_NORMAL, false, true);

	// Sürüm Bilgisi kartı
	MainView.HSplitTop(8.0f, nullptr, &MainView);
	const float VerCardHeight = WNKL_MENU_HEADLINE_HEIGHT + WNKL_MENU_MARGIN + 28.0f + WNKL_MENU_SECTION_PADDING * 2;
	CUIRect VerSection, VerContent, VerTitle;
	WnklMenuBeginSection(MainView, VerSection, VerContent, VerCardHeight);
	VerContent.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &VerTitle, &VerContent);
	Ui()->DoLabel(&VerTitle, WNKLLocalize("Sürüm Bilgisi"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	VerContent.HSplitTop(WNKL_MENU_MARGIN, nullptr, &VerContent);
	char aVerBuf[256];
	str_format(aVerBuf, sizeof(aVerBuf), "Falconia Client v%s  ·  DDNet %s", CLIENT_RELEASE_VERSION, GAME_RELEASE_VERSION);
	Ui()->DoLabel(&VerContent, aVerBuf, 12.0f, TEXTALIGN_ML);

	// Klavye Kısayolları kartı
	MainView.HSplitTop(6.0f, nullptr, &MainView);
	const float ShortcutHeight = WNKL_MENU_HEADLINE_HEIGHT + WNKL_MENU_MARGIN + 5 * 18.0f + WNKL_MENU_SECTION_PADDING * 2;
	CUIRect ShortSection, ShortContent, ShortTitle;
	WnklMenuBeginSection(MainView, ShortSection, ShortContent, ShortcutHeight);
	ShortContent.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &ShortTitle, &ShortContent);
	Ui()->DoLabel(&ShortTitle, WNKLLocalize("Klavye Kısayolları"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	ShortContent.HSplitTop(WNKL_MENU_MARGIN, nullptr, &ShortContent);
	static const char *const apShortcuts[] = {
		"P  —  Oyna (Sunucu Listesi)",
		"S  —  Ayarlar",
		"L  —  Yerel Sunucu",
		"E  —  Editör",
		"F1 — Konsol",
	};
	for(const char *pLine : apShortcuts)
	{
		CUIRect ShortLine;
		ShortContent.HSplitTop(18.0f, &ShortLine, &ShortContent);
		Ui()->DoLabel(&ShortLine, pLine, 11.0f, TEXTALIGN_ML);
	}
}
