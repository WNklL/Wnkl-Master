#include "menus_wnkl_common.h"

#include <base/hash.h>
#include <base/str.h>
#include <base/system.h>
#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/input.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <game/client/components/wnkl/wnkl.h>
#include <game/client/components/menus.h>
#include <game/localization.h>

#include <algorithm>
#include <cctype>

#if defined(CONF_FAMILY_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <engine/shared/config.h>
#include <game/client/components/wnkl/ext/inputs.h>
#include <game/client/components/wnkl/ext/music_player.h>
#include <game/client/gameclient.h>
#include <game/client/lineinput.h>
#include <game/client/ui_scrollregion.h>
#include "modules/general/menus_wnkl_general_fast_inputs.h"
#include <game/client/components/android_presets.h>
#include <game/client/components/wnkl/mod/wnkl_visuals.h>

void CMenus::RenderSettingsWnkl(CUIRect MainView)
{
	// Falconia White Hawk Theme: Derin Gece Safiri Menü Çerçevesi ve Kraliyet Altını Çerçeve
	MainView.Draw(ColorRGBA(0.045f, 0.055f, 0.095f, 0.95f), IGraphics::CORNER_ALL, 10.0f);
	MainView.DrawOutline(ColorRGBA(0.84f, 0.68f, 0.32f, 0.55f));

	// 1. Sağ Üstte Beyaz Şahin Kanat Telkari (White Hawk Wing Filigree)
	WnklDrawGothicSpiderweb(Graphics(), MainView);

	// 2. Üst Kenar Kraliyet Altını Taç Süslemesi (Royal Gold Crown Filigree)
	WnklDrawGothicBloodDrips(MainView);

	CUIRect InsideView = MainView;
	const float InnerMargin = MainView.w < 850.0f ? 6.0f : 10.0f;
	InsideView.Margin(InnerMargin, &InsideView);

	// 1. Header: Falconia Royal Title & Subtitle
	CUIRect HeaderArea, SubtitleArea;
	InsideView.HSplitTop(22.0f, &HeaderArea, &InsideView);
	InsideView.HSplitTop(14.0f, &SubtitleArea, &InsideView);
	InsideView.HSplitTop(6.0f, nullptr, &InsideView);

	TextRender()->TextColor(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f));
	Ui()->DoLabel(&HeaderArea, "FALCONIA CLIENT AYARLARI", 16.0f, TEXTALIGN_ML);
	TextRender()->TextColor(ColorRGBA(0.76f, 0.82f, 0.92f, 0.82f));
	const char *pCatSubTitle = HeaderArea.w < 600.0f ? "White Hawk Edition  •  Falconia" : "White Hawk Edition  •  Kingdom of Falconia v3.12";
	Ui()->DoLabel(&SubtitleArea, pCatSubTitle, 9.5f, TEXTALIGN_ML);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 2. Subtabs Row: 8 clean modern pills (Falconia Midnight Steel & Royal Gold)
	CUIRect SubTabBar;
	InsideView.HSplitTop(26.0f, &SubTabBar, &InsideView);
	static int s_CurSubTab = 0;
	const char *apSubTabs[] = {
		"Öne Çıkanlar",
		"Oynanış",
		"Görseller",
		"Efektler (VFX)",
		"Takım",
		"Ses & Müzik",
		"Güvenlik",
		"Bilgi"
	};
	const int NumSubTabs = 8;
	static CButtonContainer s_aSubTabButtons[8];

	ColorRGBA DefaultTabCol(0.095f, 0.115f, 0.180f, 0.88f);
	ColorRGBA ActiveTabCol(0.74f, 0.58f, 0.24f, 0.95f);
	ColorRGBA HoverTabCol(0.20f, 0.25f, 0.38f, 0.92f);

	for(int t = 0; t < NumSubTabs; ++t)
	{
		float TabW = (SubTabBar.w - (NumSubTabs - 1) * 4.0f) / NumSubTabs;
		CUIRect TabBtn;
		SubTabBar.VSplitLeft(TabW, &TabBtn, &SubTabBar);
		if(t < NumSubTabs - 1)
			SubTabBar.VSplitLeft(4.0f, nullptr, &SubTabBar);

		bool Active = (s_CurSubTab == t);
		bool Hovered = Ui()->MouseInside(&TabBtn);

		if(Active)
		{
			TabBtn.Draw(ActiveTabCol, IGraphics::CORNER_ALL, 5.0f);
			CUIRect Underline(TabBtn.x + 6.0f, TabBtn.y + TabBtn.h - 2.5f, TabBtn.w - 12.0f, 2.5f);
			Underline.Draw(ColorRGBA(1.0f, 0.92f, 0.62f, 1.0f), IGraphics::CORNER_ALL, 1.25f);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else
		{
			if(Hovered)
				TabBtn.Draw(HoverTabCol, IGraphics::CORNER_ALL, 5.0f);
			else
				TabBtn.Draw(DefaultTabCol, IGraphics::CORNER_ALL, 5.0f);
			TextRender()->TextColor(0.82f, 0.86f, 0.94f, Hovered ? 1.0f : 0.85f);
		}

		Ui()->DoLabel(&TabBtn, apSubTabs[t], 10.0f, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		if(Ui()->DoButtonLogic(&s_aSubTabButtons[t], 0, &TabBtn, BUTTONFLAG_LEFT) & 1)
			s_CurSubTab = t;
	}

	// 3. Filter & Search Bar (Bilgi sekmesinde gizlenir)
	static int s_OnlyEnabled = 0;
	static CLineInputBuffered<64> s_SearchInput;

	if(s_CurSubTab != 7)
	{
		InsideView.HSplitTop(6.0f, nullptr, &InsideView);
		CUIRect FilterBar;
		InsideView.HSplitTop(24.0f, &FilterBar, &InsideView);
		InsideView.HSplitTop(6.0f, nullptr, &InsideView);

		CUIRect OnlyEnabledRect, DisableAllRect, SearchRect;
		FilterBar.VSplitLeft(165.0f, &OnlyEnabledRect, &FilterBar);
		FilterBar.VSplitRight(160.0f, &FilterBar, &SearchRect);

		if(FilterBar.w >= 96.0f)
		{
			FilterBar.VSplitLeft(8.0f, nullptr, &FilterBar);
			FilterBar.VSplitLeft(minimum(125.0f, FilterBar.w - 6.0f), &DisableAllRect, nullptr);

			bool DisableHovered = Ui()->MouseHovered(&DisableAllRect);
			DisableAllRect.Draw(DisableHovered ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : ColorRGBA(0.16f, 0.20f, 0.32f, 0.88f), IGraphics::CORNER_ALL, 4.0f);
			DisableAllRect.DrawOutline(ColorRGBA(0.88f, 0.72f, 0.34f, 0.55f));
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, DisableHovered ? 1.0f : 0.90f);
			Ui()->DoLabel(&DisableAllRect, "Tümünü Kapat", 9.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			static CButtonContainer s_BtnDisableAll;
			if(Ui()->DoButtonLogic(&s_BtnDisableAll, 0, &DisableAllRect, BUTTONFLAG_LEFT) & 1)
			{
				g_Config.m_WnklInputs = WNKL_INPUTS_OFF;
				g_Config.m_TcFastInput = 0;
				g_Config.m_WnklSnapTap = 0;
				g_Config.m_WnklInputDebounce = 0;
				g_Config.m_WnklAutoMargin = 0;
				g_Config.m_TcAntiPingImproved = 0;
				g_Config.m_ClShowhudPlayerRadar = 0;
				g_Config.m_TcShowFrozenHud = 0;
				g_Config.m_TcShowPlayerHitBoxes = 0;
				g_Config.m_WnklHideEffects = 0;
				g_Config.m_WnklAntiQuit = 0;
				g_Config.m_WnklAutoTeamLock = 0;
				g_Config.m_WnklAutoLagMessage = 0;
				g_Config.m_WnklVoiceChatEnable = 0;
				g_Config.m_WnklVoiceChatNameplateIcon = 0;
				g_Config.m_WnklMusicPlayer = 0;
				g_Config.m_WnklMusicPlayerShowLyrics = 0;
				g_Config.m_WnklMusicPlayerShowCurrentTime = 0;
				g_Config.m_WnklMusicPlayerMergeTimer = 0;
				g_Config.m_GoresMode = 0;
				g_Config.m_BlockAwareness = 0;
				g_Config.m_FocusMode = 0;
				g_Config.m_CopyWorld = 0;
				g_Config.m_GameplaySounds = 0;
				g_Config.m_TcLimitMouseToScreen = 0;
				g_Config.m_TcHammerRotatesWithCursor = 0;
				g_Config.m_TcScaleMouseDistance = 0;
				g_Config.m_WnklModernUi = 0;
				g_Config.m_TcStatusBar = 0;
				g_Config.m_ClShowSplits = 0;
				g_Config.m_TcMiniDebug = 0;
				g_Config.m_TcShowCenter = 0;
				g_Config.m_ClChatInputBackground = 0;
				g_Config.m_TcTinyTees = 0;
				g_Config.m_TcWhiteFeet = 0;
				g_Config.m_TcMovingTilesEntities = 0;
				g_Config.m_WnklModLaserGlow = 0;
				g_Config.m_WnklModShotgunGlow = 0;
				g_Config.m_WnklModRocketGlow = 0;
				g_Config.m_WnklModHookVfx = 0;
				g_Config.m_WnklModTeeAura = 0;
				g_Config.m_WnklModAirJumpShockwave = 0;
				g_Config.m_WnklModWeatherEffect = 0;
				g_Config.m_WnklModCursorTrail = 0;
				g_Config.m_WnklModKeystrokes = 0;
				g_Config.m_WnklMod3DParticles = 0;
				g_Config.m_WnklModFlyingNamePlates = 0;
				g_Config.m_WnklModCornerIndicator = 0;
				g_Config.m_WnklModChatBubbles = 0;
				g_Config.m_WnklModFastActions = 0;
				g_Config.m_ClShowRechargeBars = 0;
				g_Config.m_RcContinueHookLine = 0;
				g_Config.m_RcContinuePlayerHookLine = 0;
				g_Config.m_RcNotifyWhenAbovePosPlayer = 0;
				g_Config.m_RcNotifyWhenSamePosPlayer = 0;
				g_Config.m_RcNotifyWhenBelowPosPlayer = 0;
				g_Config.m_RcEnableSwapTimer = 0;
				g_Config.m_RcPlayOnMoveNonactive = 0;
				g_Config.m_RcSpectatorMoveEnable = 0;
				g_Config.m_WnklMuteSounds = 0;
				g_Config.m_WnklStreamerMode = 0;
				g_Config.m_ClFastRespawn = 0;
				g_Config.m_ClAutoLoginEnable = 0;
				g_Config.m_WnklServerBrowserAutoRefresh = 0;
				g_Config.m_WnklAspectRatioEnabled = 0;
				GameClient()->ConfigManager()->Save();
			}
		}

		// "Sadece açık olanlar" toggle
		CUIRect SwitchRect, OnlyLabelRect;
		OnlyEnabledRect.VSplitLeft(28.0f, &SwitchRect, &OnlyLabelRect);
		OnlyLabelRect.VSplitLeft(4.0f, nullptr, &OnlyLabelRect);

		CUIRect FilterTrack(SwitchRect.x, SwitchRect.y + 6.0f, 24.0f, 12.0f);
		FilterTrack.Draw(s_OnlyEnabled ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.0f);
		CUIRect FilterKnob(s_OnlyEnabled ? FilterTrack.x + FilterTrack.w - 11.0f : FilterTrack.x + 1.0f, FilterTrack.y + 1.0f, 10.0f, 10.0f);
		FilterKnob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, 5.0f);

		TextRender()->TextColor(s_OnlyEnabled ? ColorRGBA(0.98f, 0.86f, 0.50f, 1.0f) : ColorRGBA(0.74f, 0.79f, 0.90f, 0.85f));
		Ui()->DoLabel(&OnlyLabelRect, "Sadece açık olanlar", 10.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		static CButtonContainer s_BtnOnlyEnabled;
		if(Ui()->DoButtonLogic(&s_BtnOnlyEnabled, 0, &OnlyEnabledRect, BUTTONFLAG_LEFT) & 1)
			s_OnlyEnabled = !s_OnlyEnabled;

		// Falconia Koyu Lacivert & Altın Odaklı Arama Kutusu
		ColorRGBA DarkInputBg(0.040f, 0.050f, 0.085f, 1.0f);
		ColorRGBA BorderActive(0.94f, 0.78f, 0.40f, 1.0f);
		ColorRGBA BorderInactive(0.18f, 0.22f, 0.34f, 1.0f);
		ColorRGBA SearchBorder = s_SearchInput.IsActive() ? BorderActive : BorderInactive;

		CUIRect SearchTextRect, SearchIconRect;
		SearchRect.VSplitRight(24.0f, &SearchTextRect, &SearchIconRect);
		SearchTextRect.Margin(3.0f, &SearchTextRect);
		SearchTextRect.VSplitLeft(6.0f, nullptr, &SearchTextRect);

		Ui()->DoEditBox(&s_SearchInput, &SearchRect, 10.5f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &SearchBorder);

		const char *pSearchStr = s_SearchInput.GetString();
		if((!pSearchStr || pSearchStr[0] == '\0') && !s_SearchInput.IsActive())
		{
			TextRender()->TextColor(0.58f, 0.64f, 0.72f, 0.85f);
			Ui()->DoLabel(&SearchTextRect, "Ayar ara...", 10.5f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}

		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		TextRender()->TextColor(0.84f, 0.74f, 0.48f, 0.85f);
		Ui()->DoLabel(&SearchIconRect, FontIcon::MAGNIFYING_GLASS, 11.0f, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}
	else
	{
		InsideView.HSplitTop(4.0f, nullptr, &InsideView);
	}

	// 4. Scrollable Content Area
	static CScrollRegion s_WnklScrollRegion;
	static int s_PrevSubTab = -1;
	static int s_PrevOnlyEnabled = -1;
	static char s_aPrevSearch[64] = "";
	const char *pSearch = s_SearchInput.GetString();
	if(s_PrevSubTab != s_CurSubTab || s_PrevOnlyEnabled != s_OnlyEnabled || str_comp(s_aPrevSearch, pSearch) != 0)
	{
		s_WnklScrollRegion.Reset();
		s_PrevSubTab = s_CurSubTab;
		s_PrevOnlyEnabled = s_OnlyEnabled;
		str_copy(s_aPrevSearch, pSearch, sizeof(s_aPrevSearch));
	}

	vec2 ScrollOffset(0.0f, 0.0f);
	CScrollRegionParams ScrollParams;
	ScrollParams.m_ScrollUnit = 40.0f;
	ScrollParams.m_Flags = CScrollRegionParams::FLAG_CONTENT_STATIC_WIDTH;
	ScrollParams.m_ScrollbarMargin = 4.0f;
	s_WnklScrollRegion.Begin(&InsideView, &ScrollOffset, &ScrollParams);

	CUIRect Content = InsideView;
	Content.y += ScrollOffset.y;

	auto MatchesSearch = [&](const char *pText) -> bool
	{
		if(!pSearch || pSearch[0] == '\0') return true;
		return (str_find_nocase(pText, pSearch) != nullptr);
	};

	const char *pPendingHeaderTitle = nullptr;
	const char *pPendingHeaderSubtitle = nullptr;
	bool AnyItemRendered = false;

	auto FlushCategoryHeader = [&]()
	{
		if(!pPendingHeaderTitle)
			return;

		CUIRect H;
		float HHeight = pPendingHeaderSubtitle ? 28.0f : 20.0f;
		Content.HSplitTop(HHeight, &H, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(H);

		CUIRect TitleR, SubR;
		if(pPendingHeaderSubtitle)
		{
			H.HSplitTop(15.0f, &TitleR, &SubR);
			TextRender()->TextColor(0.96f, 0.82f, 0.44f, 1.0f);
			Ui()->DoLabel(&TitleR, pPendingHeaderTitle, 11.0f, TEXTALIGN_ML);
			TextRender()->TextColor(0.74f, 0.80f, 0.90f, 0.82f);
			Ui()->DoLabel(&SubR, pPendingHeaderSubtitle, 9.0f, TEXTALIGN_ML);
		}
		else
		{
			TextRender()->TextColor(0.96f, 0.82f, 0.44f, 1.0f);
			Ui()->DoLabel(&H, pPendingHeaderTitle, 10.5f, TEXTALIGN_ML);
		}
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		pPendingHeaderTitle = nullptr;
		pPendingHeaderSubtitle = nullptr;
	};

	auto DoCategoryHeader = [&](const char *pTitle, const char *pSubtitle = nullptr)
	{
		pPendingHeaderTitle = pTitle;
		pPendingHeaderSubtitle = pSubtitle;
	};

	// --- HARMONIC 3-TIER BADGE SYSTEM ---
	auto DrawModernBadge = [&](CUIRect &Row, const char *pBadge) {
		if(!pBadge || pBadge[0] == '\0')
			return;

		CUIRect BadgeRect;
		float BadgeW = TextRender()->TextWidth(8.5f, pBadge) + 10.0f;
		Row.VSplitLeft(BadgeW, &BadgeRect, &Row);
		Row.VSplitLeft(5.0f, nullptr, &Row);

		const bool IsRec = (str_comp(pBadge, "ONERILEN") == 0 || str_comp(pBadge, "ÖNERİLEN") == 0 || str_comp(pBadge, "POPULER") == 0 || str_comp(pBadge, "POPÜLER") == 0);
		const bool IsWarn = (str_comp(pBadge, "GÜVENLİK") == 0 || str_comp(pBadge, "GUVENLIK") == 0 || str_comp(pBadge, "GİZLİLİK") == 0 || str_comp(pBadge, "GIZLILIK") == 0 || str_comp(pBadge, "UYARI") == 0 || str_comp(pBadge, "KRİTİK") == 0);

		ColorRGBA BadgeBg, BadgeBorder, BadgeText;
		if(IsRec)
		{
			// 1. Önemli / Önerilenler: Yumuşak antik altın zemin + altın çerçeve
			BadgeBg = ColorRGBA(0.74f, 0.58f, 0.24f, 0.35f);
			BadgeBorder = ColorRGBA(0.92f, 0.78f, 0.38f, 0.70f);
			BadgeText = ColorRGBA(0.98f, 0.88f, 0.52f, 1.0f);
		}
		else if(IsWarn)
		{
			// 2. Uyarı / Güvenlik: Soluk sıcak amber / koyu bordo
			BadgeBg = ColorRGBA(0.48f, 0.16f, 0.18f, 0.45f);
			BadgeBorder = ColorRGBA(0.75f, 0.28f, 0.32f, 0.65f);
			BadgeText = ColorRGBA(0.96f, 0.72f, 0.74f, 0.95f);
		}
		else
		{
			// 3. Kategori etiketleri: Nötr koyu slate gri zemin + açık gri metin
			BadgeBg = ColorRGBA(0.12f, 0.16f, 0.25f, 0.65f);
			BadgeBorder = ColorRGBA(0.24f, 0.30f, 0.44f, 0.45f);
			BadgeText = ColorRGBA(0.76f, 0.82f, 0.92f, 0.85f);
		}

		BadgeRect.Draw(BadgeBg, IGraphics::CORNER_ALL, 3.0f);
		BadgeRect.DrawOutline(BadgeBorder);
		TextRender()->TextColor(BadgeText);
		Ui()->DoLabel(&BadgeRect, pBadge, 8.5f, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	};

	// --- MODERN FEATURE CARD (Title + Explanation + Status + Switch) ---
	auto DoModernFeatureCard = [&](const void *pId, const char *pTitle, const char *pDesc, int *pVal, const char *pBadge = nullptr)
	{
		if(s_OnlyEnabled && *pVal == 0) return;
		if(!MatchesSearch(pTitle) && !MatchesSearch(pDesc)) return;

		FlushCategoryHeader();
		AnyItemRendered = true;

		const float CardH = 38.0f;
		CUIRect Row;
		Content.HSplitTop(CardH, &Row, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseHovered(&Row);
		bool Active = (*pVal != 0);

		if(Active)
		{
			Row.Draw(Hovered ? ColorRGBA(0.16f, 0.19f, 0.29f, 0.95f) : ColorRGBA(0.10f, 0.125f, 0.195f, 0.92f), IGraphics::CORNER_ALL, 5.0f);
			Row.DrawOutline(ColorRGBA(0.86f, 0.70f, 0.32f, 0.48f));
			CUIRect Accent(Row.x, Row.y + 4.0f, 3.0f, Row.h - 8.0f);
			Accent.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.5f);
		}
		else
		{
			Row.Draw(Hovered ? ColorRGBA(0.11f, 0.14f, 0.22f, 0.88f) : ColorRGBA(0.060f, 0.075f, 0.125f, 0.75f), IGraphics::CORNER_ALL, 5.0f);
		}

		CUIRect TextPart, SwitchPart;
		Row.VSplitRight(84.0f, &TextPart, &SwitchPart);
		TextPart.VSplitLeft(10.0f, nullptr, &TextPart);

		CUIRect TitleRow, DescRow;
		TextPart.HSplitTop(20.0f, &TitleRow, &DescRow);

		DrawModernBadge(TitleRow, pBadge);

		TextRender()->TextColor(Active ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.85f, 0.84f, 0.90f, Hovered ? 1.0f : 0.85f));
		Ui()->DoLabel(&TitleRow, pTitle, 10.5f, TEXTALIGN_ML);

		TextRender()->TextColor(0.68f, 0.65f, 0.74f, 0.90f);
		Ui()->DoLabel(&DescRow, pDesc, 9.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// Switch with status label
		CUIRect StatusBadge, ToggleBox;
		SwitchPart.VSplitLeft(38.0f, &StatusBadge, &ToggleBox);

		if(Active)
		{
			TextRender()->TextColor(0.35f, 1.0f, 0.55f, 0.95f);
			Ui()->DoLabel(&StatusBadge, "ACIK", 9.0f, TEXTALIGN_MC);
		}
		else
		{
			TextRender()->TextColor(0.55f, 0.50f, 0.58f, 0.70f);
			Ui()->DoLabel(&StatusBadge, "KAPALI", 9.0f, TEXTALIGN_MC);
		}
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect Track(ToggleBox.x + 4.0f, ToggleBox.y + (ToggleBox.h - 13.0f) / 2.0f, 26.0f, 13.0f);
		Track.Draw(Active ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.5f);
		CUIRect Knob(Active ? Track.x + Track.w - 12.0f : Track.x + 1.0f, Track.y + 1.0f, 11.0f, 11.0f);
		Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, 5.5f);

		if(Ui()->DoButtonLogic(pId, 0, &Row, BUTTONFLAG_LEFT) & 1)
			*pVal = !(*pVal);
	};

	// --- MODERN BITMASK CARD ---
	auto DoModernBitmaskCard = [&](const void *pId, const char *pTitle, const char *pDesc, int *pVal, int Flag, const char *pBadge = nullptr)
	{
		bool Active = (*pVal & Flag) != 0;
		if(s_OnlyEnabled && !Active) return;
		if(!MatchesSearch(pTitle) && !MatchesSearch(pDesc)) return;

		FlushCategoryHeader();
		AnyItemRendered = true;

		const float CardH = 38.0f;
		CUIRect Row;
		Content.HSplitTop(CardH, &Row, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseHovered(&Row);

		if(Active)
		{
			Row.Draw(Hovered ? ColorRGBA(0.16f, 0.19f, 0.29f, 0.95f) : ColorRGBA(0.10f, 0.125f, 0.195f, 0.92f), IGraphics::CORNER_ALL, 5.0f);
			Row.DrawOutline(ColorRGBA(0.86f, 0.70f, 0.32f, 0.48f));
			CUIRect Accent(Row.x, Row.y + 4.0f, 3.0f, Row.h - 8.0f);
			Accent.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.5f);
		}
		else
		{
			Row.Draw(Hovered ? ColorRGBA(0.11f, 0.14f, 0.22f, 0.88f) : ColorRGBA(0.060f, 0.075f, 0.125f, 0.75f), IGraphics::CORNER_ALL, 5.0f);
		}

		CUIRect TextPart, SwitchPart;
		Row.VSplitRight(84.0f, &TextPart, &SwitchPart);
		TextPart.VSplitLeft(10.0f, nullptr, &TextPart);

		CUIRect TitleRow, DescRow;
		TextPart.HSplitTop(20.0f, &TitleRow, &DescRow);

		DrawModernBadge(TitleRow, pBadge);

		TextRender()->TextColor(Active ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.85f, 0.84f, 0.90f, Hovered ? 1.0f : 0.85f));
		Ui()->DoLabel(&TitleRow, pTitle, 10.5f, TEXTALIGN_ML);

		TextRender()->TextColor(0.68f, 0.65f, 0.74f, 0.90f);
		Ui()->DoLabel(&DescRow, pDesc, 9.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect StatusBadge, ToggleBox;
		SwitchPart.VSplitLeft(38.0f, &StatusBadge, &ToggleBox);

		if(Active)
		{
			TextRender()->TextColor(0.35f, 1.0f, 0.55f, 0.95f);
			Ui()->DoLabel(&StatusBadge, "ACIK", 9.0f, TEXTALIGN_MC);
		}
		else
		{
			TextRender()->TextColor(0.55f, 0.50f, 0.58f, 0.70f);
			Ui()->DoLabel(&StatusBadge, "KAPALI", 9.0f, TEXTALIGN_MC);
		}
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect Track(ToggleBox.x + 4.0f, ToggleBox.y + (ToggleBox.h - 13.0f) / 2.0f, 26.0f, 13.0f);
		Track.Draw(Active ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.5f);
		CUIRect Knob(Active ? Track.x + Track.w - 12.0f : Track.x + 1.0f, Track.y + 1.0f, 11.0f, 11.0f);
		Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, 5.5f);

		if(Ui()->DoButtonLogic(pId, 0, &Row, BUTTONFLAG_LEFT) & 1)
			*pVal ^= Flag;
	};

	// --- MODERN SLIDER CARD ---
	auto DoModernSliderCard = [&](const void *pId, const char *pTitle, const char *pDesc, int *pVal, int Min, int Max, const char *pFormat, const char *pBadge = nullptr)
	{
		if(s_OnlyEnabled) return;
		if(!MatchesSearch(pTitle) && !MatchesSearch(pDesc)) return;

		FlushCategoryHeader();
		AnyItemRendered = true;

		const float CardH = 44.0f;
		CUIRect Row;
		Content.HSplitTop(CardH, &Row, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseHovered(&Row);
		Row.Draw(Hovered ? ColorRGBA(0.11f, 0.14f, 0.22f, 0.90f) : ColorRGBA(0.060f, 0.075f, 0.125f, 0.78f), IGraphics::CORNER_ALL, 5.0f);
		if(Hovered)
			Row.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.40f));

		CUIRect UpperPart, DescRow;
		Row.HSplitTop(26.0f, &UpperPart, &DescRow);
		UpperPart.VSplitLeft(10.0f, nullptr, &UpperPart);
		DescRow.VSplitLeft(10.0f, nullptr, &DescRow);

		CUIRect TitlePart, SliderPart;
		UpperPart.VSplitMid(&TitlePart, &SliderPart, 10.0f);

		DrawModernBadge(TitlePart, pBadge);

		char aValBuf[128];
		str_format(aValBuf, sizeof(aValBuf), pFormat, pTitle, *pVal);
		TextRender()->TextColor(0.95f, 0.92f, 0.96f, 1.0f);
		Ui()->DoLabel(&TitlePart, aValBuf, 10.5f, TEXTALIGN_ML);

		TextRender()->TextColor(0.68f, 0.65f, 0.74f, 0.90f);
		Ui()->DoLabel(&DescRow, pDesc, 9.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		SliderPart.VSplitRight(10.0f, &SliderPart, nullptr);
		const float TrackH = 6.0f;
		CUIRect Track(SliderPart.x, SliderPart.y + (SliderPart.h - TrackH) / 2.0f, SliderPart.w, TrackH);
		Track.Draw(ColorRGBA(0.12f, 0.15f, 0.24f, 0.95f), IGraphics::CORNER_ALL, 3.0f);

		float Range = (Max > Min) ? (float)(Max - Min) : 1.0f;
		float Frac = std::clamp((float)(*pVal - Min) / Range, 0.0f, 1.0f);
		CUIRect Fill(Track.x, Track.y, Track.w * Frac, Track.h);
		Fill.Draw(ColorRGBA(0.88f, 0.72f, 0.34f, 1.0f), IGraphics::CORNER_ALL, 3.0f);

		const float KnobSize = 12.0f;
		CUIRect Knob(Track.x + Track.w * Frac - KnobSize / 2.0f, SliderPart.y + (SliderPart.h - KnobSize) / 2.0f, KnobSize, KnobSize);
		Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, KnobSize / 2.0f);

		if(Ui()->MouseHovered(&SliderPart) && Ui()->MouseButtonClicked(0))
			Ui()->SetActiveItem(pId);
		if(Ui()->CheckActiveItem(pId))
		{
			if(!Ui()->MouseButton(0))
				Ui()->SetActiveItem(nullptr);
			else if(Track.w > 0.0f)
			{
				float NewFrac = std::clamp((Ui()->MouseX() - Track.x) / Track.w, 0.0f, 1.0f);
				*pVal = Min + (int)(NewFrac * (Max - Min) + 0.5f);
			}
		}
	};

	// --- MODERN SELECTOR CARD (MULTI-OPTIONS) ---
	auto DoModernSelectorCard = [&](const void *pId, const char *pTitle, const char *pDesc, int *pVal, const char * const *ppOptions, int NumOptions, const char *pBadge = nullptr, bool ActiveIsNonZero = false)
	{
		if(s_OnlyEnabled && (!ActiveIsNonZero || *pVal == 0)) return;
		if(!MatchesSearch(pTitle) && !MatchesSearch(pDesc)) return;

		FlushCategoryHeader();
		AnyItemRendered = true;

		const float CardH = 42.0f;
		CUIRect Row;
		Content.HSplitTop(CardH, &Row, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseHovered(&Row);
		Row.Draw(Hovered ? ColorRGBA(0.11f, 0.14f, 0.22f, 0.90f) : ColorRGBA(0.060f, 0.075f, 0.125f, 0.78f), IGraphics::CORNER_ALL, 5.0f);
		if(Hovered)
			Row.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.40f));

		float OptsPartWidth = maximum(200.0f, (float)NumOptions * 56.0f);
		if(OptsPartWidth > Row.w * 0.55f)
			OptsPartWidth = Row.w * 0.55f;
		CUIRect TextPart, OptsPart;
		Row.VSplitRight(OptsPartWidth, &TextPart, &OptsPart);
		TextPart.VSplitLeft(10.0f, nullptr, &TextPart);

		CUIRect TitleRow, DescRow;
		TextPart.HSplitTop(22.0f, &TitleRow, &DescRow);

		DrawModernBadge(TitleRow, pBadge);

		TextRender()->TextColor(0.95f, 0.92f, 0.96f, 1.0f);
		Ui()->DoLabel(&TitleRow, pTitle, 10.5f, TEXTALIGN_ML);
		TextRender()->TextColor(0.68f, 0.65f, 0.74f, 0.90f);
		Ui()->DoLabel(&DescRow, pDesc, 9.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		OptsPart.Margin(6.0f, &OptsPart);
		float OptW = OptsPart.w / (float)NumOptions;
		for(int i = 0; i < NumOptions; ++i)
		{
			CUIRect OptRect(OptsPart.x + (float)i * OptW, OptsPart.y, OptW - 4.0f, OptsPart.h);
			bool IsSelected = (*pVal == i);
			bool OptHover = Ui()->MouseHovered(&OptRect);

			if(IsSelected)
			{
				OptRect.Draw(ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f), IGraphics::CORNER_ALL, 4.0f);
				CUIRect AccentLine;
				OptRect.HSplitBottom(1.5f, nullptr, &AccentLine);
				AccentLine.Draw(ColorRGBA(1.0f, 0.90f, 0.60f, 1.0f), IGraphics::CORNER_B, 1.0f);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
			}
			else
			{
				OptRect.Draw(OptHover ? ColorRGBA(0.20f, 0.25f, 0.38f, 0.88f) : ColorRGBA(0.095f, 0.115f, 0.180f, 0.75f), IGraphics::CORNER_ALL, 4.0f);
				TextRender()->TextColor(0.82f, 0.86f, 0.94f, OptHover ? 1.0f : 0.85f);
			}

			Ui()->DoLabel(&OptRect, ppOptions[i], 9.0f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			const void *pOptId = (const char *)pId + i;
			if(Ui()->DoButtonLogic(pOptId, 0, &OptRect, BUTTONFLAG_LEFT) & 1)
			{
				*pVal = i;
			}
		}
	};

	// --- MODERN COLOR CARD ---
	auto DoModernColorCard = [&](const void *pId, const char *pTitle, const char *pDesc, unsigned int *pColorVal, bool Alpha = true, const char *pBadge = nullptr)
	{
		if(s_OnlyEnabled) return;
		if(!MatchesSearch(pTitle) && !MatchesSearch(pDesc)) return;

		FlushCategoryHeader();
		AnyItemRendered = true;

		const float CardH = 42.0f;
		CUIRect Row;
		Content.HSplitTop(CardH, &Row, &Content);
		Content.HSplitTop(3.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseHovered(&Row);
		Row.Draw(Hovered ? ColorRGBA(0.11f, 0.14f, 0.22f, 0.90f) : ColorRGBA(0.060f, 0.075f, 0.125f, 0.78f), IGraphics::CORNER_ALL, 5.0f);
		if(Hovered)
			Row.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.40f));

		CUIRect TextPart, ColorPart;
		Row.VSplitRight(60.0f, &TextPart, &ColorPart);
		TextPart.VSplitLeft(10.0f, nullptr, &TextPart);

		CUIRect TitleRow, DescRow;
		TextPart.HSplitTop(22.0f, &TitleRow, &DescRow);

		DrawModernBadge(TitleRow, pBadge);

		TextRender()->TextColor(0.95f, 0.92f, 0.96f, 1.0f);
		Ui()->DoLabel(&TitleRow, pTitle, 10.5f, TEXTALIGN_ML);
		TextRender()->TextColor(0.68f, 0.65f, 0.74f, 0.90f);
		Ui()->DoLabel(&DescRow, pDesc, 9.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		ColorPart.Margin(8.0f, &ColorPart);
		DoButton_ColorPicker(&ColorPart, pColorVal, Alpha);
	};

	// =========================================================================
	// SUBTAB 0: ONE CIKANLAR (HIZLI BASLANGIC)
	// =========================================================================
	if(s_CurSubTab == 0)
	{
		// Welcome banner for beginners
		if(!s_OnlyEnabled && (!pSearch || pSearch[0] == '\0'))
		{
			AnyItemRendered = true;
			CUIRect Banner;
			Content.HSplitTop(42.0f, &Banner, &Content);
			Content.HSplitTop(6.0f, nullptr, &Content);
			s_WnklScrollRegion.AddRect(Banner);

			Banner.Draw(ColorRGBA(0.74f, 0.58f, 0.24f, 0.18f), IGraphics::CORNER_ALL, 6.0f);
			Banner.DrawOutline(ColorRGBA(0.88f, 0.72f, 0.34f, 0.52f));
			CUIRect BannerIcon, BannerText;
			Banner.VSplitLeft(40.0f, &BannerIcon, &BannerText);
			TextRender()->TextColor(0.98f, 0.86f, 0.48f, 1.0f);
			RenderFontIcon(BannerIcon, FontIcon::STAR, 16.0f, TEXTALIGN_MC);

			CUIRect BannerT, BannerD;
			BannerText.HSplitTop(22.0f, &BannerT, &BannerD);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
			Ui()->DoLabel(&BannerT, "Yeni Baslayanlar Icin Onerilen Hizli Ayarlar", 11.0f, TEXTALIGN_ML);
			TextRender()->TextColor(0.85f, 0.80f, 0.88f, 0.95f);
			Ui()->DoLabel(&BannerD, "En cok kullanilan ve oyunu kolaylastiran ozellikleri buradan tek tikla acip kapatabilirsiniz.", 9.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}

		DoCategoryHeader("TEMEL MEKANIK VE GECIKME AZALTICILAR", "Hareketi ve vurus tepkisini aninda iyilestiren temel sistemler");
		static int s_IdHeroSnapTap, s_IdHeroFastInput, s_IdHeroDebounce, s_IdHeroAntiPing;
		DoModernFeatureCard(&s_IdHeroSnapTap, "Snap Tap (SOCD Yon Onceligi)", "A ve D tuslarina ayni anda basildiginda takilmayi onler, son basilan yone gider.", &g_Config.m_WnklSnapTap, "ONERILEN");
		DoModernFeatureCard(&s_IdHeroFastInput, "Hizli Girdi Motoru (Fast Inputs)", "Girdi gecikmesini sifira indirir, tuslara bastiginiz an tepki verir.", &g_Config.m_TcFastInput, "ONERILEN");
		DoModernFeatureCard(&s_IdHeroDebounce, "Sub-tick Tus Korumasi (Debounce)", "Hizli tus basimlarinda klavyedeki mikro gecikmeyi ve takilmayi engeller.", &g_Config.m_WnklInputDebounce, "PERFORMANS");
		DoModernFeatureCard(&s_IdHeroAntiPing, "Gelismis Anti-Ping (Ping Yumusatma)", "Yuksek ping durumlarinda diger oyuncularin hareketlerini puruzsuzlestirir.", &g_Config.m_TcAntiPingImproved, "BAGLANTI");

		DoCategoryHeader("GORSEL VE OYUN ALANI KOLAYLIKLARI", "Haritayi ve rakipleri daha net gormenizi saglayan yardimcilar");
		static int s_IdHeroRadar, s_IdHeroHitbox, s_IdHeroFreezeHud, s_IdHeroHideFlakes, s_IdHeroAntiQuit, s_IdHeroAutoLock;
		DoModernFeatureCard(&s_IdHeroRadar, "Oyuncu Radari (Player Radar)", "Ekran disinda kalan takim arkadaslarinin yonunu ve mesafesini gosterir.", &g_Config.m_ClShowhudPlayerRadar, "KOLAYLIK");
		DoModernFeatureCard(&s_IdHeroFreezeHud, "Donmus Takim Sayaci (Freeze HUD)", "Ekranin ust kisminda donmus ve canli takim arkadaslarinin sayisini gosterir.", &g_Config.m_TcShowFrozenHud, "DDRACE");
		DoModernFeatureCard(&s_IdHeroHitbox, "Gercek Hitbox Gosterimi", "Tee'lerin asil carpisma ve hasar alanini seffaf cemberle gosterir.", &g_Config.m_TcShowPlayerHitBoxes, "FAYDALI");
		DoModernBitmaskCard(&s_IdHeroHideFlakes, "Donma Parcaciklarini Gizle", "Gereksiz donma efektlerini kapatarak gorusu netlestirir ve FPS artirir.", &g_Config.m_WnklHideEffects, CWnklClient::HIDE_EFFECT_FREEZE_FLAKES, "FPS");
		DoModernFeatureCard(&s_IdHeroAntiQuit, "Yanlislikla Cikmayi Onle (Anti-Quit)", "Oyundayken ESC veya yanlis tusa bastiginda onay penceresi acar.", &g_Config.m_WnklAntiQuit, "GUVENLIK");
		DoModernFeatureCard(&s_IdHeroAutoLock, "Otomatik Takim Kilidi (Auto Team Lock)", "Takima girdiginde yabancilarin girmesini onlemek icin takimi kilitler.", &g_Config.m_WnklAutoTeamLock, "TAKIM");

		DoCategoryHeader("SES VE ILETISIM", "Dahili sesli sohbet ve oyun atmosferi");
		static int s_IdHeroVoice, s_IdHeroMusic;
		DoModernFeatureCard(&s_IdHeroVoice, "Dahili Sesli Sohbet (Voice Chat)", "Oyun icinden takim arkadaslarinla bas-konus ile sesli konusmani saglar.", &g_Config.m_WnklVoiceChatEnable, "SOSYAL");
		DoModernFeatureCard(&s_IdHeroMusic, "Canli Muzik Calar HUD (Falconia Music)", "Calan sarkiyi ve es zamanli kayan sozleri (lyrics) ekranda gosterir.", &g_Config.m_WnklMusicPlayer, "MEDYA");
	}
	// =========================================================================
	// SUBTAB 1: OYNANIS (GAMEPLAY & INPUTS)
	// =========================================================================
	else if(s_CurSubTab == 1)
	{
		DoCategoryHeader("HIZLI GIRDI MOTORU VE SNAP TAP", "Falconia ozel girdi protokolleri");
		const bool FastInputsActive = (g_Config.m_WnklInputs != WNKL_INPUTS_OFF || g_Config.m_TcFastInput != 0);
		const bool FastInputsMatches = MatchesSearch("Inputs") || MatchesSearch("Fast") || MatchesSearch("Best") || MatchesSearch("Saiko") || MatchesSearch("Delta") || MatchesSearch("Cloud") || MatchesSearch("Prediction") || MatchesSearch("Sub-Tick") || MatchesSearch("Auto margin") || MatchesSearch("Hizli Girdi");
		if((!s_OnlyEnabled || FastInputsActive) && FastInputsMatches)
		{
			FlushCategoryHeader();
			AnyItemRendered = true;
			const float PrevY = Content.y;
			RenderFastInputsSection(this, Ui(), Content);
			s_WnklScrollRegion.AddRect(CUIRect(Content.x, PrevY, Content.w, maximum(0.0f, Content.y - PrevY)));
			Content.HSplitTop(6.0f, nullptr, &Content);
		}

		const bool SnapTapActive = (g_Config.m_WnklSnapTap != 0);
		const bool SnapTapMatches = MatchesSearch("Snap Tap") || MatchesSearch("SOCD");
		if((!s_OnlyEnabled || SnapTapActive) && SnapTapMatches)
		{
			FlushCategoryHeader();
			AnyItemRendered = true;
			const float PrevY = Content.y;
			RenderSnapTapSection(this, Ui(), Content);
			s_WnklScrollRegion.AddRect(CUIRect(Content.x, PrevY, Content.w, maximum(0.0f, Content.y - PrevY)));
			Content.HSplitTop(6.0f, nullptr, &Content);
		}

		DoCategoryHeader("GELISMIS DONANIM VE TUS FILTRELERI");
		static int s_IdInputDebounce;
		DoModernFeatureCard(&s_IdInputDebounce, "Girdi Debounce (Sub-tick Tus Korumasi)", "Hizli tus basimlarinda klavyedeki mikro gecikmeyi ve takilmayi engeller.", &g_Config.m_WnklInputDebounce, "GIRDI");

		DoCategoryHeader("OZEL MODLAR VE OYNANIS MEKANIKLERI");
		static int s_IdGoresMode, s_IdBlockAware, s_IdFocusMode, s_IdCopyWorld, s_IdGameSounds;
		DoModernFeatureCard(&s_IdGoresMode, "Gores Modu (Kan ve Parcalanma)", "Vuruslarda nostaljik kan ve parcalanma efektlerini etkinlestirir.", &g_Config.m_GoresMode, "EFEKT");
		DoModernFeatureCard(&s_IdBlockAware, "Block Awareness (Engel Farkindaligi)", "Blok savaslarinda tehlikeli durumlari ve mesafeyi fark etmeni saglar.", &g_Config.m_BlockAwareness);
		DoModernFeatureCard(&s_IdFocusMode, "Focus Mode (Odaklanma Modu)", "Oyun esnasinda dikkat dagitan bazi gorsel ogeleri gecici gizler.", &g_Config.m_FocusMode);
		DoModernFeatureCard(&s_IdCopyWorld, "Kopya Dunya Simulasyonu", "Harita fizigini ve katmanlarini yerel ortamda simule eder.", &g_Config.m_CopyWorld);
		DoModernFeatureCard(&s_IdGameSounds, "Ekstra Oynanis Sesleri", "Vurus ve etkilesimlerde zenginlestirilmis ses efektlerini acar.", &g_Config.m_GameplaySounds);

		DoCategoryHeader("KONTROL VE KAMERA AYARLARI");
		static int s_IdLimitMouse, s_IdScaleMouse, s_IdHammerRot;
		DoModernFeatureCard(&s_IdLimitMouse, "Fareyi Ekranla Sinirla", "Pencereli ekranda imlecin oyun penceresinden disari kacmasini engeller.", &g_Config.m_TcLimitMouseToScreen);
		DoModernFeatureCard(&s_IdHammerRot, "Cekic Imlecle Donsun", "Cekicin baktigin fare acisina dogru donerek estetik gorunmesini saglar.", &g_Config.m_TcHammerRotatesWithCursor);
		DoModernFeatureCard(&s_IdScaleMouse, "Mesafe Bazli Fare Hassasiyeti", "Tee ile imlec arasindaki mesafeye gore hassasiyeti olcekler.", &g_Config.m_TcScaleMouseDistance);
	}
	// =========================================================================
	// SUBTAB 2: GORSELLER (VISUALS & HUD)
	// =========================================================================
	else if(s_CurSubTab == 2)
	{
		DoCategoryHeader("MODERN ARAYUZ VE BILGI GOSTERGELERI", "Modern Falconia HUD tasarimlari ve gostergeler");
		static int s_IdModUiInterface, s_IdModUiFps, s_IdModUiTimer, s_IdStatusBar, s_IdSplits, s_IdMiniDebug, s_IdCenter, s_IdChatBg, s_IdUiScale;
		DoModernBitmaskCard(&s_IdModUiInterface, "Modern Oyun Arayuzu (Falconia HUD)", "Minimalist ve modern oyun arayuzu temasini aktif eder.", &g_Config.m_WnklModernUi, CWnklClient::MODERN_UI_GAME_INTERFACE, "MODERN");
		DoModernBitmaskCard(&s_IdModUiFps, "Modern FPS & Ping Karti", "Ekran kosesinde zarif ve okunakli FPS ve Ping gostergesini acar.", &g_Config.m_WnklModernUi, CWnklClient::MODERN_UI_FPS_PING, "HUD");
		DoModernBitmaskCard(&s_IdModUiTimer, "Modern Yaris Sayaci", "DDRace sure sayacini modern kart seklinde gosterir.", &g_Config.m_WnklModernUi, CWnklClient::MODERN_UI_RACE_TIMER, "DDRACE");
		DoModernFeatureCard(&s_IdStatusBar, "Durum Cubugu (Status Bar)", "Ekranin altinda saat, ping ve koordinat seridini gosterir.", &g_Config.m_TcStatusBar);
		DoModernFeatureCard(&s_IdSplits, "Canli Checkpoint Sayaci (LiveSplits)", "Yaris haritalarinda checkpoint surelerini canli olarak kiyaslar.", &g_Config.m_ClShowSplits);
		DoModernFeatureCard(&s_IdMiniDebug, "Mini Pozisyon & Aci Gostergesi", "Anlik koordinat ve nisan acisini ekran kenarinda gosterir.", &g_Config.m_TcMiniDebug);
		DoModernFeatureCard(&s_IdCenter, "Merkez Cizgileri (Show Center)", "Karakterin tam merkez noktasina ince kilavuz cizgileri ceker.", &g_Config.m_TcShowCenter);
		DoModernFeatureCard(&s_IdChatBg, "Sohbet Girisi Arka Plan Kutusu", "Sohbet yazarken metin kutusunun arkasina koyu zemin ekler.", &g_Config.m_ClChatInputBackground);
		DoModernSliderCard(&s_IdUiScale, "Falconia Arayuz Olcegi", "Falconia ozel arayuz bilesenlerinin genel boyutunu ayarlar.", &g_Config.m_WnklUiScale, 50, 100, "%s: %d%%");

		DoCategoryHeader("PERFORMANS VE GORUS (FPS ARTIRMA)", "Gereksiz efektleri kapatip gorus alanini acma");
		static int s_IdPerfPreset, s_IdFpsLimit, s_IdTexQuality, s_IdBgKeepalive, s_IdSafeArea;
		{
			static const char *const s_apPresetLabels[] = {"Ozel", "Patates", "Dusuk", "Orta", "Yuksek"};
			int PresetVal = std::clamp(g_Config.m_ClAndroidPerfPreset, 0, 4);
			const int OldPreset = PresetVal;
			DoModernSelectorCard(&s_IdPerfPreset, "Mobil / Performans Profili", "Tek tikla FPS, partikul, detay ve doku kalitesini cihazina gore optimize eder.", &PresetVal, s_apPresetLabels, 5, "MOBIL", true);
			if(PresetVal != OldPreset)
			{
				ApplyAndroidPerfPreset(static_cast<EAndroidPerfPreset>(PresetVal));
			}

			static const char *const s_apFpsLabels[] = {"30", "60", "90", "120", "Sinirsiz"};
			static constexpr int s_aFpsValues[] = {30, 60, 90, 120, 0};
			int FpsIdx = 4;
			if(g_Config.m_GfxRefreshRate == 30)
				FpsIdx = 0;
			else if(g_Config.m_GfxRefreshRate == 60)
				FpsIdx = 1;
			else if(g_Config.m_GfxRefreshRate == 90)
				FpsIdx = 2;
			else if(g_Config.m_GfxRefreshRate == 120)
				FpsIdx = 3;
			const int OldFpsIdx = FpsIdx;
			DoModernSelectorCard(&s_IdFpsLimit, "Hizli FPS Kilidi (Frame Pacing)", "Ekran yenileme hizina (60/90/120 Hz) uyumlu kare siniri uygular.", &FpsIdx, s_apFpsLabels, 5, "FPS", true);
			if(FpsIdx != OldFpsIdx)
			{
				ApplyAndroidFpsLimit(s_aFpsValues[FpsIdx]);
			}

			static const char *const s_apTexLabels[] = {"Dusuk", "Orta", "Yuksek"};
			DoModernSelectorCard(&s_IdTexQuality, "Doku Kalitesi (VRAM / RAM)", "Buyuk harita ve skin dokularini olceklendirerek RAM tasarrufu saglar (yeniden baslatmada tam uygulanir).", &g_Config.m_GfxTextureQuality, s_apTexLabels, 3, "RAM", true);
		}
		DoModernFeatureCard(&s_IdBgKeepalive, "Arka Plan Ag Korumasi (Android)", "Uygulama arka plana alindiginda sunucu baglantisini canli tutmaya calisir.", &g_Config.m_ClAndroidBgKeepalive, "MOBIL");
		DoModernFeatureCard(&s_IdSafeArea, "Centik & Delik Guvenli Alani", "Dokunmatik kontrolleri ve HUD kenarlarini ekran centiklerinden uzak tutar.", &g_Config.m_ClTouchSafeArea, "MOBIL");

		static int s_IdHideFlakes, s_IdHideHammer, s_IdHideJumps, s_IdTinyTees, s_IdWhiteFeet, s_IdMovTiles, s_IdCursorScale;
		DoModernBitmaskCard(&s_IdHideFlakes, "Donma Parcaciklarini Gizle (Flakes)", "Ekrandaki kar ve buz tanelerini kapatip FPS'i artirir.", &g_Config.m_WnklHideEffects, CWnklClient::HIDE_EFFECT_FREEZE_FLAKES, "FPS");
		DoModernBitmaskCard(&s_IdHideHammer, "Cekic Vurus Parlamasini Gizle", "Cekic vuruldugunda cikan beyaz isik parlamasini kapatir.", &g_Config.m_WnklHideEffects, CWnklClient::HIDE_EFFECT_HAMMER_HITS, "FPS");
		DoModernBitmaskCard(&s_IdHideJumps, "Ziplama Duman Efektini Gizle", "Tee zipladiginda ayak altindan cikan duman bulutunu kapatir.", &g_Config.m_WnklHideEffects, CWnklClient::HIDE_EFFECT_JUMPS, "FPS");
		DoModernFeatureCard(&s_IdTinyTees, "Minik Tee'ler (Tiny Tees)", "Oyuncularin boyutunu kuculterek harita gorusunu genisletir.", &g_Config.m_TcTinyTees, "GORUS");
		DoModernFeatureCard(&s_IdWhiteFeet, "Belirgin Beyaz Ayaklar", "Tee'lerin ayaklarini temiz beyaz renkte cizerek gorunurlugu artirir.", &g_Config.m_TcWhiteFeet);
		DoModernFeatureCard(&s_IdMovTiles, "Hareketli Karolar (Moving Tiles)", "Hareket eden lazer ve bloklarin nereye gidecegini gosterir.", &g_Config.m_TcMovingTilesEntities);
		DoModernSliderCard(&s_IdCursorScale, "Fare Imleci Boyutu", "Oyun ici imlecin buyuklugunu ayarlar.", &g_Config.m_TcCursorScale, 50, 200, "%s: %d%%");

		DoCategoryHeader("OZEL ARKA PLAN (FALCONIA TEMA)");
		{
			auto &BgMgr = GameClient()->m_WnklModClient.m_Background;
			BgMgr.AutoRefresh();

			const bool HasCustomBg = (g_Config.m_WnklBackground[0] != '\0');
			const auto &vBgFiles = BgMgr.GetFiles();
			const bool SectionMatches = MatchesSearch("Ozel Arka Plan") || MatchesSearch("Falconia Tema") || MatchesSearch("Arkaplan") || (HasCustomBg && MatchesSearch(g_Config.m_WnklBackground));

			if(!s_OnlyEnabled)
			{
				bool AnyFileMatches = false;
				for(const auto &File : vBgFiles)
				{
					if(MatchesSearch(File.c_str()))
					{
						AnyFileMatches = true;
						break;
					}
				}

				if(SectionMatches || AnyFileMatches)
				{
					FlushCategoryHeader();
					AnyItemRendered = true;

					CUIRect BgRow;
					Content.HSplitTop(24.0f, &BgRow, &Content);
					Content.HSplitTop(3.0f, nullptr, &Content);
					s_WnklScrollRegion.AddRect(BgRow);

					char aBgStatus[128];
					str_format(aBgStatus, sizeof(aBgStatus), "Aktif Arkaplan: %s", HasCustomBg ? g_Config.m_WnklBackground : "Varsayilan Tema");
					TextRender()->TextColor(0.96f, 0.84f, 0.48f, 0.95f);
					Ui()->DoLabel(&BgRow, aBgStatus, 10.5f, TEXTALIGN_ML);
					TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

					CUIRect BgBtnRow;
					Content.HSplitTop(26.0f, &BgBtnRow, &Content);
					Content.HSplitTop(4.0f, nullptr, &Content);
					s_WnklScrollRegion.AddRect(BgBtnRow);

					CUIRect OpenFolderBtn, ResetBgBtn;
					BgBtnRow.VSplitMid(&OpenFolderBtn, &ResetBgBtn, 8.0f);

					static int s_IdOpenBgFolder, s_IdResetBg;
					OpenFolderBtn.Draw(Ui()->MouseHovered(&OpenFolderBtn) ? ColorRGBA(0.86f, 0.70f, 0.32f, 0.95f) : ColorRGBA(0.72f, 0.56f, 0.22f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
					Ui()->DoLabel(&OpenFolderBtn, "AppData/DDNet/arkaplan Klasorunu Ac", 10.0f, TEXTALIGN_MC);
					if(Ui()->DoButtonLogic(&s_IdOpenBgFolder, 0, &OpenFolderBtn, BUTTONFLAG_LEFT) & 1)
					{
						BgMgr.OpenFolder();
					}

					ResetBgBtn.Draw(Ui()->MouseHovered(&ResetBgBtn) ? ColorRGBA(0.24f, 0.30f, 0.44f, 0.92f) : ColorRGBA(0.16f, 0.20f, 0.32f, 0.88f), IGraphics::CORNER_ALL, 4.0f);
					Ui()->DoLabel(&ResetBgBtn, "Varsayilana Sifirla", 10.0f, TEXTALIGN_MC);
					if(Ui()->DoButtonLogic(&s_IdResetBg, 0, &ResetBgBtn, BUTTONFLAG_LEFT) & 1)
					{
						g_Config.m_WnklBackground[0] = '\0';
						BgMgr.Unload();
						GameClient()->ConfigManager()->Save();
					}

					static std::vector<int> s_vCatBgBtnIds;
					if(s_vCatBgBtnIds.size() < vBgFiles.size())
						s_vCatBgBtnIds.resize(vBgFiles.size());
					for(size_t fi = 0; fi < vBgFiles.size(); ++fi)
					{
						if(!SectionMatches && !MatchesSearch(vBgFiles[fi].c_str()))
							continue;

						CUIRect FileRow;
						Content.HSplitTop(24.0f, &FileRow, &Content);
						Content.HSplitTop(3.0f, nullptr, &Content);
						s_WnklScrollRegion.AddRect(FileRow);

						bool IsCurrent = (str_comp(g_Config.m_WnklBackground, vBgFiles[fi].c_str()) == 0);
						bool Hovered = Ui()->MouseHovered(&FileRow);
						ColorRGBA Col = IsCurrent ? ColorRGBA(0.74f, 0.58f, 0.24f, 0.94f) : (Hovered ? ColorRGBA(0.20f, 0.25f, 0.38f, 0.90f) : ColorRGBA(0.095f, 0.115f, 0.180f, 0.85f));
						FileRow.Draw(Col, IGraphics::CORNER_ALL, 4.0f);

						char aLabel[256];
						str_format(aLabel, sizeof(aLabel), "%s%s", IsCurrent ? "[Aktif] " : "", vBgFiles[fi].c_str());
						Ui()->DoLabel(&FileRow, aLabel, 10.0f, TEXTALIGN_MC);
						if(Ui()->DoButtonLogic(&s_vCatBgBtnIds[fi], 0, &FileRow, BUTTONFLAG_LEFT) & 1)
						{
							if(BgMgr.LoadBackground(vBgFiles[fi].c_str()))
							{
								str_copy(g_Config.m_WnklBackground, vBgFiles[fi].c_str(), sizeof(g_Config.m_WnklBackground));
								GameClient()->ConfigManager()->Save();
							}
						}
					}
				}
			}
			else if(HasCustomBg && SectionMatches)
			{
				FlushCategoryHeader();
				AnyItemRendered = true;

				CUIRect ActiveBgRow, LabelPart, ResetPart;
				Content.HSplitTop(26.0f, &ActiveBgRow, &Content);
				Content.HSplitTop(3.0f, nullptr, &Content);
				s_WnklScrollRegion.AddRect(ActiveBgRow);

				ActiveBgRow.Draw(ColorRGBA(0.74f, 0.58f, 0.24f, 0.94f), IGraphics::CORNER_ALL, 4.0f);
				ActiveBgRow.VSplitRight(120.0f, &LabelPart, &ResetPart);

				char aLabel[256];
				str_format(aLabel, sizeof(aLabel), "[Aktif] %s", g_Config.m_WnklBackground);
				Ui()->DoLabel(&LabelPart, aLabel, 10.0f, TEXTALIGN_MC);

				static int s_IdActiveResetBg;
				ResetPart.Margin(2.0f, &ResetPart);
				ResetPart.Draw(Ui()->MouseHovered(&ResetPart) ? ColorRGBA(0.24f, 0.30f, 0.44f, 0.95f) : ColorRGBA(0.16f, 0.20f, 0.32f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
				Ui()->DoLabel(&ResetPart, "Kaldir", 9.5f, TEXTALIGN_MC);
				if(Ui()->DoButtonLogic(&s_IdActiveResetBg, 0, &ResetPart, BUTTONFLAG_LEFT) & 1)
				{
					g_Config.m_WnklBackground[0] = '\0';
					BgMgr.Unload();
					GameClient()->ConfigManager()->Save();
				}
			}
		}
	}
	// =========================================================================
	// SUBTAB 3: EFEKTLER (VFX)
	// =========================================================================
	else if(s_CurSubTab == 3)
	{
		static const char *const s_apVfxModes[] = {
			"Klasik",
			"Prizma",
			"Nabiz",
			"Kristal"
		};
		static const char *const s_apHookModes[] = {
			"Varsayilan",
			"Gokkusagi",
			"Ates / Lav",
			"Yildirim",
			"Kozmik"
		};
		static const char *const s_apWeatherModes[] = {
			"Kapali",
			"Kar Yagisi",
			"Yagmur",
			"Yildizlar"
		};
		static const char *const s_apKeystrokesThemes[] = {
			"Klasik Koyu",
			"Siber Neon",
			"RGB Prizma",
			"Karbon Altin"
		};
		static const char *const s_apParticleShapes[] = {
			"Kup",
			"Kalp",
			"Karisik"
		};
		static const char *const s_apParticleColorModes[] = {
			"Ozel",
			"Gokkusagi",
			"Rastgele"
		};

		// 1. Silah Isima & Parilti VFX
		DoCategoryHeader("SILAH ISIMA VE PARILTI VFX (WEAPON GLOW)", "Lazer, pompali ve roket icin neon parilti ve kristal yayilim efektleri");
		static int s_IdLaserGlow, s_IdLaserPower, s_IdLaserMode, s_IdLaserCol;
		DoModernFeatureCard(&s_IdLaserGlow, "Lazer Pariltisi (Laser Glow)", "Lazer tufeginin isini etrafinda neon ve kristal yayilim (bloom) olusturur.", &g_Config.m_WnklModLaserGlow, "VFX");
		if(g_Config.m_WnklModLaserGlow)
		{
			DoModernSliderCard(&s_IdLaserPower, "  Lazer Parilti Gucu", "Lazerin yaydigi isigin parlaklik siddeti.", &g_Config.m_WnklModLaserGlowPower, 1, 100, "%s: %d%%");
			DoModernSelectorCard(&s_IdLaserMode, "  Lazer Parilti Stili", "Klasik neon, prizmatik gokkusagi, nabiz veya parildayan kristal stili.", &g_Config.m_WnklModLaserGlowMode, s_apVfxModes, 4, "STIL");
			DoModernColorCard(&s_IdLaserCol, "  Ozel Lazer Rengi", "0 secilirse oyun ici varsayilan lazer rengi kullanilir.", &g_Config.m_WnklModLaserGlowColor, false, "RENK");
		}

		static int s_IdShotgunGlow, s_IdShotgunPower, s_IdShotgunMode, s_IdShotgunCol;
		DoModernFeatureCard(&s_IdShotgunGlow, "Pompali Pariltisi (Shotgun Glow)", "Pompali sacmalarinin etrafinda parlak isik kuresi acar.", &g_Config.m_WnklModShotgunGlow, "VFX");
		if(g_Config.m_WnklModShotgunGlow)
		{
			DoModernSliderCard(&s_IdShotgunPower, "  Pompali Parilti Gucu", "Pompali sacmalarinin yaydigi isik seviyesi.", &g_Config.m_WnklModShotgunGlowPower, 1, 100, "%s: %d%%");
			DoModernSelectorCard(&s_IdShotgunMode, "  Pompali Stili", "Pompali mermilerinin isima efekti.", &g_Config.m_WnklModShotgunGlowMode, s_apVfxModes, 4, "STIL");
			DoModernColorCard(&s_IdShotgunCol, "  Ozel Pompali Rengi", "0 secilirse varsayilan mavi pompali sacma rengi kullanilir.", &g_Config.m_WnklModShotgunGlowColor, false, "RENK");
		}

		static int s_IdRocketGlow, s_IdRocketPower, s_IdRocketMode, s_IdRocketCol;
		DoModernFeatureCard(&s_IdRocketGlow, "Roket Iz Pariltisi (Rocket Glow Trail)", "Roket mermisinin arkasinda akici parlak isik izi birakir.", &g_Config.m_WnklModRocketGlow, "VFX");
		if(g_Config.m_WnklModRocketGlow)
		{
			DoModernSliderCard(&s_IdRocketPower, "  Roket Iz Gucu", "Roket izinin parlaklik derecesi.", &g_Config.m_WnklModRocketGlowPower, 1, 100, "%s: %d%%");
			DoModernSelectorCard(&s_IdRocketMode, "  Roket Iz Stili", "Roket kuyruk izinin gorsel stili.", &g_Config.m_WnklModRocketGlowMode, s_apVfxModes, 4, "STIL");
			DoModernColorCard(&s_IdRocketCol, "  Ozel Roket Izi Rengi", "0 secilirse kirmizi/turuncu alev izi cizilir.", &g_Config.m_WnklModRocketGlowColor, false, "RENK");
		}

		// 2. Kanca Gorsel Efektleri
		DoCategoryHeader("KANCA GORSEL EFEKTLERI (HOOK VFX)", "Kanca zincirini gokkusagi, ates, yildirim veya kozmik efektlerle susleyin");
		static int s_IdHookVfx, s_IdHookMode, s_IdHookSparks, s_IdHookOwnOnly, s_IdHookCol;
		DoModernFeatureCard(&s_IdHookVfx, "Kanca VFX Etkinlestir", "Kanca zincirini ozel partikul ve renk animasyonlariyla cizer.", &g_Config.m_WnklModHookVfx, "KANCA");
		if(g_Config.m_WnklModHookVfx)
		{
			DoModernSelectorCard(&s_IdHookMode, "  Kanca Efekt Stili", "Zincir animasyon tarzi ve renk gecisi secimi.", &g_Config.m_WnklModHookVfxMode, s_apHookModes, 5, "STIL");
			DoModernFeatureCard(&s_IdHookSparks, "  Kivilcim & Korler (Sparks)", "Kanca zinciri boyunca dinamik kivilcim ve kor pariltilar sacar.", &g_Config.m_WnklModHookVfxSparks);
			DoModernFeatureCard(&s_IdHookOwnOnly, "  Yalnizca Kendi Kancam", "Efektleri yalnizca kendi kancaniza uygular.", &g_Config.m_WnklModHookVfxOwnOnly);
			DoModernColorCard(&s_IdHookCol, "  Ozel Kanca Rengi", "0 secilirse secilen modun rengi aktif olur.", &g_Config.m_WnklModHookVfxColor, false, "RENK");
		}

		// 3. Aura & Hava Durumu
		DoCategoryHeader("AURA VE ATMOSFERIK HAVA EFEKTLERI", "Karakter cevresi enerji auralari ve ekran partikul atmosferi");
		static int s_IdTeeAura, s_IdTeeAuraCol, s_IdShockwave, s_IdWeather;
		DoModernFeatureCard(&s_IdTeeAura, "Tee Enerji Aurasi (Tee Aura)", "Karakterinizin etrafinda nabiz gibi atan parlak mistik enerji aurasi olusturur.", &g_Config.m_WnklModTeeAura, "AURA");
		if(g_Config.m_WnklModTeeAura)
		{
			DoModernColorCard(&s_IdTeeAuraCol, "  Aura Rengi", "0 secilirse karakterin vucut rengi kullanilir.", &g_Config.m_WnklModTeeAuraColor, false, "RENK");
		}
		DoModernFeatureCard(&s_IdShockwave, "Cift Ziplama Sok Dalgasi (Air Jump Shockwave)", "Havada ikinci kez zipladiginizda genisleyen sok dalgasi halkasi yayar.", &g_Config.m_WnklModAirJumpShockwave, "VFX");
		DoModernSelectorCard(&s_IdWeather, "Atmosferik Hava Efekti", "Ekranda suzulen kar taneleri, yagmur veya kayan yildizlar olusturur.", &g_Config.m_WnklModWeatherEffect, s_apWeatherModes, 4, "HAVA", true);

		// 4. Nisangah Izi
		DoCategoryHeader("NISANGAH IZI (CURSOR TRAIL)", "Nisangah hareket ettirildiginde arkasinda birakacagi akici iz");
		static int s_IdCursorTrail, s_IdTrailFrames, s_IdTrailSize, s_IdTrailOpacity;
		DoModernFeatureCard(&s_IdCursorTrail, "Nisangah Izini Etkinlestir", "Nisangah hareket ettikce arkasinda yumusak bir iz cizer.", &g_Config.m_WnklModCursorTrail, "IMLEC");
		if(g_Config.m_WnklModCursorTrail)
		{
			DoModernSliderCard(&s_IdTrailFrames, "  Iz Kare Sayisi", "Nisangah izinde saklanacak kare sayisi.", &g_Config.m_WnklModCursorTrailFrames, 1, 50, "%s: %d");
			DoModernSliderCard(&s_IdTrailSize, "  Iz Boyutu (%)", "Izdeki nisangahlarin buyukluk yuzdesi.", &g_Config.m_WnklModCursorTrailSize, 10, 300, "%s: %d%%");
			DoModernSliderCard(&s_IdTrailOpacity, "  Iz Saydamligi (%)", "Nisangah izinin gorunurluk ve opaklik derecesi.", &g_Config.m_WnklModCursorTrailOpacity, 1, 100, "%s: %d%%");
		}

		// 5. Tus Gostergesi (Keystrokes HUD)
		DoCategoryHeader("TUS GOSTERGESI (KEYSTROKES HUD)", "W, A, S, D, Space ve fare tuslarinin ekrandaki canli paneli");
		static int s_IdKeystrokes, s_IdKsMouse, s_IdKsCps, s_IdKsSpace, s_IdKsWS, s_IdKsOutline, s_IdKsTheme, s_IdKsX, s_IdKsY, s_IdKsScale;
		DoModernFeatureCard(&s_IdKeystrokes, "Keystrokes HUD'u Etkinlestir", "W, A, S, D, Space ve fare tuslarini ekranda canli olarak cizer.", &g_Config.m_WnklModKeystrokes, "HUD");
		if(g_Config.m_WnklModKeystrokes)
		{
			DoModernFeatureCard(&s_IdKsMouse, "  Fare Tuslarini Goster (LMB / RMB)", "Sol ve sag fare tuslarini gosterir.", &g_Config.m_WnklModKeystrokesShowMouse);
			DoModernFeatureCard(&s_IdKsCps, "  CPS Sayacini Goster (Clicks Per Second)", "Saniyedeki tiklama sayisini butonlarda gosterir.", &g_Config.m_WnklModKeystrokesShowCps);
			DoModernFeatureCard(&s_IdKsSpace, "  Ziplama Tusunu Goster (Space)", "Space cubugunu ekranda cizer.", &g_Config.m_WnklModKeystrokesShowSpace);
			DoModernFeatureCard(&s_IdKsWS, "  W & S Tuslarini Goster", "Kapatilirsa sadece A ve D yatay hareket tuslarini gosterir.", &g_Config.m_WnklModKeystrokesShowWS);
			DoModernFeatureCard(&s_IdKsOutline, "  Neon Kenarlik Cizgisi (Outline)", "Tuslarin etrafinda zarif renkli kenarlik cizer.", &g_Config.m_WnklModKeystrokesOutline);
			DoModernSelectorCard(&s_IdKsTheme, "  Gorsel Renk Temasi", "Klasik koyu, neon cyan, rgb prizma veya karbon altin stili.", &g_Config.m_WnklModKeystrokesTheme, s_apKeystrokesThemes, 4, "TEMA");
			DoModernSliderCard(&s_IdKsX, "  HUD Yatay Konum (X %)", "Ekran yatay konumu.", &g_Config.m_WnklModKeystrokesX, 0, 100, "%s: %d%%");
			DoModernSliderCard(&s_IdKsY, "  HUD Dikey Konum (Y %)", "Ekran dikey konumu.", &g_Config.m_WnklModKeystrokesY, 0, 100, "%s: %d%%");
			DoModernSliderCard(&s_IdKsScale, "  HUD Olcegi (%)", "Keystrokes bilesenlerinin buyuklugu.", &g_Config.m_WnklModKeystrokesScale, 30, 250, "%s: %d%%");

			// Quick Align Presets & HUD Editor
			if(!s_OnlyEnabled && (MatchesSearch("Keystrokes") || MatchesSearch("HUD Editor") || MatchesSearch("Ekranda Duzenle") || MatchesSearch("Sol Ust") || MatchesSearch("Sag Alt") || MatchesSearch("Sifirla")))
			{
				FlushCategoryHeader();
				AnyItemRendered = true;

				CUIRect AlignRow;
				Content.HSplitTop(26.0f, &AlignRow, &Content);
				Content.HSplitTop(4.0f, nullptr, &Content);
				s_WnklScrollRegion.AddRect(AlignRow);

				static int s_IdAlignTL, s_IdAlignTR, s_IdAlignBL, s_IdAlignBR, s_IdAlignReset;
				float BtnW = (AlignRow.w - 16.0f) / 5.0f;

				auto DrawAlignBtn = [&](int *pId, const char *pText, int x, int y, int scale = -1)
				{
					CUIRect B;
					AlignRow.VSplitLeft(BtnW, &B, &AlignRow);
					AlignRow.VSplitLeft(4.0f, nullptr, &AlignRow);
					bool Hov = Ui()->MouseHovered(&B);
					B.Draw(Hov ? ColorRGBA(0.32f, 0.10f, 0.18f, 0.90f) : ColorRGBA(0.14f, 0.08f, 0.12f, 0.75f), IGraphics::CORNER_ALL, 4.0f);
					TextRender()->TextColor(0.95f, 0.90f, 0.95f, Hov ? 1.0f : 0.85f);
					Ui()->DoLabel(&B, pText, 9.5f, TEXTALIGN_MC);
					TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
					if(Ui()->DoButtonLogic(pId, 0, &B, BUTTONFLAG_LEFT) & 1)
					{
						g_Config.m_WnklModKeystrokesX = x;
						g_Config.m_WnklModKeystrokesY = y;
						if(scale > 0) g_Config.m_WnklModKeystrokesScale = scale;
					}
				};

				DrawAlignBtn(&s_IdAlignTL, "Sol Ust", 15, 15);
				DrawAlignBtn(&s_IdAlignTR, "Sag Ust", 85, 15);
				DrawAlignBtn(&s_IdAlignBL, "Sol Alt", 15, 80);
				DrawAlignBtn(&s_IdAlignBR, "Sag Alt", 85, 80);
				DrawAlignBtn(&s_IdAlignReset, "Sifirla", 85, 75, 100);

				// HUD Editor Button
				CUIRect EditorRow;
				Content.HSplitTop(26.0f, &EditorRow, &Content);
				Content.HSplitTop(4.0f, nullptr, &Content);
				s_WnklScrollRegion.AddRect(EditorRow);

				static int s_IdHudEditor;
				bool HovEd = Ui()->MouseHovered(&EditorRow);
				EditorRow.Draw(HovEd ? ColorRGBA(0.88f, 0.72f, 0.34f, 0.95f) : ColorRGBA(0.72f, 0.56f, 0.22f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
				Ui()->DoLabel(&EditorRow, "Ekranda Duzenle (HUD Editor'u Baslat)", 10.0f, TEXTALIGN_MC);
				if(Ui()->DoButtonLogic(&s_IdHudEditor, 0, &EditorRow, BUTTONFLAG_LEFT) & 1)
				{
					if(Client()->State() == IClient::STATE_ONLINE)
					{
						SetActive(false);
						if(m_GamePage == PAGE_SETTINGS)
							m_GamePage = PAGE_GAME;
					}
					GameClient()->m_WnklModClient.m_Visuals.SetSelectedHudElement(CWnklModVisuals::HUD_ELEM_KEYSTROKES);
					GameClient()->m_WnklModClient.m_Visuals.ActivateHudEditor();
				}
			}
		}

		// 6. 3D Tel Kafes Partikuller
		DoCategoryHeader("3D TEL KAFES PARTIKULLER (3D WIREFRAME PARTICLES)", "Haritada derinlik perspektifiyle donen ve ucisan 3D kupler veya kalpler");
		static int s_Id3DParts, s_Id3DShape, s_Id3DColMode, s_Id3DCol, s_Id3DDensity, s_Id3DSize, s_Id3DSpeed, s_Id3DAlpha, s_Id3DPush;
		DoModernFeatureCard(&s_Id3DParts, "3D Partikulleri Etkinlestir", "Haritada 3D tel kafes geometri nesneleri olusturur.", &g_Config.m_WnklMod3DParticles, "3D");
		if(g_Config.m_WnklMod3DParticles)
		{
			int ShapeIdx = std::clamp(g_Config.m_WnklMod3DParticlesType - 1, 0, 2);
			DoModernSelectorCard(&s_Id3DShape, "  Partikul Sekli", "3D nesnelerin geometrik sekli (Kup, Kalp veya Karisik).", &ShapeIdx, s_apParticleShapes, 3, "SEKIL");
			g_Config.m_WnklMod3DParticlesType = ShapeIdx + 1;

			DoModernSelectorCard(&s_Id3DColMode, "  Renk Modu", "3D partikullerin renk gecisi stili.", &g_Config.m_WnklMod3DParticlesColorMode, s_apParticleColorModes, 3, "RENK");
			if(g_Config.m_WnklMod3DParticlesColorMode == 0)
			{
				DoModernColorCard(&s_Id3DCol, "  Ozel Partikul Rengi", "Partikuller icin ozel renk secin.", &g_Config.m_WnklMod3DParticlesColor, false, "RENK");
			}
			DoModernSliderCard(&s_Id3DDensity, "  Yogunluk (%)", "Ekranda olusacak 3D partikul sayisi ve sikligi.", &g_Config.m_WnklMod3DParticlesDensity, 1, 100, "%s: %d%%");
			DoModernSliderCard(&s_Id3DSize, "  Maksimum Boyut", "3D tel kafeslerin buyukluk derecesi.", &g_Config.m_WnklMod3DParticlesSizeMax, 4, 40, "%s: %d");
			DoModernSliderCard(&s_Id3DSpeed, "  Suzulme Hizi", "Partikullerin havada akis ve suzulme hizi.", &g_Config.m_WnklMod3DParticlesSpeed, 0, 200, "%s: %d");
			DoModernSliderCard(&s_Id3DAlpha, "  Saydamlik (%)", "3D cisimlerin opaklik ve parlaklik derecesi.", &g_Config.m_WnklMod3DParticlesAlpha, 10, 100, "%s: %d%%");
			DoModernSliderCard(&s_Id3DPush, "  Karakter Itme Gucu", "Karakteriniz partikullere yaklastiginda onlarin fiziksel olarak savrulma gucu.", &g_Config.m_WnklMod3DParticlesPushStrength, 0, 1000, "%s: %d");
		}

		// 7. Ucucu Isimlikler
		DoCategoryHeader("UCUCU ISIMLIKLER (FLYING NAMEPLATES)", "Balon gibi karakteri yumusak ivmeyle takip eden dinamik isimlikler");
		static int s_IdFlying, s_IdFlyLift, s_IdFlyDrag, s_IdFlyFollow, s_IdFlyHideLine;
		DoModernFeatureCard(&s_IdFlying, "Ucucu Isimlikleri Etkinlestir", "Isimlikleri sert sabitlemek yerine fizik ivmesiyle takip ettirir.", &g_Config.m_WnklModFlyingNamePlates, "FIZIK");
		if(g_Config.m_WnklModFlyingNamePlates)
		{
			DoModernSliderCard(&s_IdFlyLift, "  Havalanma Yuksekligi (Lift)", "Isimligin karakter uzerinde duracagi yukari dogru ekstra hava payi.", &g_Config.m_WnklModFlyingNamePlatesLift, 0, 50, "%s: %d");
			DoModernSliderCard(&s_IdFlyDrag, "  Hava Direnci (Drag)", "Karakter hizlandikca isimligin arkaya dogru savrulma esnekligi.", &g_Config.m_WnklModFlyingNamePlatesDrag, 0, 50, "%s: %d");
			DoModernSliderCard(&s_IdFlyFollow, "  Takip Hizi (Follow Speed)", "Isimligin karaktere yetisme reaksiyon hizi.", &g_Config.m_WnklModFlyingNamePlatesFollow, 1, 50, "%s: %d");
			DoModernFeatureCard(&s_IdFlyHideLine, "  Baglanti Ipini Gizle", "Karakter ile havada ucan isimlik arasindaki ince baglanti cizgisini gizler.", &g_Config.m_WnklModFlyingNamePlatesHideLine);
		}

		// 8. Kenar Gostergesi (Radar)
		DoCategoryHeader("KENAR GOSTERGESI (CORNER RADAR)", "Ekran disindaki takim arkadaslarinin yonunu gosteren radar");
		static int s_IdCorner, s_IdCornerAlive, s_IdCornerFrozen, s_IdCornerLast, s_IdCornerTeamOnly, s_IdCornerSizeA, s_IdCornerSizeF;
		DoModernFeatureCard(&s_IdCorner, "Kenar Gostergesini Etkinlestir", "Ekran disindaki takim arkadaslarinin yonunu gosterir.", &g_Config.m_WnklModCornerIndicator, "RADAR");
		if(g_Config.m_WnklModCornerIndicator)
		{
			DoModernFeatureCard(&s_IdCornerAlive, "  Canli Oyunculari Goster", "Donmamis takim arkadaslarinin yonunu gosterir.", &g_Config.m_WnklModCornerIndicatorShowAlive);
			DoModernFeatureCard(&s_IdCornerFrozen, "  Donmus Oyunculari Goster", "Donmus takim arkadaslarinin yonunu gosterir.", &g_Config.m_WnklModCornerIndicatorShowFrozen);
			DoModernFeatureCard(&s_IdCornerLast, "  Son Kalan Takim Arkadasini Vurgula", "Hayatta kalan son arkadasi daha buyuk gostergeyle one cikarir.", &g_Config.m_WnklModCornerIndicatorIndicateLastTeammate);
			DoModernFeatureCard(&s_IdCornerTeamOnly, "  Yalnizca Takimdayken Calissin", "Bireysel haritalarda gostergeyi kapatir.", &g_Config.m_WnklModCornerIndicatorOnlyInTeam);
			DoModernSliderCard(&s_IdCornerSizeA, "  Canli Oyuncu Ikon Boyutu", "Canli takim arkadaslarinin ikon olcegi.", &g_Config.m_WnklModCornerIndicatorSizeAlive, 10, 80, "%s: %d");
			DoModernSliderCard(&s_IdCornerSizeF, "  Donmus Oyuncu Ikon Boyutu", "Donmus takim arkadaslarinin ikon olcegi.", &g_Config.m_WnklModCornerIndicatorSizeFrozen, 10, 80, "%s: %d");
		}

		// 9. Sohbet Balonlari
		DoCategoryHeader("SOHBET BALONLARI (CHAT BUBBLES)", "Oyuncular chat yazdiginda baslarinin uzerinde baloncuk acar");
		static int s_IdBubbles, s_IdBubbleDur, s_IdBubbleSize;
		DoModernFeatureCard(&s_IdBubbles, "Sohbet Balonlarini Etkinlestir", "Karakterlerin kafasinda cizgi roman tarzi konusma balonu gosterir.", &g_Config.m_WnklModChatBubbles, "CHAT");
		if(g_Config.m_WnklModChatBubbles)
		{
			DoModernSliderCard(&s_IdBubbleDur, "  Gorunme Suresi (Saniye)", "Baloncugun ekranda kalma suresi.", &g_Config.m_WnklModChatBubbleDuration, 1, 20, "%s: %d sn");
			DoModernSliderCard(&s_IdBubbleSize, "  Yazi Boyutu", "Baloncuk icindeki yazi boyutu.", &g_Config.m_WnklModChatBubbleSize, 4, 20, "%s: %d");
		}

		// 10. Hizli Eylemler Carki
		DoCategoryHeader("HIZLI EYLEMLER CARKI (FAST ACTIONS WHEEL)", "Tusa basili tuttugunuzda dairesel komut carki ile aninda komut calistirin");
		static int s_IdFastActions, s_IdFaAnim;
		DoModernFeatureCard(&s_IdFastActions, "Hizli Eylemleri Etkinlestir", "Dairesel komut carki (radial wheel) menusunu aktif eder.", &g_Config.m_WnklModFastActions, "CARK");
		if(g_Config.m_WnklModFastActions)
		{
			DoModernSliderCard(&s_IdFaAnim, "  Animasyon Suresi (ms)", "HUD cark kartinin ekranda belirip kaybolma suresi.", &g_Config.m_WnklModFastActionsAnimTime, 0, 1000, "%s: %d ms");

			if(!s_OnlyEnabled && (MatchesSearch("Hizli Komut") || MatchesSearch("Slot") || MatchesSearch("Hizli Eylemler") || MatchesSearch("Cark")))
			{
				FlushCategoryHeader();
				AnyItemRendered = true;

				CUIRect InfoRow;
				Content.HSplitTop(18.0f, &InfoRow, &Content);
				s_WnklScrollRegion.AddRect(InfoRow);
				TextRender()->TextColor(0.96f, 0.84f, 0.48f, 1.0f);
				Ui()->DoLabel(&InfoRow, "Hizli Komut Slotlari (Slot 1 - 6):", 10.0f, TEXTALIGN_ML);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

				const char *apSlotNames[] = {
					g_Config.m_WnklModFastActionSlot1Name, g_Config.m_WnklModFastActionSlot2Name,
					g_Config.m_WnklModFastActionSlot3Name, g_Config.m_WnklModFastActionSlot4Name,
					g_Config.m_WnklModFastActionSlot5Name, g_Config.m_WnklModFastActionSlot6Name
				};
				const char *apSlotCmds[] = {
					g_Config.m_WnklModFastActionSlot1Cmd, g_Config.m_WnklModFastActionSlot2Cmd,
					g_Config.m_WnklModFastActionSlot3Cmd, g_Config.m_WnklModFastActionSlot4Cmd,
					g_Config.m_WnklModFastActionSlot5Cmd, g_Config.m_WnklModFastActionSlot6Cmd
				};

				for(int s = 0; s < 6; ++s)
				{
					char aSlotText[128];
					str_format(aSlotText, sizeof(aSlotText), "  [%d] %s (%s)", s + 1, apSlotNames[s], apSlotCmds[s]);
					CUIRect SlotRow;
					Content.HSplitTop(16.0f, &SlotRow, &Content);
					s_WnklScrollRegion.AddRect(SlotRow);
					TextRender()->TextColor(0.75f, 0.72f, 0.82f, 0.85f);
					Ui()->DoLabel(&SlotRow, aSlotText, 9.0f, TEXTALIGN_ML);
					TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
				}
			}
		}

		// 11. Hizli Antrenman Komutlari
		DoCategoryHeader("HIZLI ANTRENMAN KOMUTLARI (PRACTICE SHORTCUTS)", "Sunucuda tek tikla sik kullanilan antrenman komutlarini calistirin");
		if(!s_OnlyEnabled && (MatchesSearch("Antrenman") || MatchesSearch("Practice") || MatchesSearch("/tele") || MatchesSearch("/restart") || MatchesSearch("/solo") || MatchesSearch("Dummy")))
		{
			FlushCategoryHeader();
			AnyItemRendered = true;

			CUIRect PracticeRow;
			Content.HSplitTop(26.0f, &PracticeRow, &Content);
			Content.HSplitTop(4.0f, nullptr, &Content);
			s_WnklScrollRegion.AddRect(PracticeRow);

			CUIRect BtnTele, BtnRestart, BtnSolo;
			float PBtnW = (PracticeRow.w - 12.0f) / 3.0f;
			PracticeRow.VSplitLeft(PBtnW, &BtnTele, &PracticeRow);
			PracticeRow.VSplitLeft(6.0f, nullptr, &PracticeRow);
			PracticeRow.VSplitLeft(PBtnW, &BtnRestart, &PracticeRow);
			PracticeRow.VSplitLeft(6.0f, nullptr, &PracticeRow);
			BtnSolo = PracticeRow;

			static int s_IdBtnTele, s_IdBtnRestart, s_IdBtnSolo;
			auto DrawPBtn = [&](int *pId, CUIRect &R, const char *pLabel, const char *pCmd)
			{
				bool Hov = Ui()->MouseHovered(&R);
				R.Draw(Hov ? ColorRGBA(0.74f, 0.58f, 0.24f, 0.92f) : ColorRGBA(0.16f, 0.20f, 0.32f, 0.85f), IGraphics::CORNER_ALL, 4.0f);
				TextRender()->TextColor(0.95f, 0.96f, 1.0f, Hov ? 1.0f : 0.88f);
				Ui()->DoLabel(&R, pLabel, 9.5f, TEXTALIGN_MC);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
				if(Ui()->DoButtonLogic(pId, 0, &R, BUTTONFLAG_LEFT) & 1)
				{
					GameClient()->m_Chat.SendChat(0, pCmd);
				}
			};

			DrawPBtn(&s_IdBtnTele, BtnTele, "Dummy Isinla (/tele)", "/tele");
			DrawPBtn(&s_IdBtnRestart, BtnRestart, "Harita Yeniden Baslat (/restart)", "/restart");
			DrawPBtn(&s_IdBtnSolo, BtnSolo, "Solo Modu Ac / Kapat (/solo)", "/solo");
		}
	}
	// =========================================================================
	// SUBTAB 4: TAKIM & YARDIMCILAR (TEAM & PRACTICE)
	// =========================================================================
	else if(s_CurSubTab == 4)
	{
		DoCategoryHeader("DAHILI ANTRENMAN (LOCAL PRACTICE)", "Tek basiniza harita icinde serbestce pratik yapin");
		{
			const bool IsActive = GameClient()->m_LocalPractice.IsActive();
			if((!s_OnlyEnabled || IsActive) && (MatchesSearch("Dahili Antrenman") || MatchesSearch("Local Practice") || MatchesSearch("Antrenman")))
			{
				FlushCategoryHeader();
				AnyItemRendered = true;

				CUIRect PracticeBtnRow;
				Content.HSplitTop(30.0f, &PracticeBtnRow, &Content);
				Content.HSplitTop(4.0f, nullptr, &Content);
				s_WnklScrollRegion.AddRect(PracticeBtnRow);

				PracticeBtnRow.Draw(IsActive ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.94f) : ColorRGBA(0.16f, 0.20f, 0.32f, 0.88f), IGraphics::CORNER_ALL, 5.0f);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
				Ui()->DoLabel(&PracticeBtnRow, IsActive ? "Antrenmandan Cik (Leave Practice)" : "Dahili Antrenmani Baslat (Start Practice)", 11.0f, TEXTALIGN_MC);

				static int s_BtnLocalPracticeToggle;
				if(Ui()->DoButtonLogic(&s_BtnLocalPracticeToggle, 0, &PracticeBtnRow, BUTTONFLAG_LEFT) & 1)
				{
					GameClient()->m_LocalPractice.Toggle();
				}
			}
		}

		static int s_IdKillReal, s_IdExitMove, s_IdFreezeAim, s_IdGhost, s_IdGhostAlpha, s_IdAlert;
		DoModernFeatureCard(&s_IdKillReal, "Yeniden Dogus Gercek Tee Yaninda Olsun", "Oldugunuzde haritanin basina degil, pratik yaptiginiz yere dogarsiniz.", &g_Config.m_ClLocalPracticeKillToReal);
		DoModernFeatureCard(&s_IdExitMove, "Gercek Tee Hareket Ederse Antrenmandan Cik", "Asil karakterinize biri vurdugunda antrenmani guvenle sonlandirir.", &g_Config.m_ClLocalPracticeExitOnMove);
		DoModernFeatureCard(&s_IdFreezeAim, "Donunca Nisan Almayi Kilitle", "Dondugunuzde karakterinizin nisan acisini sabit tutar.", &g_Config.m_ClLocalPracticeFreezeAim);
		DoModernFeatureCard(&s_IdGhost, "Gercek Tee'yi Hayalet Olarak Goster", "Asil yerinde bekleyen karakterinizi seffaf sekilde gosterir.", &g_Config.m_ClLocalPracticeGhost);
		DoModernSliderCard(&s_IdGhostAlpha, "Hayalet Saydamligi", "Bekleyen karakterin saydamlik oranini belirler.", &g_Config.m_ClLocalPracticeGhostAlpha, 10, 100, "%s: %d%%");
		DoModernFeatureCard(&s_IdAlert, "Gercek Tee Hareket Bildirimleri", "Asil karakteriniz itildiginde ekranda sesli uyarir.", &g_Config.m_ClLocalPracticeAlert);

		DoCategoryHeader("RUSHIE VE BLOK YARDIMCILARI", "Takim arkadasiniz veya dummy ile daha rahat oynayin");
		static int s_IdRechargeBars, s_IdContHookBlock, s_IdContHookPlayer, s_IdAbovePartner, s_IdSameLevelPartner, s_IdBelowPartner, s_IdSwapTimer, s_IdSpecMove, s_IdSpecMoveSpeed, s_IdMoveAlert;
		DoModernFeatureCard(&s_IdRechargeBars, "Silah Dolum Barlari (Recharge Bars)", "Pompali, lazer ve roketin tekrar ates edebilme suresini gosterir.", &g_Config.m_ClShowRechargeBars, "YARDIM");
		DoModernFeatureCard(&s_IdContHookBlock, "Kancayi Bloktan Sonra Uzat", "Kancanin menzilini ve gidecegi yolu blok arkasinda da cizer.", &g_Config.m_RcContinueHookLine);
		DoModernFeatureCard(&s_IdContHookPlayer, "Kancayi Oyuncudan Sonra Uzat", "Kancanin diger oyuncularin arkasina dogru uzantisini gosterir.", &g_Config.m_RcContinuePlayerHookLine);
		DoModernFeatureCard(&s_IdAbovePartner, "Partner Ust Seviye Gostergesi (ABOVE)", "Partneriniz sizden yukaridayken ekranda bilgi gosterir.", &g_Config.m_RcNotifyWhenAbovePosPlayer);
		DoModernFeatureCard(&s_IdSameLevelPartner, "Partner Ayni Seviye Gostergesi (SAME LEVEL)", "Partnerinizle ayni yukseklikteyken '-- SAME LEVEL --' gosterir.", &g_Config.m_RcNotifyWhenSamePosPlayer);
		DoModernFeatureCard(&s_IdBelowPartner, "Partner Alt Seviye Gostergesi (BELOW)", "Partneriniz sizden asagidayken ekranda bilgi gosterir.", &g_Config.m_RcNotifyWhenBelowPosPlayer);
		DoModernFeatureCard(&s_IdSwapTimer, "Dummy Swap Bekleme Sayaci", "Dummy ile yer degistirme (swap) bekleme suresini barda gosterir.", &g_Config.m_RcEnableSwapTimer);
		DoModernFeatureCard(&s_IdSpecMove, "Izleyici WASD Serbest Ucus", "Izleyici modunda kamerayi WASD ile serbestce ucurmayi saglar.", &g_Config.m_RcSpectatorMoveEnable);
		DoModernSliderCard(&s_IdSpecMoveSpeed, "Izleyici Ucus Hizi", "Izleyici kamerasinin ucma suratini ayarlar.", &g_Config.m_RcSpectatorMoveSpeed, 20, 250, "%s: %d");
		DoModernFeatureCard(&s_IdMoveAlert, "AFK Itilme Uyarisi (Anti-AFK Alert)", "Oyun simge durumundayken biri sizi iterse sesli ikaz verir.", &g_Config.m_RcPlayOnMoveNonactive);
	}
	// =========================================================================
	// SUBTAB 5: SES & MUZIK (AUDIO & MUSIC)
	// =========================================================================
	else if(s_CurSubTab == 5)
	{
		DoCategoryHeader("SES VE ILETISIM SECENEKLERI");
		static int s_IdVoice, s_IdVoiceIcon, s_IdSndEn, s_IdMuteNonact, s_IdSndGame, s_IdSndChat;
		DoModernFeatureCard(&s_IdVoice, "Dahili Sesli Sohbet (Voice Chat)", "Oyun icinden takim arkadaslarinizla konusmanizi saglar.", &g_Config.m_WnklVoiceChatEnable, "SESLI");
		DoModernFeatureCard(&s_IdVoiceIcon, "Konusan Oyuncu Mikrofon Ikonu", "Sesli sohbette konusan oyuncularin isimliginde mikrofon ikonu gosterir.", &g_Config.m_WnklVoiceChatNameplateIcon);
		DoModernFeatureCard(&s_IdSndEn, "Genel Ses Motoru", "Tum oyun seslerini tamamen acar veya kapatir.", &g_Config.m_SndEnable);
		DoModernFeatureCard(&s_IdMuteNonact, "Pencere Arka Plandayken Sesi Kapat", "Oyunu alta aldiginizda tum sesleri otomatik olarak susturur.", &g_Config.m_SndNonactiveMute);
		DoModernFeatureCard(&s_IdSndGame, "Oyun Ici Efekt Sesleri", "Vurus, ziplama ve kanca efekt seslerini acar.", &g_Config.m_SndGame);
		DoModernFeatureCard(&s_IdSndChat, "Sohbet Bildirim Sesleri", "Biri mesaj yazdiginda gelen sesli uyarilari acar.", &g_Config.m_SndChat);

		DoCategoryHeader("CAN SIKICI SESLERI SUSTUR (MUTE SOUNDS)", "Oyun alanindaki gurultuleri tek tek kapatabilirsiniz");
		static int s_IdMuteHook, s_IdMuteHammer, s_IdMuteLocalHammer, s_IdMuteWeapon, s_IdMuteJump;
		DoModernBitmaskCard(&s_IdMuteHook, "Digerlerinin Kanca Sesini Sustur", "Diger oyuncularin surekli kanca sesini tamamen kapatir.", &g_Config.m_WnklMuteSounds, CWnklClient::MUTE_SOUND_OTHERS_HOOK);
		DoModernBitmaskCard(&s_IdMuteHammer, "Digerlerinin Cekic Sesini Sustur", "Diger oyuncularin cekic vurma seslerini kapatir.", &g_Config.m_WnklMuteSounds, CWnklClient::MUTE_SOUND_OTHERS_HAMMER);
		DoModernBitmaskCard(&s_IdMuteLocalHammer, "Kendi Cekic Sesini Sustur", "Kendi cekic vurus sesinizi kapatir.", &g_Config.m_WnklMuteSounds, CWnklClient::MUTE_SOUND_LOCAL_HAMMER);
		DoModernBitmaskCard(&s_IdMuteWeapon, "Silah Degisim Tikirtilarini Sustur", "Hizli silah degistirme sesini kapatir.", &g_Config.m_WnklMuteSounds, CWnklClient::MUTE_SOUND_WEAPON_SWITCH);
		DoModernBitmaskCard(&s_IdMuteJump, "Ziplama Sesini Sustur", "Surekli ziplama ses efektini kapatir.", &g_Config.m_WnklMuteSounds, CWnklClient::MUTE_SOUND_JUMP);

		DoCategoryHeader("SES DUZEYLERI");
		static int s_IdVol, s_IdGameVol, s_IdVoiceVol;
		DoModernSliderCard(&s_IdVol, "Genel Ses Duzeyi", "Tum oyunun ana ses seviyesini ayarlar.", &g_Config.m_SndVolume, 0, 100, "%s: %d%%");
		DoModernSliderCard(&s_IdGameVol, "Oyun Efekt Sesi", "Kanca ve cevre seslerinin seviyesi.", &g_Config.m_SndGameVolume, 0, 100, "%s: %d%%");
		DoModernSliderCard(&s_IdVoiceVol, "Sesli Sohbet Duzeyi", "Takim arkadaslarinizin mikrofondaki ses seviyesi.", &g_Config.m_WnklVoiceChatVolume, 0, 200, "%s: %d%%");

		DoCategoryHeader("OYUN ICI MUZIK CALAR (FALCONIA MUSIC PLAYER)", "Calan sarkiyi ve oyun suresini ust kutuda gorun");
		static int s_IdMusicPlayer, s_IdMusicLyrics, s_IdMusicTimer, s_IdMusicMergeTimer, s_IdMusicScale;
		static int s_IdMusicBgMode, s_IdMusicBgColor, s_IdMusicColorMode, s_IdMusicStaticColor;
		static int s_IdMusicVisMode, s_IdMusicVisCols;
		DoModernFeatureCard(&s_IdMusicPlayer, "Canli Muzik Calar HUD", "Ekranda calan sarki ve sanatci kutusunu gosterir.", &g_Config.m_WnklMusicPlayer, "MUZIK");
		DoModernFeatureCard(&s_IdMusicLyrics, "Senkronize Sarki Sozleri (Lyrics)", "Sarkiyla es zamanli sozleri internetten cekip ekrana yansitir.", &g_Config.m_WnklMusicPlayerShowLyrics);
		DoModernFeatureCard(&s_IdMusicTimer, "Muzik Calarda Oyun Suresi", "Oyundayken yaristaki gecen sureyi gosterir.", &g_Config.m_WnklMusicPlayerShowCurrentTime);
		DoModernFeatureCard(&s_IdMusicMergeTimer, "Zaman ile Birlestir (Sarki Ismi Yerine Sure)", "Acikken kutuda sarki ismi yerine oyun suresi gozukur; kapatarak alt sekme seklinde ayirabilirsiniz.", &g_Config.m_WnklMusicPlayerMergeTimer, "SURE");
		DoModernSliderCard(&s_IdMusicScale, "Muzik Calar HUD Boyutu", "Muzik calar kutusunun ekran olcegini ayarlar.", &g_Config.m_WnklMusicPlayerScale, 50, 150, "%s: %d%%");

		const char *apBgModes[] = {"Siyah", "Ozel", "Kapak"};
		DoModernSelectorCard(&s_IdMusicBgMode, "Muzik Kutusu Arka Plan Modu", "Muzik calarin arka plan temasini belirler (Siyah / Ozel / Kapak).", &g_Config.m_WnklMusicPlayerBgMode, apBgModes, 3, "RENK");
		if(g_Config.m_WnklMusicPlayerBgMode == 1)
		{
			DoModernColorCard(&s_IdMusicBgColor, "Ozel Arka Plan Rengi", "Muzik calar kutusu icin ozel arka plan rengi secin.", &g_Config.m_WnklMusicPlayerBgColor, true, "RENK");
		}

		const char *apColModes[] = {"Ozel", "Kapak", "Gokkusagi"};
		DoModernSelectorCard(&s_IdMusicColorMode, "Ritim Cubuklari Renk Modu", "Sagdaki hareketli ritim cubuklarinin rengini belirler.", &g_Config.m_WnklMusicPlayerColorMode, apColModes, 3, "RITIM");
		if(g_Config.m_WnklMusicPlayerColorMode == 0)
		{
			DoModernColorCard(&s_IdMusicStaticColor, "Ozel Cubuk Rengi", "Ritim cubuklari icin ozel renk secin.", &g_Config.m_WnklMusicPlayerStaticColor, true, "RENK");
		}

		const char *apVisAlignModes[] = {"Alt", "Orta", "Ust"};
		DoModernSelectorCard(&s_IdMusicVisMode, "Ritim Cubugu Hizalamasi", "Cubuklarin titresim ve yukselme yonu (alttan, ortadan veya ustten).", &g_Config.m_WnklMusicPlayerVisualizerMode, apVisAlignModes, 3);
		DoModernSliderCard(&s_IdMusicVisCols, "Ritim Cubuk Adedi", "Gorsellestiricide gorunecek frekans sutun sayisi.", &g_Config.m_WnklMusicPlayerVisualizerColumns, 5, 10, "%s: %d");
	}
	// =========================================================================
	// SUBTAB 6: GUVENLIK & ARACLAR (STREAMER & TOOLS)
	// =========================================================================
	else if(s_CurSubTab == 6)
	{
		DoCategoryHeader("YAYINCI VE GIZLILIK", "Yayindayken veya video cekerken bilgilerinizi koruyun");
		static int s_IdStreamer, s_IdDdnetStreamer;
		DoModernFeatureCard(&s_IdStreamer, "Falconia Yayinci Modu", "Ekrandaki hassas bilgileri ve ozel mesajlari otomatik gizler.", &g_Config.m_WnklStreamerMode, "YAYIN");
		DoModernFeatureCard(&s_IdDdnetStreamer, "DDNet /save Sifrelerini Sansurle", "Sohbetteki save sifrelerini yildizlar (***).", &g_Config.m_ClStreamerMode, "GIZLILIK");

		DoCategoryHeader("ISTEMCI GUVENLIGI VE ARACLARI", "Pratik istemci araclari ve kayit");
		static int s_IdAntiQuit, s_IdAutoDemo, s_IdDemoMax, s_IdFastRespawn, s_IdAutoLogin, s_IdBrowserRef;
		DoModernFeatureCard(&s_IdAntiQuit, "Yanlislikla Cikmayi Onle (Anti Quit)", "ESC veya cikis tusuna basildiginda onay kutusu gosterir.", &g_Config.m_WnklAntiQuit, "GUVENLIK");
		DoModernFeatureCard(&s_IdAutoDemo, "Demolari Otomatik Kaydet", "Oynadiginiz tum turlari bilgisayariniza demo olarak kaydeder.", &g_Config.m_ClAutoDemoRecord);
		DoModernSliderCard(&s_IdDemoMax, "Maksimum Demo Sayisi", "Bilgisayarda saklanacak en fazla demo adedi.", &g_Config.m_ClAutoDemoMax, 1, 50, "%s: %d");
		DoModernFeatureCard(&s_IdFastRespawn, "Aninda Yeniden Dogma (Fast Respawn)", "Oldugunuz an beklemeden yeniden dogmanizi saglar.", &g_Config.m_ClFastRespawn);
		DoModernFeatureCard(&s_IdAutoLogin, "Sunucuya Giriste Otomatik /login Yap", "Kayitli sunucularda sifrenizi otomatik girer.", &g_Config.m_ClAutoLoginEnable);
		DoModernFeatureCard(&s_IdBrowserRef, "Sunucu Listesini Otomatik Yenile", "Sunucu tarayicisini arka planda duzenli gunceller.", &g_Config.m_WnklServerBrowserAutoRefresh);
	}
	// =========================================================================
	// SUBTAB 7: BILGI & GELISDIRICILER (ABOUT)
	// =========================================================================
	else
	{
		DoCategoryHeader("FALCONIA CLIENT HAKKINDA", "Gelistiriciler ve topluluk");

		auto RenderDevCard = [&](const char *pName, const char *pSkinName, const char *pBackupSkin, bool CustomColors, int FeetColor, int BodyColor, ColorRGBA ColorFeet = ColorRGBA(0, 0, 0, 0), ColorRGBA ColorBody = ColorRGBA(0, 0, 0, 0))
		{
			if(!MatchesSearch(pName) && !MatchesSearch("Falconia Client"))
				return;

			FlushCategoryHeader();
			AnyItemRendered = true;

			CUIRect Card;
			Content.HSplitTop(52.0f, &Card, &Content);
			Content.HSplitTop(6.0f, nullptr, &Content);
			s_WnklScrollRegion.AddRect(Card);

			Card.Draw(ColorRGBA(0.085f, 0.105f, 0.170f, 0.88f), IGraphics::CORNER_ALL, 6.0f);
			Card.DrawOutline(ColorRGBA(0.84f, 0.68f, 0.32f, 0.42f));
			CUIRect Accent(Card.x, Card.y + 4.0f, 3.0f, Card.h - 8.0f);
			Accent.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.5f);

			CUIRect TeeRect, TextRect;
			Card.VSplitLeft(56.0f, &TeeRect, &TextRect);
			RenderDevSkin(TeeRect.Center(), 44.0f, pSkinName, pBackupSkin, CustomColors, FeetColor, BodyColor, EMOTE_NORMAL, false, true, ColorFeet, ColorBody);

			TextRect.VSplitLeft(8.0f, nullptr, &TextRect);
			CUIRect NameRect, RoleRect;
			TextRect.HSplitMid(&NameRect, &RoleRect);

			TextRender()->TextColor(0.98f, 0.96f, 0.90f, 1.0f);
			Ui()->DoLabel(&NameRect, pName, 12.0f, TEXTALIGN_ML);

			TextRender()->TextColor(0.76f, 0.82f, 0.92f, 0.90f);
			Ui()->DoLabel(&RoleRect, "Falconia Client Gelistirici Ekibi", 9.5f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		};

		RenderDevCard("Kayn", "IceWitch_Snow", "default", false, 0, 0);
		RenderDevCard("Ny", "IceWitch_WinterCat", "default", false, 0, 0);

		// 1. Falconia Client Sürüm Bilgisi Kartı
		CUIRect VerCard;
		Content.HSplitTop(70.0f, &VerCard, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(VerCard);

		VerCard.Draw(ColorRGBA(0.085f, 0.105f, 0.170f, 0.90f), IGraphics::CORNER_ALL, 6.0f);
		VerCard.DrawOutline(ColorRGBA(0.84f, 0.68f, 0.32f, 0.50f));
		CUIRect VerAccent(VerCard.x, VerCard.y + 4.0f, 3.0f, VerCard.h - 8.0f);
		VerAccent.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.5f);

		CUIRect VerInner;
		VerCard.Margin(8.0f, &VerInner);
		VerInner.VSplitLeft(10.0f, nullptr, &VerInner);

		CUIRect VerTitleRow, VerDescRow1, VerDescRow2;
		VerInner.HSplitTop(18.0f, &VerTitleRow, &VerInner);
		VerInner.HSplitTop(16.0f, &VerDescRow1, &VerDescRow2);

		TextRender()->TextColor(0.96f, 0.84f, 0.50f, 1.0f);
		Ui()->DoLabel(&VerTitleRow, "FALCONIA CLIENT  •  WHITE HAWK EDITION", 11.5f, TEXTALIGN_ML);

		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.95f);
		Ui()->DoLabel(&VerDescRow1, "Sürüm: v3.12.0  ·  DDNet 20.1 Çekirdeği Üzerine İnşa Edilmiştir", 10.0f, TEXTALIGN_ML);

		TextRender()->TextColor(0.76f, 0.82f, 0.92f, 0.85f);
		Ui()->DoLabel(&VerDescRow2, "Krallıkların en zarifi ve en hızlısı — Griffith'in estetik vizyonuyla güçlendirildi.", 9.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// 2. Hızlı Kısayol Rehberi Kartı
		CUIRect GuideCard;
		Content.HSplitTop(105.0f, &GuideCard, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(GuideCard);

		GuideCard.Draw(ColorRGBA(0.075f, 0.095f, 0.155f, 0.90f), IGraphics::CORNER_ALL, 6.0f);
		GuideCard.DrawOutline(ColorRGBA(0.84f, 0.68f, 0.32f, 0.35f));
		CUIRect GuideAccent(GuideCard.x, GuideCard.y + 4.0f, 3.0f, GuideCard.h - 8.0f);
		GuideAccent.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.80f), IGraphics::CORNER_ALL, 1.5f);

		CUIRect GuideInner;
		GuideCard.Margin(8.0f, &GuideInner);
		GuideInner.VSplitLeft(10.0f, nullptr, &GuideInner);

		CUIRect GuideTitle;
		GuideInner.HSplitTop(18.0f, &GuideTitle, &GuideInner);
		TextRender()->TextColor(0.96f, 0.84f, 0.50f, 1.0f);
		Ui()->DoLabel(&GuideTitle, "HIZLI KISAYOL REHBERİ", 11.0f, TEXTALIGN_ML);

		static const char *const s_apFalconiaShortcuts[] = {
			"F1       — Oyun İçi Gelişmiş Konsol",
			"F2       — Falconia Hızlı Ayar Çekmecesi",
			"TAB      — Canlı Skor Tablosu ve Oyuncu Bilgisi",
		};

		for(const char *pShortLine : s_apFalconiaShortcuts)
		{
			CUIRect ShortRow;
			GuideInner.HSplitTop(16.0f, &ShortRow, &GuideInner);
			TextRender()->TextColor(0.86f, 0.90f, 0.98f, 0.90f);
			Ui()->DoLabel(&ShortRow, pShortLine, 10.0f, TEXTALIGN_ML);
		}
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// 3. Dahili Falconia Donanım ve Sistem Kartı
		CUIRect FeatCard;
		Content.HSplitTop(65.0f, &FeatCard, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_WnklScrollRegion.AddRect(FeatCard);

		FeatCard.Draw(ColorRGBA(0.065f, 0.080f, 0.135f, 0.88f), IGraphics::CORNER_ALL, 6.0f);
		FeatCard.DrawOutline(ColorRGBA(0.84f, 0.68f, 0.32f, 0.30f));
		CUIRect FeatAccent(FeatCard.x, FeatCard.y + 4.0f, 3.0f, FeatCard.h - 8.0f);
		FeatAccent.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.60f), IGraphics::CORNER_ALL, 1.5f);

		CUIRect FeatInner;
		FeatCard.Margin(8.0f, &FeatInner);
		FeatInner.VSplitLeft(10.0f, nullptr, &FeatInner);

		CUIRect FeatTitle, FeatDesc1, FeatDesc2;
		FeatInner.HSplitTop(18.0f, &FeatTitle, &FeatInner);
		FeatInner.HSplitTop(15.0f, &FeatDesc1, &FeatDesc2);

		TextRender()->TextColor(0.96f, 0.84f, 0.50f, 1.0f);
		Ui()->DoLabel(&FeatTitle, "DAHİLİ FALCONIA DONANIM & YAZILIM SİSTEMLERİ", 11.0f, TEXTALIGN_ML);

		TextRender()->TextColor(0.86f, 0.90f, 0.98f, 0.90f);
		Ui()->DoLabel(&FeatDesc1, "• Donanımsal Snap Tap (SOCD), Sub-Tick Fast Inputs ve Girdi Debounce", 9.5f, TEXTALIGN_ML);
		TextRender()->TextColor(0.76f, 0.82f, 0.92f, 0.85f);
		Ui()->DoLabel(&FeatDesc2, "• Kristal Müzik Çalar, Dinamik Arka Plan Motoru ve Gelişmiş VFX Sistemleri", 9.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	if(!AnyItemRendered)
	{
		CUIRect EmptyRect;
		Content.HSplitTop(60.0f, &EmptyRect, &Content);
		s_WnklScrollRegion.AddRect(EmptyRect);
		TextRender()->TextColor(0.75f, 0.70f, 0.78f, 0.85f);
		const char *pEmptyMsg = s_OnlyEnabled ? "Bu sekmede açık özellik bulunamadı." : "Arama kriterine uygun özellik bulunamadı.";
		Ui()->DoLabel(&EmptyRect, pEmptyMsg, 11.5f, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	// 5. Scroll End
	CUIRect ScrollEnd;
	ScrollEnd.x = Content.x;
	ScrollEnd.y = Content.y + 8.0f;
	ScrollEnd.w = Content.w;
	ScrollEnd.h = 0.0f;
	s_WnklScrollRegion.AddRect(ScrollEnd);
	s_WnklScrollRegion.End();
}
