#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_FAST_INPUTS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_FAST_INPUTS_H

#include <engine/shared/config.h>
#include <game/client/components/menus.h>
#include <algorithm>
#include <cmath>

static void RenderFastInputsSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static int s_SelectedMode = WNKL_INPUTS_FAST;
	if(g_Config.m_WnklInputs != WNKL_INPUTS_OFF)
		s_SelectedMode = g_Config.m_WnklInputs;
	else if(s_SelectedMode == WNKL_INPUTS_OFF)
		s_SelectedMode = WNKL_INPUTS_FAST;

	static CButtonContainer s_aModeButtons[6];
	static int s_SliderOffsetId;

	static const char *gs_apModeNames[6] = {
		"Fast", "Best", "Saiko", "Delta", "F", "Cloud"
	};
	static const int gs_aModeValues[6] = {
		WNKL_INPUTS_FAST, WNKL_INPUTS_BEST, WNKL_INPUTS_SAIKO,
		WNKL_INPUTS_DELTA, WNKL_INPUTS_F, WNKL_INPUTS_CLOUD
	};

	const float SectionHeight = 188.0f;
	CUIRect Section, Content, Header, CheckboxRow, ModeRow, OffsetRow, OtherTeesRow, SubTickRow, AutoMarginRow;

	WnklMenuBeginSection(View, Section, Content, SectionHeight);
	if(pMenus->IsFirstRunSetupStepActive(CMenus::FIRST_RUN_SETUP_FAST_INPUTS))
		pMenus->RegisterFirstRunFocus(CMenus::FIRST_RUN_SETUP_FAST_INPUTS, Section);

	// 1. Header: "Inputs"
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Header, &Content);
	pUi->TextRender()->TextColor(0.96f, 0.82f, 0.44f, 1.0f);
	pUi->DoLabel(&Header, "Inputs", WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 2. Modern Toggle Switch: "Enable Inputs"
	Content.HSplitTop(22.0f, &CheckboxRow, &Content);
	int InputsEnabled = (g_Config.m_WnklInputs != WNKL_INPUTS_OFF) ? 1 : 0;
	CUIRect SwitchLabel, SwitchPart;
	CheckboxRow.VSplitRight(90.0f, &SwitchLabel, &SwitchPart);
	pUi->TextRender()->TextColor(InputsEnabled ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.80f, 0.82f, 0.90f, 0.85f));
	pUi->DoLabel(&SwitchLabel, WNKLLocalize("Hızlı Girdi Protokolü (Enable Inputs)"), 11.0f, TEXTALIGN_ML);
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect StatusBadge, ToggleBox;
	SwitchPart.VSplitLeft(38.0f, &StatusBadge, &ToggleBox);
	if(InputsEnabled)
	{
		pUi->TextRender()->TextColor(0.92f, 0.78f, 0.38f, 1.0f);
		pUi->DoLabel(&StatusBadge, "AÇIK", 9.0f, TEXTALIGN_MC);
	}
	else
	{
		pUi->TextRender()->TextColor(0.55f, 0.50f, 0.58f, 0.70f);
		pUi->DoLabel(&StatusBadge, "KAPALI", 9.0f, TEXTALIGN_MC);
	}
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect Track(ToggleBox.x + 4.0f, ToggleBox.y + (ToggleBox.h - 13.0f) / 2.0f, 26.0f, 13.0f);
	Track.Draw(InputsEnabled ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.5f);
	const float KnobX = InputsEnabled ? (Track.x + Track.w - 11.0f) : (Track.x + 2.0f);
	CUIRect Knob(KnobX, Track.y + 2.0f, 9.0f, 9.0f);
	Knob.Draw(ColorRGBA(0.98f, 0.98f, 0.98f, 1.0f), IGraphics::CORNER_ALL, 4.5f);

	static CButtonContainer s_BtnInputsToggle;
	if(pUi->DoButtonLogic(&s_BtnInputsToggle, 0, &CheckboxRow, BUTTONFLAG_LEFT) & 1)
	{
		InputsEnabled ^= 1;
		if(InputsEnabled)
		{
			g_Config.m_WnklInputs = s_SelectedMode;
			g_Config.m_TcFastInput = 1;
		}
		else
		{
			g_Config.m_WnklInputs = WNKL_INPUTS_OFF;
			g_Config.m_TcFastInput = 0;
		}
	}
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 3. Segmented Mode Bar: [ Fast ][ Best ][ Saiko ][ Delta ][ F ][ Cloud ]
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &ModeRow, &Content);
	const float ButtonWidth = ModeRow.w / 6.0f;
	for(int i = 0; i < 6; ++i)
	{
		CUIRect Btn;
		ModeRow.VSplitLeft(ButtonWidth, &Btn, &ModeRow);
		const int ModeVal = gs_aModeValues[i];
		const bool Active = (s_SelectedMode == ModeVal);
		const int Corners = (i == 0) ? IGraphics::CORNER_L : ((i == 5) ? IGraphics::CORNER_R : IGraphics::CORNER_NONE);

		const bool Hovered = pUi->MouseHovered(&Btn);

		ColorRGBA BtnBg;
		ColorRGBA TextCol;
		if(Active)
		{
			BtnBg = ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f);
			TextCol = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else if(Hovered)
		{
			BtnBg = ColorRGBA(0.20f, 0.25f, 0.38f, 0.92f);
			TextCol = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else
		{
			BtnBg = ColorRGBA(0.095f, 0.115f, 0.180f, 0.88f);
			TextCol = ColorRGBA(0.82f, 0.86f, 0.94f, 1.0f);
		}

		Btn.Draw(BtnBg, Corners, 4.0f);
		pUi->TextRender()->TextColor(TextCol);
		pUi->DoLabel(&Btn, gs_apModeNames[i], 10.0f, TEXTALIGN_MC);
		pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		if(pUi->DoButtonLogic(&s_aModeButtons[i], Active ? 1 : 0, &Btn, BUTTONFLAG_LEFT) & 1)
		{
			s_SelectedMode = ModeVal;
			if(g_Config.m_WnklInputs != WNKL_INPUTS_OFF)
				g_Config.m_WnklInputs = ModeVal;
		}
	}
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 4. Slider Row: "Prediction offset" on left, capsule slider with value text on right
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &OffsetRow, &Content);
	CUIRect OffsetLabel, OffsetSlider;
	OffsetRow.VSplitMid(&OffsetLabel, &OffsetSlider, 6.0f);
	pUi->DoLabel(&OffsetLabel, WNKLLocalize("Prediction offset"), WNKL_MENU_FONT_SIZE, TEXTALIGN_ML);

	int *pSliderVal = nullptr;
	int MinVal = 0;
	int MaxVal = 500;
	int Step = 1;
	char aValueBuf[64] = "";

	switch(s_SelectedMode)
	{
	case WNKL_INPUTS_FAST:
		pSliderVal = &g_Config.m_TcFastInputAmount;
		MinVal = 1;
		MaxVal = 100;
		Step = 1;
		str_format(aValueBuf, sizeof(aValueBuf), "%dms", *pSliderVal);
		break;
	case WNKL_INPUTS_BEST:
		pSliderVal = &g_Config.m_WnklProInputAmount;
		MinVal = 0;
		MaxVal = 1000;
		Step = 5;
		str_format(aValueBuf, sizeof(aValueBuf), "%.2f ticks", *pSliderVal / 100.0f);
		break;
	case WNKL_INPUTS_SAIKO:
		pSliderVal = &g_Config.m_WnklSaikoInputAmount;
		MinVal = 0;
		MaxVal = 500;
		Step = 5;
		str_format(aValueBuf, sizeof(aValueBuf), "%.2f ticks", *pSliderVal / 100.0f);
		break;
	case WNKL_INPUTS_DELTA:
		pSliderVal = &g_Config.m_WnklDeltaInputAmount;
		MinVal = 0;
		MaxVal = 500;
		Step = 5;
		str_format(aValueBuf, sizeof(aValueBuf), "%.2f ticks", *pSliderVal / 100.0f);
		break;
	case WNKL_INPUTS_F:
		pSliderVal = &g_Config.m_WnklFInputAmount;
		MinVal = 0;
		MaxVal = 5000;
		Step = 25;
		str_format(aValueBuf, sizeof(aValueBuf), "%.2f ticks", *pSliderVal / 1000.0f);
		break;
	case WNKL_INPUTS_CLOUD:
		pSliderVal = &g_Config.m_WnklCloudInputAmount;
		MinVal = 0;
		MaxVal = 500;
		Step = 5;
		str_format(aValueBuf, sizeof(aValueBuf), "%.2f ticks", *pSliderVal / 100.0f);
		break;
	default:
		pSliderVal = &g_Config.m_TcFastInputAmount;
		MinVal = 1;
		MaxVal = 100;
		Step = 1;
		str_format(aValueBuf, sizeof(aValueBuf), "%dms", *pSliderVal);
		break;
	}

	const bool SliderHovered = pUi->MouseHovered(&OffsetSlider);
	const bool SliderActive = pUi->CheckActiveItem(&s_SliderOffsetId);

	if(pUi->MouseButtonClicked(0) && SliderHovered)
		pUi->SetActiveItem(&s_SliderOffsetId);

	if(SliderActive)
	{
		if(!pUi->MouseButton(0))
			pUi->SetActiveItem(nullptr);
		else
		{
			const float Fraction = std::clamp((pUi->MouseX() - OffsetSlider.x) / OffsetSlider.w, 0.0f, 1.0f);
			*pSliderVal = MinVal + (int)std::round(Fraction * (MaxVal - MinVal));
		}
	}

	if(SliderHovered)
	{
		if(pUi->Input()->KeyPress(KEY_MOUSE_WHEEL_UP))
			*pSliderVal = minimum(*pSliderVal + Step, MaxVal);
		if(pUi->Input()->KeyPress(KEY_MOUSE_WHEEL_DOWN))
			*pSliderVal = maximum(*pSliderVal - Step, MinVal);
	}

	// Slider background
	OffsetSlider.Draw(ColorRGBA(0.10f, 0.13f, 0.21f, 0.95f), IGraphics::CORNER_ALL, 4.0f);

	// Slider fill
	const float FillRatio = (MaxVal > MinVal) ? std::clamp((float)(*pSliderVal - MinVal) / (float)(MaxVal - MinVal), 0.0f, 1.0f) : 0.0f;
	CUIRect FillRect = OffsetSlider;
	FillRect.w = maximum(4.0f, OffsetSlider.w * FillRatio);
	FillRect.Draw(ColorRGBA(0.84f, 0.68f, 0.30f, 1.0f), IGraphics::CORNER_ALL, 4.0f);

	// Slider border
	CUIRect SliderBorder = OffsetSlider;
	SliderBorder.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.50f));

	// Centered value text
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	pUi->DoLabel(&OffsetSlider, aValueBuf, 10.5f, TEXTALIGN_MC);

	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// Modern Pill Toggle Helper for Input options
	auto DoFastInputPillRow = [&](CUIRect &Row, const char *pLabelText, int &Val) {
		const bool IsActive = (Val != 0);
		const bool IsHovered = pUi->MouseHovered(&Row);
		if(IsHovered)
			Row.Draw(ColorRGBA(0.12f, 0.16f, 0.26f, 0.45f), IGraphics::CORNER_ALL, 4.0f);

		CUIRect LblPart, TogglePart;
		Row.VSplitRight(90.0f, &LblPart, &TogglePart);
		pUi->TextRender()->TextColor(IsActive ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.80f, 0.82f, 0.90f, 0.85f));
		pUi->DoLabel(&LblPart, pLabelText, 10.5f, TEXTALIGN_ML);
		pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect PillStatusBadge, PillToggleBox;
		TogglePart.VSplitLeft(38.0f, &PillStatusBadge, &PillToggleBox);
		if(IsActive)
		{
			pUi->TextRender()->TextColor(0.92f, 0.78f, 0.38f, 1.0f);
			pUi->DoLabel(&PillStatusBadge, "AÇIK", 9.0f, TEXTALIGN_MC);
		}
		else
		{
			pUi->TextRender()->TextColor(0.55f, 0.50f, 0.58f, 0.70f);
			pUi->DoLabel(&PillStatusBadge, "KAPALI", 9.0f, TEXTALIGN_MC);
		}
		pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect PillTrack(PillToggleBox.x + 4.0f, PillToggleBox.y + (PillToggleBox.h - 13.0f) / 2.0f, 26.0f, 13.0f);
		PillTrack.Draw(IsActive ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.5f);
		const float PillKnobX = IsActive ? (PillTrack.x + PillTrack.w - 11.0f) : (PillTrack.x + 2.0f);
		CUIRect PillKnob(PillKnobX, PillTrack.y + 2.0f, 9.0f, 9.0f);
		PillKnob.Draw(ColorRGBA(0.98f, 0.98f, 0.98f, 1.0f), IGraphics::CORNER_ALL, 4.5f);

		if(pUi->DoButtonLogic(&Val, 0, &Row, BUTTONFLAG_LEFT) & 1)
			Val ^= 1;
	};

	// 5. Pill Toggle: "<Mode> input others"
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &OtherTeesRow, &Content);
	switch(s_SelectedMode)
	{
	case WNKL_INPUTS_FAST:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları Fast Input ile Tahmin Et"), g_Config.m_TcFastInputOthers);
		break;
	case WNKL_INPUTS_BEST:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları Best Input ile Tahmin Et"), g_Config.m_WnklProInputOthers);
		break;
	case WNKL_INPUTS_SAIKO:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları Saiko Input ile Tahmin Et"), g_Config.m_WnklSaikoInputOthers);
		break;
	case WNKL_INPUTS_DELTA:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları Delta Input ile Tahmin Et"), g_Config.m_WnklDeltaInputOthers);
		break;
	case WNKL_INPUTS_F:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları F Input ile Tahmin Et"), g_Config.m_WnklFInputOthers);
		break;
	case WNKL_INPUTS_CLOUD:
		DoFastInputPillRow(OtherTeesRow, WNKLLocalize("Diğer Oyuncuları Cloud Input ile Tahmin Et"), g_Config.m_WnklCloudInputOthers);
		break;
	default:
		break;
	}
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 6. Pill Toggle: "Sub-Tick aiming"
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &SubTickRow, &Content);
	DoFastInputPillRow(SubTickRow, WNKLLocalize("Sub-Tick Nişan Alma Hassasiyeti"), g_Config.m_ClSubTickAiming);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	// 7. Pill Toggle: "Auto margin"
	Content.HSplitTop(WNKL_MENU_LINE_SIZE, &AutoMarginRow, &Content);
	DoFastInputPillRow(AutoMarginRow, WNKLLocalize("Otomatik Ping Toleransı (Auto Margin)"), g_Config.m_WnklAutoMargin);
}

static void RenderSnapTapSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	const float SectionHeight = 56.0f;
	CUIRect Section, Content, Header, CheckboxRow;

	WnklMenuBeginSection(View, Section, Content, SectionHeight);

	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Header, &Content);
	pUi->TextRender()->TextColor(0.96f, 0.82f, 0.44f, 1.0f);
	pUi->DoLabel(&Header, "Snap Tap (SOCD)", WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	Content.HSplitTop(22.0f, &CheckboxRow, &Content);
	const bool Active = (g_Config.m_WnklSnapTap != 0);
	CUIRect SwitchLabel, SwitchPart;
	CheckboxRow.VSplitRight(90.0f, &SwitchLabel, &SwitchPart);
	pUi->TextRender()->TextColor(Active ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.80f, 0.82f, 0.90f, 0.85f));
	pUi->DoLabel(&SwitchLabel, WNKLLocalize("Snap Tap Modu (SOCD Yön Önceliği)"), 11.0f, TEXTALIGN_ML);
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect StatusBadge, ToggleBox;
	SwitchPart.VSplitLeft(38.0f, &StatusBadge, &ToggleBox);
	if(Active)
	{
		pUi->TextRender()->TextColor(0.92f, 0.78f, 0.38f, 1.0f);
		pUi->DoLabel(&StatusBadge, "AÇIK", 9.0f, TEXTALIGN_MC);
	}
	else
	{
		pUi->TextRender()->TextColor(0.55f, 0.50f, 0.58f, 0.70f);
		pUi->DoLabel(&StatusBadge, "KAPALI", 9.0f, TEXTALIGN_MC);
	}
	pUi->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect Track(ToggleBox.x + 4.0f, ToggleBox.y + (ToggleBox.h - 13.0f) / 2.0f, 26.0f, 13.0f);
	Track.Draw(Active ? ColorRGBA(0.86f, 0.70f, 0.32f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.5f);
	const float KnobX = Active ? (Track.x + Track.w - 11.0f) : (Track.x + 2.0f);
	CUIRect Knob(KnobX, Track.y + 2.0f, 9.0f, 9.0f);
	Knob.Draw(ColorRGBA(0.98f, 0.98f, 0.98f, 1.0f), IGraphics::CORNER_ALL, 4.5f);

	static CButtonContainer s_BtnSnapToggle;
	if(pUi->DoButtonLogic(&s_BtnSnapToggle, 0, &CheckboxRow, BUTTONFLAG_LEFT) & 1)
	{
		g_Config.m_WnklSnapTap ^= 1;
	}
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_GENERAL_MENUS_WNKL_GENERAL_FAST_INPUTS_H
