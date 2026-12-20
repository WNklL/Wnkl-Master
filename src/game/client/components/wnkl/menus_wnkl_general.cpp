#include "wnkl.h"
#include "menus_wnkl_dropdown.h"
#include "menus_wnkl_slider.h"

#include <base/str.h>

#include <engine/shared/config.h>

#include <game/client/components/menus.h>
#include <game/client/lineinput.h>
#include <game/client/ui_scrollregion.h>
#include <game/localization.h>

#include <iterator>

#include "modules/general/menus_wnkl_general_protection.h"
#include "modules/general/menus_wnkl_general_fast_inputs.h"
#include "modules/general/menus_wnkl_general_better_movement.h"
#include "modules/general/menus_wnkl_general_browser.h"
#include "modules/general/menus_wnkl_general_audio.h"
#include "modules/general/menus_wnkl_general_voice.h"

void CMenus::RenderSettingsWnklGeneral(CUIRect MainView)
{
	static CScrollRegion s_GeneralScrollRegion;
	vec2 ScrollOffset(0.0f, 0.0f);
	CScrollRegionParams ScrollParams;
	ScrollParams.m_ScrollUnit = 60.0f;
	ScrollParams.m_Flags = CScrollRegionParams::FLAG_CONTENT_STATIC_WIDTH;
	ScrollParams.m_ScrollbarMargin = WNKL_MENU_MARGIN_SMALL;
	s_GeneralScrollRegion.Begin(&MainView, &ScrollOffset, &ScrollParams);

	CUIRect LeftView, RightView;
	MainView.y += ScrollOffset.y;
	MainView.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &MainView);
	MainView.VSplitLeft(WNKL_MENU_MARGIN_SMALL, nullptr, &MainView);
	MainView.VSplitRight(WNKL_MENU_MARGIN_SMALL, &MainView, nullptr);
	WnklMenuConstrainWidth(MainView, MainView, 760.0f);
	const CUIRect ContentView = MainView;
	MainView.VSplitMid(&LeftView, &RightView, WNKL_MENU_MARGIN_BETWEEN_VIEWS);

	RenderFastInputsSection(this, Ui(), LeftView);
	LeftView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &LeftView);

	RenderSnapTapSection(this, Ui(), LeftView);
	LeftView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &LeftView);

	RenderBetterMovementSection(this, Ui(), LeftView);
	LeftView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &LeftView);

	RenderVoiceChatSection(this, Ui(), LeftView);
	LeftView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &LeftView);

	RenderTeamProtectionSection(this, Ui(), LeftView);
	LeftView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &LeftView);

	RenderServerBrowserSection(this, Ui(), RightView);
	RightView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &RightView);

	RenderAutoLagMessageSection(this, Ui(), RightView);
	RightView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &RightView);

	RenderMuteSoundsSection(this, Ui(), RightView);
	RightView.HSplitTop(WNKL_MENU_SECTION_SPACING, nullptr, &RightView);

	RenderAntiQuitSection(this, Ui(), RightView);

	CUIRect ScrollRegion;
	ScrollRegion.x = ContentView.x;
	ScrollRegion.y = maximum(LeftView.y, RightView.y) + WNKL_MENU_MARGIN_SMALL * 2.0f;
	ScrollRegion.w = ContentView.w;
	ScrollRegion.h = 0.0f;
	s_GeneralScrollRegion.AddRect(ScrollRegion);
	s_GeneralScrollRegion.End();
}
