/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */

#include "menus.h"
#include "countryflags.h"
#include <game/client/ui_scrollregion.h>

#include <base/color.h>
#include <base/log.h>
#include <base/math.h>
#include <base/system.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/client/updater.h>
#include <engine/config.h>
#include <engine/editor.h>
#include <engine/font_icons.h>
#include <engine/friends.h>
#include <engine/gfx/image_manipulation.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <generated/client_data.h>
#include <generated/protocol.h>

#include <game/client/components/wnkl/menus_wnkl_common.h>
#include <game/client/components/wnkl/wnkl.h>
#include <game/client/lineinput.h>
#include <game/client/animstate.h>
#include <game/client/components/binds.h>
#include <game/client/components/console.h>
#include <game/client/components/key_binder.h>
#include <game/client/components/menu_background.h>
#include <game/client/components/sounds.h>
#include <game/client/gameclient.h>
#include <game/client/ui_listbox.h>
#include <game/localization.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <vector>

using namespace std::chrono_literals;

ColorRGBA CMenus::ms_GuiColor;
ColorRGBA CMenus::ms_ColorTabbarInactiveOutgame;
ColorRGBA CMenus::ms_ColorTabbarActiveOutgame;
ColorRGBA CMenus::ms_ColorTabbarHoverOutgame;
ColorRGBA CMenus::ms_ColorTabbarInactive;
ColorRGBA CMenus::ms_ColorTabbarActive = ColorRGBA(0, 0, 0, 0.5f);
ColorRGBA CMenus::ms_ColorTabbarHover;
ColorRGBA CMenus::ms_ColorTabbarInactiveIngame;
ColorRGBA CMenus::ms_ColorTabbarActiveIngame;
ColorRGBA CMenus::ms_ColorTabbarHoverIngame;

float CMenus::ms_ButtonHeight = 25.0f;
float CMenus::ms_ListheaderHeight = 17.0f;

CMenus::CMenus()
{
	m_Popup = POPUP_NONE;
	m_MenuPage = 0;
	m_GamePage = PAGE_GAME;

	m_NeedRestartGraphics = false;
	m_NeedRestartSound = false;
	m_NeedRestartUpdate = false;
	m_NeedSendinfo = false;
	m_NeedSendDummyinfo = false;
	m_MenuActive = true;
	m_ShowStart = true;
	str_copy(m_aCurrentDemoFolder, "demos");
	m_DemolistStorageType = IStorage::TYPE_ALL;
	m_DemoPlayerState = DEMOPLAYER_NONE;
	m_Dummy = 0;
	for(SUIAnimator &Animator : m_aAnimatorsSettingsTab)
	{
		Animator.m_XOffset = -1.0f;
		Animator.m_YOffset = -1.0f;
		Animator.m_HOffset = 2.0f;
		Animator.m_WOffset = 2.0f;
		Animator.m_ScaleLabel = true;
		Animator.m_RepositionLabel = false;
	}

	for(SUIAnimator &Animator : m_aAnimatorsBigPage)
	{
		Animator.m_YOffset = -5.0f;
		Animator.m_HOffset = 5.0f;
	}

	for(SUIAnimator &Animator : m_aAnimatorsSmallPage)
	{
		Animator.m_YOffset = -2.5f;
		Animator.m_HOffset = 2.5f;
	}

	m_PasswordInput.SetBuffer(g_Config.m_Password, sizeof(g_Config.m_Password));
	m_PasswordInput.SetHidden(true);
}

int CMenus::DoButton_Toggle(const void *pId, int Checked, const CUIRect *pRect, bool Active, const unsigned Flags)
{
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_GUIBUTTONS].m_Id);
	Graphics()->QuadsBegin();
	if(!Active)
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 0.5f);
	Graphics()->SelectSprite(Checked ? SPRITE_GUIBUTTON_ON : SPRITE_GUIBUTTON_OFF);
	IGraphics::CQuadItem QuadItem(pRect->x, pRect->y, pRect->w, pRect->h);
	Graphics()->QuadsDrawTL(&QuadItem, 1);
	if(Ui()->HotItem() == pId && Active)
	{
		Graphics()->SelectSprite(SPRITE_GUIBUTTON_HOVER);
		QuadItem = IGraphics::CQuadItem(pRect->x, pRect->y, pRect->w, pRect->h);
		Graphics()->QuadsDrawTL(&QuadItem, 1);
	}
	Graphics()->QuadsEnd();

	return Active ? Ui()->DoButtonLogic(pId, Checked, pRect, Flags) : 0;
}

int CMenus::DoButton_Menu(CButtonContainer *pButtonContainer, const char *pText, int Checked, const CUIRect *pRect, const unsigned Flags, const char *pImageName, int Corners, float Rounding, float FontFactor, ColorRGBA Color)
{
	CUIRect Text = *pRect;

	if(Checked)
		Color = ColorRGBA(0.6f, 0.6f, 0.6f, 0.5f);
	else // TClient, why was this not here? ig they never use "checked" anywhere important
		Color.a *= Ui()->ButtonColorMul(pButtonContainer);

	pRect->Draw(Color, Corners, Rounding);

	if(pImageName)
	{
		CUIRect Image;
		pRect->VSplitRight(pRect->h * 4.0f, &Text, &Image); // always correct ratio for image

		// render image
		const CMenuImage *pImage = FindMenuImage(pImageName);
		if(pImage)
		{
			Graphics()->TextureSet(Ui()->HotItem() == pButtonContainer ? pImage->m_OrgTexture : pImage->m_GreyTexture);
			Graphics()->WrapClamp();
			Graphics()->QuadsBegin();
			Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
			IGraphics::CQuadItem QuadItem(Image.x, Image.y, Image.w, Image.h);
			Graphics()->QuadsDrawTL(&QuadItem, 1);
			Graphics()->QuadsEnd();
			Graphics()->WrapNormal();
		}
	}

	Text.HMargin(pRect->h >= 20.0f ? 2.0f : 1.0f, &Text);
	Text.HMargin((Text.h * FontFactor) / 2.0f, &Text);
	Ui()->DoLabel(&Text, pText, Text.h * CUi::ms_FontmodHeight, TEXTALIGN_MC);

	return Ui()->DoButtonLogic(pButtonContainer, Checked, pRect, Flags);
}

int CMenus::DoButton_MenuTab(CButtonContainer *pButtonContainer, const char *pText, int Checked, const CUIRect *pRect, int Corners, SUIAnimator *pAnimator, const ColorRGBA *pDefaultColor, const ColorRGBA *pActiveColor, const ColorRGBA *pHoverColor, float EdgeRounding, const CCommunityIcon *pCommunityIcon)
{
	const bool MouseInside = Ui()->HotItem() == pButtonContainer;
	CUIRect Rect = *pRect;

	if(pAnimator != nullptr)
	{
		auto Time = time_get_nanoseconds();

		if(pAnimator->m_Time + 100ms < Time)
		{
			pAnimator->m_Value = pAnimator->m_Active ? 1 : 0;
			pAnimator->m_Time = Time;
		}

		pAnimator->m_Active = Checked || MouseInside;

		if(pAnimator->m_Active)
			pAnimator->m_Value = std::clamp<float>(pAnimator->m_Value + (Time - pAnimator->m_Time).count() / (double)std::chrono::nanoseconds(100ms).count(), 0, 1);
		else
			pAnimator->m_Value = std::clamp<float>(pAnimator->m_Value - (Time - pAnimator->m_Time).count() / (double)std::chrono::nanoseconds(100ms).count(), 0, 1);

		Rect.w += pAnimator->m_Value * pAnimator->m_WOffset;
		Rect.h += pAnimator->m_Value * pAnimator->m_HOffset;
		Rect.x += pAnimator->m_Value * pAnimator->m_XOffset;
		Rect.y += pAnimator->m_Value * pAnimator->m_YOffset;

		pAnimator->m_Time = Time;
	}

	if(Checked)
	{
		ColorRGBA ColorMenuTab = ms_ColorTabbarActive;
		if(pActiveColor)
			ColorMenuTab = *pActiveColor;

		Rect.Draw(ColorMenuTab, Corners, EdgeRounding);

		// Falconia Royal Gold active glow indicator underline
		CUIRect ActiveLine;
		Rect.HSplitBottom(2.5f, nullptr, &ActiveLine);
		ActiveLine.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_NONE, 0.0f);
	}
	else
	{
		if(MouseInside)
		{
			ColorRGBA HoverColorMenuTab = ms_ColorTabbarHover;
			if(pHoverColor)
				HoverColorMenuTab = *pHoverColor;

			Rect.Draw(HoverColorMenuTab, Corners, EdgeRounding);

			CUIRect HoverLine;
			Rect.HSplitBottom(1.5f, nullptr, &HoverLine);
			HoverLine.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.70f), IGraphics::CORNER_NONE, 0.0f);
		}
		else
		{
			ColorRGBA ColorMenuTab = ms_ColorTabbarInactive;
			if(pDefaultColor)
				ColorMenuTab = *pDefaultColor;

			Rect.Draw(ColorMenuTab, Corners, EdgeRounding);
		}
	}

	if(pAnimator != nullptr)
	{
		if(pAnimator->m_RepositionLabel)
		{
			Rect.x += Rect.w - pRect->w + Rect.x - pRect->x;
			Rect.y += Rect.h - pRect->h + Rect.y - pRect->y;
		}

		if(!pAnimator->m_ScaleLabel)
		{
			Rect.w = pRect->w;
			Rect.h = pRect->h;
		}
	}

	if(pCommunityIcon)
	{
		CUIRect CommunityIcon;
		Rect.Margin(2.0f, &CommunityIcon);
		m_CommunityIcons.Render(pCommunityIcon, CommunityIcon, true);
	}
	else
	{
		CUIRect Label;
		Rect.HMargin(2.0f, &Label);
		Ui()->DoLabel(&Label, pText, Label.h * CUi::ms_FontmodHeight, TEXTALIGN_MC);
	}

	return Ui()->DoButtonLogic(pButtonContainer, Checked, pRect, BUTTONFLAG_LEFT);
}

int CMenus::DoButton_GridHeader(const void *pId, const char *pText, int Checked, const CUIRect *pRect, int Align)
{
	if(Checked == 2)
		pRect->Draw(ColorRGBA(1, 0.98f, 0.5f, 0.55f), IGraphics::CORNER_T, 5.0f);
	else if(Checked)
		pRect->Draw(ColorRGBA(1, 1, 1, 0.5f), IGraphics::CORNER_T, 5.0f);

	CUIRect Temp;
	pRect->VMargin(5.0f, &Temp);
	Ui()->DoLabel(&Temp, pText, pRect->h * CUi::ms_FontmodHeight, Align);
	return Ui()->DoButtonLogic(pId, Checked, pRect, BUTTONFLAG_LEFT);
}

int CMenus::DoButton_Favorite(const void *pButtonId, const void *pParentId, bool Checked, const CUIRect *pRect)
{
	if(Checked || (pParentId != nullptr && Ui()->HotItem() == pParentId) || Ui()->HotItem() == pButtonId)
	{
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		const float Alpha = Ui()->HotItem() == pButtonId ? 0.2f : 0.0f;
		TextRender()->TextColor(Checked ? ColorRGBA(1.0f, 0.85f, 0.3f, 0.8f + Alpha) : ColorRGBA(0.5f, 0.5f, 0.5f, 0.8f + Alpha));
		SLabelProperties Props;
		Props.m_MaxWidth = pRect->w;
		Ui()->DoLabel(pRect, FontIcon::STAR, 12.0f, TEXTALIGN_MC, Props);
		TextRender()->TextColor(TextRender()->DefaultTextColor());
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	}
	return Ui()->DoButtonLogic(pButtonId, 0, pRect, BUTTONFLAG_LEFT);
}

int CMenus::DoButton_CheckBox_Common(const void *pId, const char *pText, const char *pBoxText, const CUIRect *pRect, const unsigned Flags)
{
	CUIRect Box, Label;
	pRect->VSplitLeft(pRect->h, &Box, &Label);
	Label.VSplitLeft(5.0f, nullptr, &Label);

	Box.Margin(2.0f, &Box);
	Box.Draw(ColorRGBA(1, 1, 1, 0.25f * Ui()->ButtonColorMul(pId)), IGraphics::CORNER_ALL, 3.0f);

	const bool Checkable = *pBoxText == 'X';
	if(Checkable)
	{
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT);
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		Ui()->DoLabel(&Box, FontIcon::CHECK, Box.h * CUi::ms_FontmodHeight, TEXTALIGN_MC);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	}
	else
		Ui()->DoLabel(&Box, pBoxText, Box.h * CUi::ms_FontmodHeight, TEXTALIGN_MC);

	TextRender()->SetRenderFlags(0);
	Ui()->DoLabel(&Label, pText, Box.h * CUi::ms_FontmodHeight, TEXTALIGN_ML);

	return Ui()->DoButtonLogic(pId, 0, pRect, Flags);
}

void CMenus::DoLaserPreview(const CUIRect *pRect, const ColorHSLA LaserOutlineColor, const ColorHSLA LaserInnerColor, const int LaserType)
{
	CUIRect Section = *pRect;
	vec2 From = vec2(Section.x + 30.0f, Section.y + Section.h / 2.0f);
	vec2 Pos = vec2(Section.x + Section.w - 20.0f, Section.y + Section.h / 2.0f);

	const ColorRGBA OuterColor = color_cast<ColorRGBA>(ColorHSLA(LaserOutlineColor));
	const ColorRGBA InnerColor = color_cast<ColorRGBA>(ColorHSLA(LaserInnerColor));
	const float TicksHead = Client()->GlobalTime() * Client()->GameTickSpeed();

	// TicksBody = 4.0 for less laser width for weapon alignment
	GameClient()->m_Items.RenderLaser(From, Pos, OuterColor, InnerColor, 4.0f, TicksHead, LaserType);

	switch(LaserType)
	{
	case LASERTYPE_RIFLE:
		Graphics()->TextureSet(GameClient()->m_GameSkin.m_SpriteWeaponLaser);
		Graphics()->SelectSprite(SPRITE_WEAPON_LASER_BODY);
		Graphics()->QuadsBegin();
		Graphics()->QuadsSetSubset(0, 0, 1, 1);
		Graphics()->DrawSprite(Section.x + 30.0f, Section.y + Section.h / 2.0f, 60.0f);
		Graphics()->QuadsEnd();
		break;
	case LASERTYPE_SHOTGUN:
		Graphics()->TextureSet(GameClient()->m_GameSkin.m_SpriteWeaponShotgun);
		Graphics()->SelectSprite(SPRITE_WEAPON_SHOTGUN_BODY);
		Graphics()->QuadsBegin();
		Graphics()->QuadsSetSubset(0, 0, 1, 1);
		Graphics()->DrawSprite(Section.x + 30.0f, Section.y + Section.h / 2.0f, 60.0f);
		Graphics()->QuadsEnd();
		break;
	case LASERTYPE_DRAGGER:
	{
		CTeeRenderInfo TeeRenderInfo;
		TeeRenderInfo.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
		TeeRenderInfo.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
		TeeRenderInfo.m_Size = 64.0f;
		RenderTools()->RenderTee(CAnimState::GetIdle(), &TeeRenderInfo, EMOTE_NORMAL, vec2(-1, 0), Pos);
		break;
	}
	case LASERTYPE_FREEZE:
	{
		CTeeRenderInfo TeeRenderInfo;
		if(g_Config.m_ClShowNinja)
			TeeRenderInfo.Apply(GameClient()->m_Skins.Find("x_ninja"));
		else
			TeeRenderInfo.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
		TeeRenderInfo.m_TeeRenderFlags = TEE_EFFECT_FROZEN;
		TeeRenderInfo.m_Size = 64.0f;
		TeeRenderInfo.m_ColorBody = ColorRGBA(1, 1, 1);
		TeeRenderInfo.m_ColorFeet = ColorRGBA(1, 1, 1);
		RenderTools()->RenderTee(CAnimState::GetIdle(), &TeeRenderInfo, EMOTE_PAIN, vec2(1, 0), From);
		GameClient()->m_Effects.FreezingFlakes(From, vec2(32, 32), 1.0f);
		break;
	}
	default:
		GameClient()->m_Items.RenderLaser(From, From, OuterColor, InnerColor, 4.0f, TicksHead, LaserType);
	}
}

void CMenus::UnloadMenuImages()
{
	for(CMenuImage &Image : m_vMenuImages)
	{
		Graphics()->UnloadTexture(&Image.m_OrgTexture);
		Graphics()->UnloadTexture(&Image.m_GreyTexture);
	}
	m_vMenuImages.clear();
}

bool CMenus::DoLine_RadioMenu(CUIRect &View, const char *pLabel, std::vector<CButtonContainer> &vButtonContainers, const std::vector<const char *> &vLabels, const std::vector<int> &vValues, int &Value)
{
	dbg_assert(vButtonContainers.size() == vValues.size(), "vButtonContainers and vValues must have the same size");
	dbg_assert(vButtonContainers.size() == vLabels.size(), "vButtonContainers and vLabels must have the same size");
	const int N = vButtonContainers.size();
	const float Spacing = 2.0f;
	const float ButtonHeight = 20.0f;
	CUIRect Label, Buttons;
	View.HSplitTop(Spacing, nullptr, &View);
	View.HSplitTop(ButtonHeight, &Buttons, &View);
	Buttons.VSplitMid(&Label, &Buttons, 10.0f);
	Buttons.HMargin(2.0f, &Buttons);
	Ui()->DoLabel(&Label, pLabel, 13.0f, TEXTALIGN_ML);
	const float W = Buttons.w / N;
	bool Pressed = false;
	for(int i = 0; i < N; ++i)
	{
		CUIRect Button;
		Buttons.VSplitLeft(W, &Button, &Buttons);
		int Corner = IGraphics::CORNER_NONE;
		if(i == 0)
			Corner = IGraphics::CORNER_L;
		if(i == N - 1)
			Corner = IGraphics::CORNER_R;
		if(DoButton_Menu(&vButtonContainers[i], vLabels[i], vValues[i] == Value, &Button, BUTTONFLAG_LEFT, nullptr, Corner))
		{
			Pressed = true;
			Value = vValues[i];
		}
	}
	return Pressed;
}

ColorHSLA CMenus::DoLine_ColorPicker(CButtonContainer *pResetId, const float LineSize, const float LabelSize, const float BottomMargin, CUIRect *pMainRect, const char *pText, unsigned int *pColorValue, const ColorRGBA DefaultColor, bool CheckBoxSpacing, int *pCheckBoxValue, bool Alpha)
{
	CUIRect Section, ColorPickerButton, ResetButton, Label;

	pMainRect->HSplitTop(LineSize, &Section, pMainRect);
	pMainRect->HSplitTop(BottomMargin, nullptr, pMainRect);

	Section.VSplitRight(60.0f, &Section, &ResetButton);
	Section.VSplitRight(8.0f, &Section, nullptr);
	Section.VSplitRight(Section.h, &Section, &ColorPickerButton);
	Section.VSplitRight(8.0f, &Label, nullptr);

	if(pCheckBoxValue != nullptr)
	{
		Label.Margin(2.0f, &Label);
		if(DoButton_CheckBox(pCheckBoxValue, pText, *pCheckBoxValue, &Label))
			*pCheckBoxValue ^= 1;
	}
	else if(CheckBoxSpacing)
	{
		Label.VSplitLeft(Label.h + 5.0f, nullptr, &Label);
	}
	if(pCheckBoxValue == nullptr)
	{
		Ui()->DoLabel(&Label, pText, LabelSize, TEXTALIGN_ML);
	}

	const ColorHSLA PickedColor = DoButton_ColorPicker(&ColorPickerButton, pColorValue, Alpha);

	ResetButton.HMargin(2.0f, &ResetButton);
	if(DoButton_Menu(pResetId, Localize("Reset"), 0, &ResetButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.1f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.25f)))
	{
		*pColorValue = color_cast<ColorHSLA>(DefaultColor).Pack(Alpha);
	}

	return PickedColor;
}

ColorHSLA CMenus::DoButton_ColorPicker(const CUIRect *pRect, unsigned int *pHslaColor, bool Alpha)
{
	ColorHSLA HslaColor = ColorHSLA(*pHslaColor, Alpha);

	ColorRGBA Outline = ColorRGBA(1.0f, 1.0f, 1.0f, 0.25f);
	Outline.a *= Ui()->ButtonColorMul(pHslaColor);

	CUIRect Rect;
	pRect->Margin(3.0f, &Rect);

	pRect->Draw(Outline, IGraphics::CORNER_ALL, 4.0f);
	Rect.Draw(color_cast<ColorRGBA>(HslaColor), IGraphics::CORNER_ALL, 4.0f);

	if(Ui()->DoButtonLogic(pHslaColor, 0, pRect, BUTTONFLAG_LEFT))
	{
		m_ColorPickerPopupContext.m_pHslaColor = pHslaColor;
		m_ColorPickerPopupContext.m_HslaColor = HslaColor;
		m_ColorPickerPopupContext.m_HsvaColor = color_cast<ColorHSVA>(HslaColor);
		m_ColorPickerPopupContext.m_RgbaColor = color_cast<ColorRGBA>(m_ColorPickerPopupContext.m_HsvaColor);
		m_ColorPickerPopupContext.m_Alpha = Alpha;
		Ui()->ShowPopupColorPicker(Ui()->MouseX(), Ui()->MouseY(), &m_ColorPickerPopupContext);
	}
	else if(Ui()->IsPopupOpen(&m_ColorPickerPopupContext) && m_ColorPickerPopupContext.m_pHslaColor == pHslaColor)
	{
		HslaColor = color_cast<ColorHSLA>(m_ColorPickerPopupContext.m_HsvaColor);
	}

	return HslaColor;
}

int CMenus::DoButton_CheckBoxAutoVMarginAndSet(const void *pId, const char *pText, int *pValue, CUIRect *pRect, float VMargin)
{
	CUIRect CheckBoxRect;
	pRect->HSplitTop(VMargin, &CheckBoxRect, pRect);

	int Logic = DoButton_CheckBox_Common(pId, pText, *pValue ? "X" : "", &CheckBoxRect, BUTTONFLAG_LEFT);

	if(Logic)
		*pValue ^= 1;

	return Logic;
}

int CMenus::DoButton_CheckBox(const void *pId, const char *pText, int Checked, const CUIRect *pRect)
{
	return DoButton_CheckBox_Common(pId, pText, Checked ? "X" : "", pRect, BUTTONFLAG_LEFT);
}

int CMenus::DoButton_CheckBox_Number(const void *pId, const char *pText, int Checked, const CUIRect *pRect)
{
	char aBuf[16];
	str_format(aBuf, sizeof(aBuf), "%d", Checked);
	return DoButton_CheckBox_Common(pId, pText, aBuf, pRect, BUTTONFLAG_LEFT | BUTTONFLAG_RIGHT);
}

void CMenus::RenderMenubar(CUIRect Box, IClient::EClientState ClientState)
{
	CUIRect Button;

	int NewPage = -1;
	int ActivePage = -1;
	if(ClientState == IClient::STATE_OFFLINE)
	{
		ActivePage = m_MenuPage;
	}
	else if(ClientState == IClient::STATE_ONLINE)
	{
		ActivePage = m_GamePage;
	}
	else
	{
		dbg_assert_failed("Client state %d is invalid for RenderMenubar", ClientState);
	}

	// First render buttons aligned from right side so remaining
	// width is known when rendering buttons from left side.
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);

	// Falconia Midnight Sapphire backing behind the tab bar row
	CUIRect TabBarBacking = Box;
	TabBarBacking.Draw(ColorRGBA(0.045f, 0.055f, 0.095f, 0.92f), IGraphics::CORNER_T, 10.0f);
	CUIRect TabBarDivider;
	TabBarBacking.HSplitBottom(1.5f, nullptr, &TabBarDivider);
	TabBarDivider.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.60f), IGraphics::CORNER_NONE, 0.0f);

	// Falconia Royal Gold & Armored Steel Tab colors
	const ColorRGBA GothicTabActive(0.74f, 0.58f, 0.24f, 0.95f);
	const ColorRGBA GothicTabInactive(0.095f, 0.115f, 0.180f, 0.90f);
	const ColorRGBA GothicTabHover(0.22f, 0.27f, 0.40f, 0.92f);

	Box.VSplitRight(33.0f, &Box, &Button);
	static CButtonContainer s_QuitButton;
	ColorRGBA QuitDefColor(0.12f, 0.14f, 0.22f, 0.88f);
	ColorRGBA QuitHoverColor(0.78f, 0.60f, 0.24f, 0.95f);
	if(DoButton_MenuTab(&s_QuitButton, FontIcon::POWER_OFF, 0, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_QUIT], &QuitDefColor, &GothicTabActive, &QuitHoverColor, 10.0f))
	{
		RequestQuit();
	}
	GameClient()->m_Tooltips.DoToolTip(&s_QuitButton, &Button, Localize("Quit"));

	Box.VSplitRight(10.0f, &Box, nullptr);
	Box.VSplitRight(33.0f, &Box, &Button);
	static CButtonContainer s_SettingsButton;
	if(DoButton_MenuTab(&s_SettingsButton, FontIcon::GEAR, ActivePage == PAGE_SETTINGS, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_SETTINGS], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
	{
		NewPage = PAGE_SETTINGS;
	}
	GameClient()->m_Tooltips.DoToolTip(&s_SettingsButton, &Button, Localize("Settings"));

	Box.VSplitRight(10.0f, &Box, nullptr);
	Box.VSplitRight(33.0f, &Box, &Button);
	static CButtonContainer s_EditorButton;
	if(DoButton_MenuTab(&s_EditorButton, FontIcon::PEN_TO_SQUARE, 0, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_EDITOR], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
	{
		g_Config.m_ClEditor = 1;
	}
	GameClient()->m_Tooltips.DoToolTip(&s_EditorButton, &Button, Localize("Editor"));

	if(ClientState == IClient::STATE_OFFLINE)
	{
		Box.VSplitRight(10.0f, &Box, nullptr);
		Box.VSplitRight(33.0f, &Box, &Button);
		static CButtonContainer s_DemoButton;
		if(DoButton_MenuTab(&s_DemoButton, FontIcon::CLAPPERBOARD, ActivePage == PAGE_DEMOS, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_DEMOBUTTON], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
		{
			NewPage = PAGE_DEMOS;
		}
		GameClient()->m_Tooltips.DoToolTip(&s_DemoButton, &Button, Localize("Demos"));
		Box.VSplitRight(10.0f, &Box, nullptr);

		Box.VSplitLeft(33.0f, &Button, &Box);

		bool GotNewsOrUpdate = false;

#if defined(CONF_AUTOUPDATE)
		int State = Updater()->GetCurrentState();
		bool NeedUpdate = str_comp(Client()->LatestVersion(), "0");
		if(State == IUpdater::CLEAN && NeedUpdate)
		{
			GotNewsOrUpdate = true;
		}
#endif

		GotNewsOrUpdate |= (bool)g_Config.m_UiUnreadNews;

		ColorRGBA HomeAlertDef(0.76f, 0.60f, 0.24f, 0.92f);
		ColorRGBA HomeAlertHover(0.95f, 0.80f, 0.42f, 0.96f);
		const ColorRGBA *pHomeButtonColor = GotNewsOrUpdate ? &HomeAlertDef : &GothicTabInactive;
		const ColorRGBA *pHomeButtonColorHover = GotNewsOrUpdate ? &HomeAlertHover : &GothicTabHover;

		const char *pHomeScreenButtonLabel = FontIcon::HOUSE;
		if(GotNewsOrUpdate)
		{
			pHomeScreenButtonLabel = FontIcon::NEWSPAPER;
		}

		static CButtonContainer s_StartButton;
		if(DoButton_MenuTab(&s_StartButton, pHomeScreenButtonLabel, false, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_HOME], pHomeButtonColor, &GothicTabActive, pHomeButtonColorHover, 10.0f))
		{
			m_ShowStart = true;
		}
		GameClient()->m_Tooltips.DoToolTip(&s_StartButton, &Button, Localize("Main menu"));

		const float BrowserButtonWidth = 75.0f;
		Box.VSplitLeft(10.0f, nullptr, &Box);
		Box.VSplitLeft(BrowserButtonWidth, &Button, &Box);
		static CButtonContainer s_InternetButton;
		if(DoButton_MenuTab(&s_InternetButton, FontIcon::EARTH_AMERICAS, ActivePage == PAGE_INTERNET, &Button, IGraphics::CORNER_T, &m_aAnimatorsBigPage[BIG_TAB_INTERNET], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
		{
			NewPage = PAGE_INTERNET;
		}
		GameClient()->m_Tooltips.DoToolTip(&s_InternetButton, &Button, Localize("Internet"));

		Box.VSplitLeft(BrowserButtonWidth, &Button, &Box);
		static CButtonContainer s_LanButton;
		if(DoButton_MenuTab(&s_LanButton, FontIcon::NETWORK_WIRED, ActivePage == PAGE_LAN, &Button, IGraphics::CORNER_T, &m_aAnimatorsBigPage[BIG_TAB_LAN], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
		{
			NewPage = PAGE_LAN;
		}
		GameClient()->m_Tooltips.DoToolTip(&s_LanButton, &Button, Localize("LAN"));

		Box.VSplitLeft(BrowserButtonWidth, &Button, &Box);
		static CButtonContainer s_FavoritesButton;
		if(DoButton_MenuTab(&s_FavoritesButton, FontIcon::STAR, ActivePage == PAGE_FAVORITES, &Button, IGraphics::CORNER_T, &m_aAnimatorsBigPage[BIG_TAB_FAVORITES], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
		{
			NewPage = PAGE_FAVORITES;
		}
		GameClient()->m_Tooltips.DoToolTip(&s_FavoritesButton, &Button, Localize("Favorites"));

		int MaxPage = PAGE_FAVORITES + ServerBrowser()->FavoriteCommunities().size();
		if(
			!Ui()->IsPopupOpen() &&
			CLineInput::GetActiveInput() == nullptr &&
			(g_Config.m_UiPage >= PAGE_INTERNET && g_Config.m_UiPage <= MaxPage) &&
			(m_MenuPage >= PAGE_INTERNET && m_MenuPage <= PAGE_FAVORITE_COMMUNITY_5))
		{
			if(Input()->KeyPress(KEY_RIGHT))
			{
				NewPage = g_Config.m_UiPage + 1;
				if(NewPage > MaxPage)
					NewPage = PAGE_INTERNET;
			}
			if(Input()->KeyPress(KEY_LEFT))
			{
				NewPage = g_Config.m_UiPage - 1;
				if(NewPage < PAGE_INTERNET)
					NewPage = MaxPage;
			}
		}

		size_t FavoriteCommunityIndex = 0;
		static CButtonContainer s_aFavoriteCommunityButtons[5];
		static_assert(std::size(s_aFavoriteCommunityButtons) == (size_t)PAGE_FAVORITE_COMMUNITY_5 - PAGE_FAVORITE_COMMUNITY_1 + 1);
		static_assert(std::size(s_aFavoriteCommunityButtons) == (size_t)BIT_TAB_FAVORITE_COMMUNITY_5 - BIT_TAB_FAVORITE_COMMUNITY_1 + 1);
		static_assert(std::size(s_aFavoriteCommunityButtons) == (size_t)IServerBrowser::TYPE_FAVORITE_COMMUNITY_5 - IServerBrowser::TYPE_FAVORITE_COMMUNITY_1 + 1);
		for(const CCommunity *pCommunity : ServerBrowser()->FavoriteCommunities())
		{
			if(Box.w < BrowserButtonWidth)
				break;
			Box.VSplitLeft(BrowserButtonWidth, &Button, &Box);
			const int Page = PAGE_FAVORITE_COMMUNITY_1 + FavoriteCommunityIndex;
			if(DoButton_MenuTab(&s_aFavoriteCommunityButtons[FavoriteCommunityIndex], FontIcon::ELLIPSIS, ActivePage == Page, &Button, IGraphics::CORNER_T, &m_aAnimatorsBigPage[BIT_TAB_FAVORITE_COMMUNITY_1 + FavoriteCommunityIndex], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f, m_CommunityIcons.Find(pCommunity->Id())))
			{
				NewPage = Page;
			}
			GameClient()->m_Tooltips.DoToolTip(&s_aFavoriteCommunityButtons[FavoriteCommunityIndex], &Button, pCommunity->Name());

			++FavoriteCommunityIndex;
			if(FavoriteCommunityIndex >= std::size(s_aFavoriteCommunityButtons))
				break;
		}

		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	}
	else
	{
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);

		// online menus
		Box.VSplitLeft(90.0f, &Button, &Box);
		static CButtonContainer s_GameButton;
		if(DoButton_MenuTab(&s_GameButton, Localize("Game"), ActivePage == PAGE_GAME, &Button, IGraphics::CORNER_TL, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
			NewPage = PAGE_GAME;

		Box.VSplitLeft(90.0f, &Button, &Box);
		static CButtonContainer s_PlayersButton;
		if(DoButton_MenuTab(&s_PlayersButton, Localize("Players"), ActivePage == PAGE_PLAYERS, &Button, IGraphics::CORNER_NONE, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
			NewPage = PAGE_PLAYERS;

		Box.VSplitLeft(130.0f, &Button, &Box);
		static CButtonContainer s_ServerInfoButton;
		if(DoButton_MenuTab(&s_ServerInfoButton, Localize("Server info"), ActivePage == PAGE_SERVER_INFO, &Button, IGraphics::CORNER_NONE, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
			NewPage = PAGE_SERVER_INFO;

		Box.VSplitLeft(90.0f, &Button, &Box);
		static CButtonContainer s_NetworkButton;
		if(DoButton_MenuTab(&s_NetworkButton, Localize("Browser"), ActivePage == PAGE_NETWORK, &Button, IGraphics::CORNER_NONE, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
			NewPage = PAGE_NETWORK;

		if(GameClient()->m_GameInfo.m_Race)
		{
			Box.VSplitLeft(90.0f, &Button, &Box);
			static CButtonContainer s_GhostButton;
			if(DoButton_MenuTab(&s_GhostButton, Localize("Ghost"), ActivePage == PAGE_GHOST, &Button, IGraphics::CORNER_NONE, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
				NewPage = PAGE_GHOST;
		}

		Box.VSplitLeft(100.0f, &Button, &Box);
		Box.VSplitLeft(4.0f, nullptr, &Box);
		static CButtonContainer s_CallVoteButton;
		if(DoButton_MenuTab(&s_CallVoteButton, Localize("Call vote"), ActivePage == PAGE_CALLVOTE, &Button, IGraphics::CORNER_TR, nullptr, &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
		{
			NewPage = PAGE_CALLVOTE;
			m_ControlPageOpening = true;
		}

		if(Box.w >= 10.0f + 33.0f + 10.0f)
		{
			TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
			TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);

			Box.VSplitRight(10.0f, &Box, nullptr);
			Box.VSplitRight(33.0f, &Box, &Button);
			static CButtonContainer s_DemoButton;
			if(DoButton_MenuTab(&s_DemoButton, FontIcon::CLAPPERBOARD, ActivePage == PAGE_DEMOS, &Button, IGraphics::CORNER_T, &m_aAnimatorsSmallPage[SMALL_TAB_DEMOBUTTON], &GothicTabInactive, &GothicTabActive, &GothicTabHover, 10.0f))
			{
				NewPage = PAGE_DEMOS;
			}
			GameClient()->m_Tooltips.DoToolTip(&s_DemoButton, &Button, Localize("Demos"));
			Box.VSplitRight(10.0f, &Box, nullptr);

			TextRender()->SetRenderFlags(0);
			TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		}
	}

	if(NewPage != -1)
	{
		if(ClientState == IClient::STATE_OFFLINE)
			SetMenuPage(NewPage);
		else
			m_GamePage = NewPage;
	}
}

void CMenus::RenderWnklTopBar(CUIRect TopBar)
{
	// Falconia Midnight Obsidian semi-transparent dark top bar
	TopBar.Draw(ColorRGBA(0.042f, 0.052f, 0.090f, 0.96f), IGraphics::CORNER_NONE, 0.0f);

	// Accent bottom border line (Royal Falconia Gold)
	CUIRect BorderLine;
	TopBar.HSplitBottom(1.0f, nullptr, &BorderLine);
	BorderLine.Draw(ColorRGBA(0.82f, 0.66f, 0.30f, 0.55f), IGraphics::CORNER_NONE, 0.0f);

	// Helper for top bar icon buttons
	auto RenderTopBarIconBtn = [&](CButtonContainer *pBtn, const char *pIcon, const char *pTooltip, CUIRect Rect, bool Active) -> bool
	{
		bool Hovered = Ui()->MouseInside(&Rect);
		// Transparent background by default, twilight steel when hovered, royal gold tone when active
		ColorRGBA BgColor = Active ? ColorRGBA(0.74f, 0.58f, 0.24f, 0.48f) : (Hovered ? ColorRGBA(0.18f, 0.23f, 0.36f, 0.62f) : ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f));
		if(Active || Hovered)
			Rect.Draw(BgColor, IGraphics::CORNER_ALL, 4.0f);

		// Active Falconia Luminous Gold underline indicator
		if(Active)
		{
			CUIRect Indicator;
			Rect.HSplitBottom(2.5f, nullptr, &Indicator);
			Indicator.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.0f);
		}

		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		TextRender()->TextColor(0.96f, 0.97f, 1.0f, Hovered || Active ? 1.0f : 0.85f);
		float IconSize = Hovered ? 19.5f : 18.0f;
		Ui()->DoLabel(&Rect, pIcon, IconSize, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		if(pTooltip && pTooltip[0])
			GameClient()->m_Tooltips.DoToolTip(pBtn, &Rect, Localize(pTooltip));

		return (Ui()->DoButtonLogic(pBtn, 0, &Rect, BUTTONFLAG_LEFT) & 1);
	};

	CUIRect LeftArea = TopBar;
	CUIRect RightArea = TopBar;

	// -------------------------------------------------------------------------
	// 1. SOL KISIM: [ Ayarlar (Çark) ] [ Ana Ekran (Ev) ]
	// -------------------------------------------------------------------------
	LeftArea.VSplitLeft(8.0f, nullptr, &LeftArea);
	CUIRect BtnSettingsRect, BtnHomeRect;
	LeftArea.VSplitLeft(34.0f, &BtnSettingsRect, &LeftArea);
	LeftArea.VSplitLeft(6.0f, nullptr, &LeftArea);
	LeftArea.VSplitLeft(34.0f, &BtnHomeRect, &LeftArea);

	static CButtonContainer s_BtnTopSettings;
	if(RenderTopBarIconBtn(&s_BtnTopSettings, FontIcon::GEAR, "Falconia / İstemci Ayarları", BtnSettingsRect, m_ShowSettingsDrawer))
	{
		m_ShowSettingsDrawer = !m_ShowSettingsDrawer;
	}

	static CButtonContainer s_BtnTopHome;
	if(RenderTopBarIconBtn(&s_BtnTopHome, FontIcon::HOUSE, "Ana Ekran", BtnHomeRect, m_ShowStart && !m_ShowSettingsDrawer))
	{
		m_ShowSettingsDrawer = false;
		m_ShowStart = true;
	}

	// -------------------------------------------------------------------------
	// 2. EN SAG KÖSE: [ Profil (Nick + Tee) ] [ Saat & Süre ] [ Bildirimler ]
	// -------------------------------------------------------------------------
	RightArea.VSplitRight(8.0f, &RightArea, nullptr);

	// Bildirimler İkonu (Zil - Bell)
	CUIRect BtnBellRect;
	RightArea.VSplitRight(34.0f, &RightArea, &BtnBellRect);
	static CButtonContainer s_BtnTopBell;
	static bool s_NotifRead = false;
	if(RenderTopBarIconBtn(&s_BtnTopBell, FontIcon::BELL, "Bildirimler", BtnBellRect, m_ShowNotificationsOverlay))
	{
		m_ShowNotificationsOverlay = !m_ShowNotificationsOverlay;
		if(m_ShowNotificationsOverlay)
			s_NotifRead = true;
	}
	// Gold notification badge on top right of bell (only when unread)
	if(!s_NotifRead)
	{
		CUIRect BellBadge(BtnBellRect.x + BtnBellRect.w - 11.0f, BtnBellRect.y + 4.0f, 7.0f, 7.0f);
		BellBadge.Draw(ColorRGBA(0.96f, 0.80f, 0.38f, 1.0f), IGraphics::CORNER_ALL, 3.5f);
	}

	RightArea.VSplitRight(12.0f, &RightArea, nullptr);

	// Saat ve Client Çalışma Süresi (Clock & Uptime) + Saat İkonu (Sağda & Daha Büyük)
	CUIRect ClockContainer;
	RightArea.VSplitRight(142.0f, &RightArea, &ClockContainer);

	char aClockBuf[32];
	str_timestamp_format(aClockBuf, sizeof(aClockBuf), "%H:%M:%S");

	int64_t Now = time_get();
	int64_t Freq = time_freq();
	int64_t SecondsRunning = (Now - m_ClientStartTime) / (Freq > 0 ? Freq : 1);
	if(SecondsRunning < 0) SecondsRunning = 0;
	int UptimeH = (int)(SecondsRunning / 3600);
	int UptimeM = (int)((SecondsRunning % 3600) / 60);
	int UptimeS = (int)(SecondsRunning % 60);
	char aUptimeBuf[64];
	str_format(aUptimeBuf, sizeof(aUptimeBuf), "çalışıyor %02d:%02d:%02d", UptimeH, UptimeM, UptimeS);

	CUIRect ClockIconRect, ClockTextRect;
	ClockContainer.VSplitRight(26.0f, &ClockTextRect, &ClockIconRect);
	ClockTextRect.VSplitRight(5.0f, &ClockTextRect, nullptr);

	// Clock Icon (Sağda ve daha büyük - Royal Falconia Gold)
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
	TextRender()->TextColor(0.95f, 0.80f, 0.42f, 0.95f);
	Ui()->DoLabel(&ClockIconRect, FontIcon::CLOCK, 21.0f, TEXTALIGN_MC);
	TextRender()->SetRenderFlags(0);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect ClockTop, ClockBottom;
	ClockTextRect.HSplitTop(17.0f, &ClockTop, &ClockBottom);
	TextRender()->TextColor(0.96f, 0.97f, 1.0f, 0.95f);
	Ui()->DoLabel(&ClockTop, aClockBuf, 11.5f, TEXTALIGN_MR);
	TextRender()->TextColor(0.72f, 0.78f, 0.88f, 0.82f);
	Ui()->DoLabel(&ClockBottom, aUptimeBuf, 8.5f, TEXTALIGN_MR);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	RightArea.VSplitRight(12.0f, &RightArea, nullptr);

	// Oyuncu İsmi ve Canlı Tee Avatarı [ Nickname | (Tee) ] - Sade & Şık
	float NameW = TextRender()->TextWidth(11.5f, g_Config.m_PlayerName);
	if(NameW < 20.0f) NameW = 20.0f;
	float ProfileW = NameW + 28.0f + 6.0f;
	CUIRect ProfileRect;
	RightArea.VSplitRight(ProfileW, &RightArea, &ProfileRect);
	ProfileRect.Margin(2.0f, &ProfileRect);

	bool ProfileHovered = Ui()->MouseInside(&ProfileRect);
	if(ProfileHovered)
		ProfileRect.Draw(ColorRGBA(0.18f, 0.23f, 0.36f, 0.45f), IGraphics::CORNER_ALL, 4.0f);

	CUIRect NameRect, TeeCircle;
	ProfileRect.VSplitRight(26.0f, &NameRect, &TeeCircle);

	CTeeRenderInfo OwnSkinInfo;
	OwnSkinInfo.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	OwnSkinInfo.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	OwnSkinInfo.m_Size = ProfileHovered ? 24.0f : 22.0f;
	vec2 TeeCenter(TeeCircle.x + TeeCircle.w / 2.0f, TeeCircle.y + TeeCircle.h / 2.0f);
	RenderTools()->RenderTee(CAnimState::GetIdle(), &OwnSkinInfo, EMOTE_NORMAL, vec2(1.0f, 0.0f), TeeCenter);

	TextRender()->TextColor(0.95f, 0.95f, 1.0f, ProfileHovered ? 1.0f : 0.90f);
	Ui()->DoLabel(&NameRect, g_Config.m_PlayerName, 11.5f, TEXTALIGN_MR);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	static CButtonContainer s_BtnTopProfile;
	if(Ui()->DoButtonLogic(&s_BtnTopProfile, 0, &ProfileRect, BUTTONFLAG_LEFT) & 1)
	{
		m_ShowSettingsDrawer = true;
		m_SettingsSidebarCategory = 2; // Oyuncu
	}

	RightArea.VSplitRight(14.0f, &RightArea, nullptr);

	// -------------------------------------------------------------------------
	// 3. ORTA-SAG İSLEV İKONLARI: [ Dünya ] [ </> ] [ Kitap ] [ Podyum ]
	// Sırasıyla soldan sağa: Dünya (Globe) -> </> (Local Console) -> Kitap (Remote Console) -> Liderlik Tablosu
	// -------------------------------------------------------------------------
	CUIRect BtnTrophyRect, BtnBookRect, BtnConsoleRect, BtnGlobeRect;
	RightArea.VSplitRight(34.0f, &RightArea, &BtnTrophyRect);
	RightArea.VSplitRight(4.0f, &RightArea, nullptr);
	RightArea.VSplitRight(34.0f, &RightArea, &BtnBookRect);
	RightArea.VSplitRight(4.0f, &RightArea, nullptr);
	RightArea.VSplitRight(34.0f, &RightArea, &BtnConsoleRect);
	RightArea.VSplitRight(4.0f, &RightArea, nullptr);
	RightArea.VSplitRight(34.0f, &RightArea, &BtnGlobeRect);

	// 1. Dünya İkonu (Globe -> Sunucu Listesi)
	static CButtonContainer s_BtnTopGlobe;
	if(RenderTopBarIconBtn(&s_BtnTopGlobe, FontIcon::EARTH_AMERICAS, "Sunucu Listesi", BtnGlobeRect, !m_ShowStart && !m_ShowSettingsDrawer && m_MenuPage >= PAGE_INTERNET && m_MenuPage <= PAGE_FAVORITE_COMMUNITY_5))
	{
		m_ShowSettingsDrawer = false;
		m_ShowStart = false;
		SetMenuPage(PAGE_INTERNET);
	}

	// 2. </> İkonu (Local Console F1)
	static CButtonContainer s_BtnTopConsole;
	if(RenderTopBarIconBtn(&s_BtnTopConsole, FontIcon::CODE, "Yerel Konsol (F1)", BtnConsoleRect, GameClient()->m_GameConsole.IsActive()))
	{
		GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}

	// 3. Kitap İkonu (Remote Console F2)
	static CButtonContainer s_BtnTopBook;
	if(RenderTopBarIconBtn(&s_BtnTopBook, FontIcon::BOOK, "Sunucu Giriş / Konsol (F2)", BtnBookRect, false))
	{
		GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_REMOTE);
	}

	// 4. Liderlik Tablosu / İstemci & Sistem Bilgileri
	static CButtonContainer s_BtnTopTrophy;
	if(RenderTopBarIconBtn(&s_BtnTopTrophy, FontIcon::TROPHY, "Falconia İstemci & Sistem Bilgileri", BtnTrophyRect, m_ShowSettingsDrawer && m_SettingsSidebarCategory == 8))
	{
		m_ShowSettingsDrawer = true;
		m_SettingsSidebarCategory = 8;
	}

	// -------------------------------------------------------------------------
	// 4. BİLDİRİMLER MINI PANELİ (OVERLAY DROPDOWN)
	// -------------------------------------------------------------------------
	if(m_ShowNotificationsOverlay)
	{
		CUIRect Overlay;
		Overlay.w = 260.0f;
		Overlay.h = 160.0f;
		Overlay.x = std::clamp(BtnBellRect.x + BtnBellRect.w - Overlay.w, 10.0f, Ui()->Screen()->w - Overlay.w - 10.0f);
		Overlay.y = TopBar.y + TopBar.h + 4.0f;

		// Card background with rounded corners (Falconia Midnight Sapphire)
		Overlay.Draw(ColorRGBA(0.050f, 0.062f, 0.105f, 0.98f), IGraphics::CORNER_ALL, 6.0f);
		Overlay.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.45f));

		CUIRect Header, Content;
		Overlay.HSplitTop(28.0f, &Header, &Content);
		Header.Draw(ColorRGBA(0.088f, 0.110f, 0.175f, 0.95f), IGraphics::CORNER_T, 6.0f);
		Header.Margin(4.0f, &Header);

		CUIRect TitleRect, CloseRect;
		Header.VSplitRight(20.0f, &TitleRect, &CloseRect);
		TextRender()->TextColor(0.96f, 0.82f, 0.44f, 1.0f);
		Ui()->DoLabel(&TitleRect, "  Bildirimler", 11.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		static CButtonContainer s_BtnCloseNotif;
		if(RenderTopBarIconBtn(&s_BtnCloseNotif, FontIcon::XMARK, "Kapat", CloseRect, false))
		{
			m_ShowNotificationsOverlay = false;
		}

		Content.Margin(8.0f, &Content);

		CUIRect Line1, Line2, Line3, BtnLine;
		Content.HSplitTop(20.0f, &Line1, &Content);
		Content.HSplitTop(20.0f, &Line2, &Content);
		Content.HSplitTop(20.0f, &Line3, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		Content.HSplitTop(26.0f, &BtnLine, &Content);

		char aClientInfo[128];
		str_format(aClientInfo, sizeof(aClientInfo), "Falconia Client v%s hazır", CLIENT_RELEASE_VERSION);
		TextRender()->TextColor(0.95f, 0.84f, 0.50f, 1.0f);
		Ui()->DoLabel(&Line1, aClientInfo, 10.5f, TEXTALIGN_ML);

		char aMusicInfo[128];
		str_format(aMusicInfo, sizeof(aMusicInfo), "Müzik Çalar: %s", g_Config.m_WnklMusicPlayer ? "Aktif (WASAPI FFT)" : "Kapalı");
		TextRender()->TextColor(0.84f, 0.88f, 0.96f, 0.92f);
		Ui()->DoLabel(&Line2, aMusicInfo, 10.0f, TEXTALIGN_ML);

		char aBgInfo[128];
		if(g_Config.m_WnklBackground[0] != '\0')
			str_format(aBgInfo, sizeof(aBgInfo), "Arka Plan: %s", g_Config.m_WnklBackground);
		else
			str_copy(aBgInfo, "Arka Plan: AppData/DDNet/arkaplan", sizeof(aBgInfo));
		TextRender()->TextColor(0.72f, 0.78f, 0.90f, 0.85f);
		Ui()->DoLabel(&Line3, aBgInfo, 9.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		static CButtonContainer s_BtnNotifOpenFolder;
		if(DoButton_Menu(&s_BtnNotifOpenFolder, "Arka Plan Klasörünü Aç", 0, &BtnLine, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 4.0f, 0.0f, ColorRGBA(0.74f, 0.58f, 0.24f, 0.92f)))
		{
			GameClient()->m_WnklModClient.m_Background.OpenFolder();
		}
	}
}

void CMenus::RenderWnklSettingsDrawer(CUIRect FullScreen)
{
	static float s_DrawerAnim = 0.0f;
	float FrameTime = Client()->RenderFrameTime();
	float TargetDrawer = m_ShowSettingsDrawer ? 1.0f : 0.0f;
	s_DrawerAnim = std::lerp(s_DrawerAnim, TargetDrawer, minimum(1.0f, FrameTime * 13.0f));

	if(!m_ShowSettingsDrawer && s_DrawerAnim < 0.002f)
	{
		s_DrawerAnim = 0.0f;
		return;
	}

	const float TopBarH = 36.0f;
	CUIRect TopBar, MainArea;
	FullScreen.HSplitTop(TopBarH, &TopBar, &MainArea);

	const float DrawerW = 550.0f;
	CUIRect DrawerRect, DimmerRect;
	MainArea.VSplitLeft(DrawerW, &DrawerRect, &DimmerRect);

	// Ease out animation for drawer slide-in / slide-out
	float EaseInDrawer = 1.0f - std::pow(1.0f - s_DrawerAnim, 3.0f);
	float DrawerXOffset = (1.0f - EaseInDrawer) * -DrawerW;
	DrawerRect.x += DrawerXOffset;

	// Dimmer over the rest of the screen with fading alpha
	if(EaseInDrawer > 0.01f)
	{
		DimmerRect.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.45f * EaseInDrawer), IGraphics::CORNER_NONE, 0.0f);
	}

	// Close drawer if clicked outside on dimmer or pressed ESC
	if(Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || (Ui()->MouseButtonClicked(0) && Ui()->MouseInside(&DimmerRect) && m_ShowSettingsDrawer))
	{
		m_ShowSettingsDrawer = false;
	}

	// Two columns: Left Sidebar (110px) + Right Content Panel (440px)
	const float SidebarW = 110.0f;
	CUIRect SidebarRect, ContentRect;
	DrawerRect.VSplitLeft(SidebarW, &SidebarRect, &ContentRect);

	// -------------------------------------------------------------------------
	// 1. SOL SÜTUN: Kategori Kenar Çubuğu (Category Sidebar) - 110px
	// -------------------------------------------------------------------------
	SidebarRect.Draw(ColorRGBA(0.045f, 0.055f, 0.095f, 0.98f), IGraphics::CORNER_NONE, 0.0f);

	CUIRect SidebarDivider;
	SidebarRect.VSplitRight(1.0f, nullptr, &SidebarDivider);
	SidebarDivider.Draw(ColorRGBA(0.82f, 0.66f, 0.30f, 0.45f), IGraphics::CORNER_NONE, 0.0f);

	struct SCategoryItem
	{
		const char *m_pIcon;
		const char *m_pName;
	};

	static const SCategoryItem s_aCategories[] = {
		{FontIcon::GLOBE, "Dil"},
		{FontIcon::GEAR, "Genel"},
		{FontIcon::USER, "Oyuncu"},
		{FontIcon::CAT, "Tee"},
		{FontIcon::EYE, "Görünüm"},
		{FontIcon::KEYBOARD, "Kontroller"},
		{FontIcon::IMAGE, "Grafik"},
		{FontIcon::VOLUME_HIGH, "Ses"},
		{FontIcon::LAPTOP, "İstemci & Bilgi"},
		{FontIcon::FOLDER_OPEN, "Kaynaklar"},
		{FontIcon::USERS, "Profiller"},
	};

	m_SettingsSidebarCategory = std::clamp(m_SettingsSidebarCategory, 0, (int)std::size(s_aCategories) - 1);

	// Gliding Dracula Ruby Pill Indicator target position ("soldaki yerdede slow bir animasyon")
	float TargetPillY = SidebarRect.y + 10.0f + m_SettingsSidebarCategory * 37.0f + 4.0f;
	static float s_CurrentPillY = -1.0f;
	if(s_CurrentPillY < 0.0f)
		s_CurrentPillY = TargetPillY;
	else
		s_CurrentPillY = std::lerp(s_CurrentPillY, TargetPillY, minimum(1.0f, FrameTime * 11.0f));

	SidebarRect.Margin(6.0f, &SidebarRect);
	SidebarRect.HSplitTop(10.0f, nullptr, &SidebarRect);

	static float s_aCatHover[16] = {0.0f};

	for(size_t i = 0; i < std::size(s_aCategories); ++i)
	{
		CUIRect ItemRect;
		SidebarRect.HSplitTop(34.0f, &ItemRect, &SidebarRect);
		SidebarRect.HSplitTop(3.0f, nullptr, &SidebarRect);

		bool Selected = (m_SettingsSidebarCategory == (int)i);
		bool Hovered = Ui()->MouseInside(&ItemRect);

		s_aCatHover[i] = std::lerp(s_aCatHover[i], Hovered ? 1.0f : 0.0f, minimum(1.0f, FrameTime * 12.0f));
		float HVal = s_aCatHover[i];

		if(Selected)
		{
			ItemRect.Draw(ColorRGBA(0.74f, 0.58f, 0.24f, 0.30f), IGraphics::CORNER_ALL, 4.0f);
		}
		else if(HVal > 0.01f)
		{
			ItemRect.Draw(ColorRGBA(0.18f, 0.23f, 0.36f, 0.50f * HVal), IGraphics::CORNER_ALL, 4.0f);
		}

		CUIRect IconRect, LabelRect;
		ItemRect.VSplitLeft(26.0f, &IconRect, &LabelRect);

		// Subtle smooth nudge to the right on hover
		float ShiftX = 2.5f * HVal;
		IconRect.x += ShiftX;
		LabelRect.x += ShiftX;

		// Icon
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		ColorRGBA TextCol = Selected ? ColorRGBA(1.0f, 0.96f, 0.86f, 1.0f) : ColorRGBA(0.72f + 0.24f * HVal, 0.76f + 0.21f * HVal, 0.86f + 0.14f * HVal, 1.0f);
		TextRender()->TextColor(TextCol);
		Ui()->DoLabel(&IconRect, s_aCategories[i].m_pIcon, 13.5f + 1.0f * HVal, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);

		// Label (consistent 11.0f font size)
		TextRender()->TextColor(TextCol);
		Ui()->DoLabel(&LabelRect, s_aCategories[i].m_pName, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		static int s_aCategoryBtns[16];
		if(Ui()->DoButtonLogic(&s_aCategoryBtns[i], 0, &ItemRect, BUTTONFLAG_LEFT) & 1)
		{
			m_SettingsSidebarCategory = (int)i;
		}
	}

	// Render the Gliding Royal Falconia Gold Pill Indicator on the left edge of active category
	CUIRect GlidingPill(DrawerRect.x + 2.0f, s_CurrentPillY, 3.5f, 26.0f);
	CUIRect PillGlow(GlidingPill.x - 1.5f, GlidingPill.y - 1.5f, GlidingPill.w + 3.0f, GlidingPill.h + 3.0f);
	PillGlow.Draw(ColorRGBA(0.92f, 0.76f, 0.36f, 0.38f), IGraphics::CORNER_ALL, 2.5f);
	GlidingPill.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f), IGraphics::CORNER_ALL, 1.75f);


	// -------------------------------------------------------------------------
	// 2. SAG SÜTUN: İçerik Paneli (Content Panel)
	// -------------------------------------------------------------------------
	ContentRect.Draw(ColorRGBA(0.058f, 0.070f, 0.118f, 0.98f), IGraphics::CORNER_NONE, 0.0f);

	CUIRect HeaderRect, BodyRect;
	ContentRect.Margin(16.0f, &ContentRect);
	ContentRect.HSplitTop(78.0f, &HeaderRect, &BodyRect);

	// Title "ayarlar"
	CUIRect TitleRect, SubtitleRect;
	HeaderRect.HSplitTop(26.0f, &TitleRect, &SubtitleRect);
	TextRender()->TextColor(0.98f, 0.96f, 0.90f, 1.0f);
	Ui()->DoLabel(&TitleRect, "ayarlar", 22.0f, TEXTALIGN_ML);

	// Subtitle "Falconia davranış biçimini değiştir"
	SubtitleRect.HSplitTop(14.0f, &SubtitleRect, nullptr);
	TextRender()->TextColor(0.76f, 0.80f, 0.90f, 0.90f);
	Ui()->DoLabel(&SubtitleRect, "Falconia davranış biçimini değiştir", 11.0f, TEXTALIGN_ML);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// Search bar with deep midnight background and active royal gold border
	CUIRect SearchBar;
	HeaderRect.HSplitBottom(28.0f, nullptr, &SearchBar);

	ColorRGBA DarkInputBg(0.040f, 0.050f, 0.085f, 1.0f);
	ColorRGBA BorderActive(0.94f, 0.78f, 0.40f, 1.0f);
	ColorRGBA BorderInactive(0.18f, 0.22f, 0.34f, 1.0f);
	ColorRGBA SearchBorder = m_SettingsSearchInput.IsActive() ? BorderActive : BorderInactive;

	CUIRect SearchTextRect, SearchIconRect;
	SearchBar.VSplitRight(28.0f, &SearchTextRect, &SearchIconRect);
	SearchTextRect.Margin(3.0f, &SearchTextRect);
	SearchTextRect.VSplitLeft(6.0f, nullptr, &SearchTextRect);

	Ui()->DoEditBox(&m_SettingsSearchInput, &SearchBar, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &SearchBorder);

	// Placeholder çizimi DoEditBox'tan SONRA yapılmalı ki arka planın altında kalmasın!
	const char *pSearchStr = m_SettingsSearchInput.GetString();
	if((!pSearchStr || pSearchStr[0] == '\0') && !m_SettingsSearchInput.IsActive())
	{
		TextRender()->TextColor(0.58f, 0.64f, 0.72f, 0.85f);
		Ui()->DoLabel(&SearchTextRect, "Ayar ara...", 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	// Magnifying glass icon on right
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
	TextRender()->TextColor(0.84f, 0.74f, 0.48f, 0.85f);
	Ui()->DoLabel(&SearchIconRect, FontIcon::MAGNIFYING_GLASS, 12.0f, TEXTALIGN_MC);
	TextRender()->SetRenderFlags(0);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	BodyRect.HSplitTop(10.0f, nullptr, &BodyRect);

	// Setup scroll region for settings content
	static CScrollRegion s_SettingsScrollRegion;
	vec2 ScrollOffset(0, 0);
	CScrollRegionParams ScrollParams;
	ScrollParams.m_ScrollbarWidth = 6.0f;
	ScrollParams.m_ScrollbarMargin = 2.0f;
	ScrollParams.m_SliderColor = ColorRGBA(0.76f, 0.60f, 0.26f, 0.85f);
	ScrollParams.m_SliderColorHover = ColorRGBA(0.92f, 0.76f, 0.38f, 1.0f);
	ScrollParams.m_SliderColorGrabbed = ColorRGBA(1.0f, 0.88f, 0.54f, 1.0f);
	ScrollParams.m_RailBgColor = ColorRGBA(0.045f, 0.055f, 0.095f, 0.65f);

	// Category switch slide-down animation ("sağdaki kısım aşağı doğru inmiş animasyonu")
	static int s_ActiveCategory = -1;
	static float s_CatTransition = 1.0f;

	if(m_SettingsSidebarCategory != s_ActiveCategory)
	{
		s_ActiveCategory = m_SettingsSidebarCategory;
		s_CatTransition = 0.0f;
		s_SettingsScrollRegion.Reset();
	}
	s_CatTransition = minimum(1.0f, s_CatTransition + FrameTime * 4.5f);
	float EasedCat = 1.0f - std::pow(1.0f - s_CatTransition, 3.0f);
	float SlideDownOffset = (1.0f - EasedCat) * -30.0f;

	s_SettingsScrollRegion.Begin(&BodyRect, &ScrollOffset, &ScrollParams);
	CUIRect Content = BodyRect;
	Content.y += ScrollOffset.y + SlideDownOffset;

	// Helper: Section Header with subtle line divider (Royal Falconia Gold line)
	auto DoSectionHeader = [&](const char *pTitle)
	{
		CUIRect SecRow, SecLine;
		Content.HSplitTop(24.0f, &SecRow, &Content);
		s_SettingsScrollRegion.AddRect(SecRow);
		TextRender()->TextColor(0.98f, 0.94f, 0.84f, 1.0f);
		Ui()->DoLabel(&SecRow, pTitle, 13.5f, TEXTALIGN_ML);

		Content.HSplitTop(6.0f, &SecLine, &Content);
		s_SettingsScrollRegion.AddRect(SecLine);
		CUIRect Divider(SecLine.x, SecLine.y + 2.0f, SecLine.w, 1.0f);
		Divider.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.50f), IGraphics::CORNER_NONE, 0.0f);
		Content.HSplitTop(6.0f, nullptr, &Content);
	};

	auto DoSectionSpace = [&](float Amount = 14.0f)
	{
		Content.HSplitTop(Amount, nullptr, &Content);
	};

	// Helper: Modern capsule toggle switch (NO CHECKBOX, ONLY RIGHT TOGGLE) - Falconia Gold
	auto DoModernToggle = [&](const void *pId, const char *pLabel, int *pVal)
	{
		CUIRect Row;
		Content.HSplitTop(26.0f, &Row, &Content);
		Content.HSplitTop(2.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(Row);

		bool Hovered = Ui()->MouseInside(&Row);
		if(Hovered)
			Row.Draw(ColorRGBA(0.16f, 0.20f, 0.32f, 0.45f), IGraphics::CORNER_ALL, 4.0f);

		CUIRect TextRect, SwitchRect;
		Row.VSplitRight(42.0f, &TextRect, &SwitchRect);
		TextRect.Margin(4.0f, &TextRect);

		// Label text on left
		TextRender()->TextColor(0.96f, 0.97f, 1.0f, Hovered ? 1.0f : 0.90f);
		Ui()->DoLabel(&TextRect, pLabel, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// Modern capsule switch pill on right
		SwitchRect.Margin(4.0f, &SwitchRect);
		ColorRGBA SwitchBg = *pVal ? ColorRGBA(0.84f, 0.68f, 0.30f, 0.96f) : ColorRGBA(0.14f, 0.17f, 0.26f, 0.92f);
		SwitchRect.Draw(SwitchBg, IGraphics::CORNER_ALL, SwitchRect.h / 2.0f);

		// Knob circle
		CUIRect Knob;
		float KnobSize = SwitchRect.h - 4.0f;
		if(*pVal)
			Knob = CUIRect(SwitchRect.x + SwitchRect.w - KnobSize - 2.0f, SwitchRect.y + 2.0f, KnobSize, KnobSize);
		else
			Knob = CUIRect(SwitchRect.x + 2.0f, SwitchRect.y + 2.0f, KnobSize, KnobSize);
		Knob.Draw(*pVal ? ColorRGBA(1.0f, 0.99f, 0.95f, 1.0f) : ColorRGBA(0.55f, 0.60f, 0.72f, 0.90f), IGraphics::CORNER_ALL, KnobSize / 2.0f);

		if(Ui()->DoButtonLogic(pId, 0, &Row, BUTTONFLAG_LEFT) & 1)
		{
			*pVal = !(*pVal);
		}
	};

	// Helper: Modern slider (6px height, rounded corners, royal gold fill, dark steel empty, white knob)
	auto DoModernSlider = [&](const char *pLabel, auto *pVal, int Min, int Max, const char *pFormat, bool InfiniteAtEnd)
	{
		CUIRect Row;
		Content.HSplitTop(34.0f, &Row, &Content);
		Content.HSplitTop(4.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(Row);

		CUIRect LabelRect, SliderRect;
		Row.HSplitTop(16.0f, &LabelRect, &SliderRect);

		char aValBuf[128];
		if(InfiniteAtEnd && *pVal == 0)
			str_format(aValBuf, sizeof(aValBuf), "%s: Sınırsız (∞)", pLabel);
		else
			str_format(aValBuf, sizeof(aValBuf), pFormat, pLabel, *pVal);

		TextRender()->TextColor(0.88f, 0.90f, 0.96f, 0.92f);
		Ui()->DoLabel(&LabelRect, aValBuf, 10.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		SliderRect.Margin(2.0f, &SliderRect);
		const float TrackHeight = 6.0f;
		CUIRect Track(SliderRect.x, SliderRect.y + (SliderRect.h - TrackHeight) / 2.0f, SliderRect.w, TrackHeight);
		Track.Draw(ColorRGBA(0.12f, 0.15f, 0.24f, 0.95f), IGraphics::CORNER_ALL, 3.0f);

		float Frac = 0.0f;
		if(InfiniteAtEnd)
		{
			if(*pVal == 0)
			{
				Frac = 1.0f;
			}
			else
			{
				float Range = (Max > Min) ? (float)(Max - Min) : 1.0f;
				float Normal = std::clamp((float)(*pVal - Min) / Range, 0.0f, 1.0f);
				Frac = Normal * 0.95f;
			}
		}
		else
		{
			float Range = (Max > Min) ? (float)(Max - Min) : 1.0f;
			Frac = std::clamp((float)(*pVal - Min) / Range, 0.0f, 1.0f);
		}

		CUIRect Fill(Track.x, Track.y, Track.w * Frac, Track.h);
		Fill.Draw(ColorRGBA(0.88f, 0.72f, 0.34f, 1.0f), IGraphics::CORNER_ALL, 3.0f);

		const float KnobSize = 14.0f;
		CUIRect Knob(Track.x + Track.w * Frac - KnobSize / 2.0f, SliderRect.y + (SliderRect.h - KnobSize) / 2.0f, KnobSize, KnobSize);
		Knob.Draw(ColorRGBA(0.92f, 0.76f, 0.38f, 1.0f), IGraphics::CORNER_ALL, KnobSize / 2.0f);
		CUIRect KnobInner;
		Knob.Margin(2.5f, &KnobInner);
		KnobInner.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, KnobInner.h / 2.0f);

		// Drag interaction
		if(Ui()->MouseInside(&SliderRect) && Ui()->MouseButton(0) && Track.w > 0.0f)
		{
			float NewFrac = std::clamp((Ui()->MouseX() - Track.x) / Track.w, 0.0f, 1.0f);
			if(InfiniteAtEnd)
			{
				if(NewFrac >= 0.95f)
				{
					*pVal = 0;
				}
				else
				{
					float Ratio = NewFrac / 0.95f;
					int Val = Min + (int)(Ratio * (Max - Min) + 0.5f);
					if(Val >= Max - 15)
						Val = Max;
					*pVal = std::clamp(Val, Min, Max);
				}
			}
			else
			{
				*pVal = Min + (int)(NewFrac * (Max - Min) + 0.5f);
			}
		}
	};

	// Helper: Modern pill button
	auto DoPillButtonRect = [&](const void *pId, const char *pLabel, CUIRect Row, ColorRGBA BgColor) -> bool
	{
		bool Hovered = Ui()->MouseInside(&Row);
		ColorRGBA DrawCol = Hovered ? ColorRGBA(minimum(BgColor.r * 1.15f, 1.0f), minimum(BgColor.g * 1.15f, 1.0f), minimum(BgColor.b * 1.15f, 1.0f), 1.0f) : BgColor;
		Row.Draw(DrawCol, IGraphics::CORNER_ALL, 5.0f);

		TextRender()->TextColor(1.0f, 1.0f, 1.0f, Hovered ? 1.0f : 0.92f);
		Ui()->DoLabel(&Row, pLabel, 11.0f, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		return (Ui()->DoButtonLogic(pId, 0, &Row, BUTTONFLAG_LEFT) & 1);
	};

	auto DoModernPillButton = [&](const void *pId, const char *pLabel, ColorRGBA BgColor, float Height = 26.0f) -> bool
	{
		CUIRect Row;
		Content.HSplitTop(Height, &Row, &Content);
		Content.HSplitTop(4.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(Row);
		return DoPillButtonRect(pId, pLabel, Row, BgColor);
	};

	auto DoDrawerSlotTabs = [&](int &Slot, int MinSlot, const char *const *ppLabels, const void *const *ppIds) -> bool
	{
		const int Count = NUM_DUMMIES - MinSlot;
		CUIRect Row;
		Content.HSplitTop(26.0f, &Row, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(Row);

		bool Switched = false;
		const float CellW = Row.w / (float)Count;
		for(int idx = 0; idx < Count; ++idx)
		{
			const int TargetSlot = MinSlot + idx;
			CUIRect Cell(Row.x + idx * CellW + 2.0f, Row.y, CellW - 4.0f, Row.h);
			const bool Active = (Slot == TargetSlot);
			ColorRGBA Col = Active ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.98f) : ColorRGBA(0.11f, 0.14f, 0.22f, 0.90f);
			if(DoPillButtonRect(ppIds[idx], ppLabels[idx], Cell, Col) && !Active)
			{
				Slot = TargetSlot;
				Switched = true;
			}
		}
		return Switched;
	};
	static const char *const s_apDrawerAllSlotLabels[NUM_DUMMIES] = {"Ana", "Dummy"};

	// -------------------------------------------------------------------------
	// Render Selected Category Content
	// -------------------------------------------------------------------------
	if(m_SettingsSidebarCategory == 0) // 0: Dil (Language)
	{
		DoSectionHeader("Dil Seçimi (Language)");

		char aCurLang[128];
		str_format(aCurLang, sizeof(aCurLang), "Aktif Dil: %s", g_Config.m_ClLanguagefile[0] ? g_Config.m_ClLanguagefile : "default");
		CUIRect CurLangRow;
		Content.HSplitTop(18.0f, &CurLangRow, &Content);
		s_SettingsScrollRegion.AddRect(CurLangRow);
		TextRender()->TextColor(0.40f, 0.90f, 0.50f, 1.0f);
		Ui()->DoLabel(&CurLangRow, aCurLang, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		DoSectionSpace(8.0f);

		const auto &vLangs = g_Localization.Languages();
		static int s_aLangBtnIds[128];
		for(size_t i = 0; i < vLangs.size(); ++i)
		{
			CUIRect LangRow;
			Content.HSplitTop(26.0f, &LangRow, &Content);
			Content.HSplitTop(3.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(LangRow);

			bool IsActive = (str_comp(g_Config.m_ClLanguagefile, vLangs[i].m_Filename.c_str()) == 0);
			ColorRGBA BgCol = IsActive ? ColorRGBA(0.74f, 0.58f, 0.24f, 0.90f) : ColorRGBA(0.10f, 0.13f, 0.20f, 0.85f);
			if(Ui()->MouseInside(&LangRow) && !IsActive)
				BgCol = ColorRGBA(0.18f, 0.23f, 0.36f, 0.95f);
			LangRow.Draw(BgCol, IGraphics::CORNER_ALL, 5.0f);

			CUIRect FlagRect, TextRect, CheckRect;
			LangRow.VSplitLeft(32.0f, &FlagRect, &TextRect);
			TextRect.VSplitRight(26.0f, &TextRect, &CheckRect);
			FlagRect.Margin(4.0f, &FlagRect);
			GameClient()->m_CountryFlags.Render(vLangs[i].m_CountryCode, ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), FlagRect.x, FlagRect.y, FlagRect.w, FlagRect.h);

			TextRender()->TextColor(1.0f, 1.0f, 1.0f, IsActive ? 1.0f : 0.85f);
			Ui()->DoLabel(&TextRect, vLangs[i].m_Name.c_str(), 11.0f, TEXTALIGN_ML);

			if(IsActive)
			{
				TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
				TextRender()->TextColor(1.0f, 0.95f, 0.78f, 1.0f);
				Ui()->DoLabel(&CheckRect, FontIcon::CHECK, 12.0f, TEXTALIGN_MC);
				TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
			}
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			if(Ui()->DoButtonLogic(&s_aLangBtnIds[i % 128], 0, &LangRow, BUTTONFLAG_LEFT) & 1)
			{
				str_copy(g_Config.m_ClLanguagefile, vLangs[i].m_Filename.c_str(), sizeof(g_Config.m_ClLanguagefile));
				GameClient()->OnLanguageChange();
			}
		}
	}
	else if(m_SettingsSidebarCategory == 1) // 1: Genel (General)
	{
		DoSectionHeader("Oyun");
		static CButtonContainer s_BtnDyncam, s_BtnAutoswitch, s_BtnAutoswitchEmpty, s_BtnSmoothDyncam;
		DoModernToggle(&s_BtnDyncam, "Dinamik Kamera", &g_Config.m_ClDyncam);
		DoModernToggle(&s_BtnAutoswitch, "Silah alınınca yeni silahı kullan", &g_Config.m_ClAutoswitchWeapons);
		DoModernToggle(&s_BtnAutoswitchEmpty, "Mermi kalmadığında silahı değiştir", &g_Config.m_ClAutoswitchWeaponsOutOfAmmo);
		DoModernToggle(&s_BtnSmoothDyncam, "Yumuşak Dinamik Kamera", &g_Config.m_ClDyncamSmoothness);

		DoSectionSpace(14.0f);
		DoSectionHeader("İstemci");
		static CButtonContainer s_BtnSkipMenu, s_BtnAutoDemo, s_BtnAutoScreen;
		DoModernToggle(&s_BtnSkipMenu, "Ana menüyü atla", &g_Config.m_ClSkipStartMenu);
		DoModernSlider("İstemci Güncelleme Hızı (Update Rate)", &g_Config.m_ClRefreshRate, 10, 1000, "%s: %d Hz", true);
		DoModernToggle(&s_BtnAutoDemo, "Demoları otomatik olarak kaydet", &g_Config.m_ClAutoDemoRecord);
		DoModernSlider("Maksimum Demo Sayısı", &g_Config.m_ClAutoDemoMax, 1, 50, "%s: %d", false);
		DoModernToggle(&s_BtnAutoScreen, "Oyun bittiğinde otomatik ekran görüntüsü al", &g_Config.m_ClAutoScreenshot);

		DoSectionSpace(14.0f);
		DoSectionHeader("Klasörler & Dosyalar");
		static CButtonContainer s_BtnThemeFolder, s_BtnCfgFolder, s_BtnRecordFolder, s_BtnSettingsFile;
		if(DoModernPillButton(&s_BtnThemeFolder, "Tema klasörü", ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f)))
		{
			GameClient()->m_WnklModClient.m_Background.OpenFolder();
		}
		if(DoModernPillButton(&s_BtnCfgFolder, "Konfigürasyon klasörü", ColorRGBA(0.22f, 0.28f, 0.42f, 0.95f)))
		{
			char aPath[512];
			Storage()->GetCompletePath(IStorage::TYPE_SAVE, "", aPath, sizeof(aPath));
			Client()->ViewFile(aPath);
		}
		if(DoModernPillButton(&s_BtnRecordFolder, "Kayıt dosyası (Demolar)", ColorRGBA(0.18f, 0.23f, 0.36f, 0.95f)))
		{
			char aPath[512];
			Storage()->GetCompletePath(IStorage::TYPE_SAVE, "demos", aPath, sizeof(aPath));
			Client()->ViewFile(aPath);
		}
		if(DoModernPillButton(&s_BtnSettingsFile, "Ayarlar dosyası (settings07.cfg)", ColorRGBA(0.14f, 0.18f, 0.29f, 0.95f)))
		{
			char aPath[512];
			Storage()->GetCompletePath(IStorage::TYPE_SAVE, "settings07.cfg", aPath, sizeof(aPath));
			Client()->ViewFile(aPath);
		}
	}
	else if(m_SettingsSidebarCategory == 2) // 2: Oyuncu (Player)
	{
		DoSectionHeader("Oyuncu & Dummy Kimliği");
		static int s_aCat2SlotIds[NUM_DUMMIES];
		const void *apCat2SlotIdPtrs[NUM_DUMMIES] = {&s_aCat2SlotIds[0], &s_aCat2SlotIds[1]};
		const bool SwitchedCat2Slot = DoDrawerSlotTabs(m_Dummy, 0, s_apDrawerAllSlotLabels, apCat2SlotIdPtrs);
		const auto Profile = g_Config.SlotProfile(m_Dummy);

		CUIRect NameLabelRow, NameInputRow;
		Content.HSplitTop(16.0f, &NameLabelRow, &Content);
		s_SettingsScrollRegion.AddRect(NameLabelRow);
		TextRender()->TextColor(0.85f, 0.82f, 0.92f, 0.90f);
		Ui()->DoLabel(&NameLabelRow, m_Dummy ? "Dummy İsmi" : "Oyuncu İsmi", 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		Content.HSplitTop(28.0f, &NameInputRow, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(NameInputRow);

		static CLineInputBuffered<64> s_PlayerNameInput;
		if(SwitchedCat2Slot)
			s_PlayerNameInput.Set(Profile.m_pName);
		const char *pCurName = s_PlayerNameInput.GetString();
		if(!s_PlayerNameInput.IsActive() && (!pCurName || str_comp(pCurName, Profile.m_pName) != 0))
			s_PlayerNameInput.Set(Profile.m_pName);

		ColorRGBA NameBorder = s_PlayerNameInput.IsActive() ? BorderActive : BorderInactive;
		Ui()->DoEditBox(&s_PlayerNameInput, &NameInputRow, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &NameBorder);
		pCurName = s_PlayerNameInput.GetString();
		if(!SwitchedCat2Slot && pCurName && str_comp(Profile.m_pName, pCurName) != 0)
		{
			str_copy(Profile.m_pName, pCurName, Profile.m_NameSize);
			SetNeedSendInfo();
		}

		CUIRect ClanLabelRow, ClanInputRow;
		Content.HSplitTop(16.0f, &ClanLabelRow, &Content);
		s_SettingsScrollRegion.AddRect(ClanLabelRow);
		TextRender()->TextColor(0.85f, 0.82f, 0.92f, 0.90f);
		Ui()->DoLabel(&ClanLabelRow, "Klan İsmi", 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		Content.HSplitTop(28.0f, &ClanInputRow, &Content);
		Content.HSplitTop(14.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(ClanInputRow);

		static CLineInputBuffered<64> s_ClanNameInput;
		if(SwitchedCat2Slot)
			s_ClanNameInput.Set(Profile.m_pClan);
		const char *pCurClan = s_ClanNameInput.GetString();
		if(!s_ClanNameInput.IsActive() && (!pCurClan || str_comp(pCurClan, Profile.m_pClan) != 0))
			s_ClanNameInput.Set(Profile.m_pClan);

		ColorRGBA ClanBorder = s_ClanNameInput.IsActive() ? BorderActive : BorderInactive;
		Ui()->DoEditBox(&s_ClanNameInput, &ClanInputRow, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &ClanBorder);
		pCurClan = s_ClanNameInput.GetString();
		if(!SwitchedCat2Slot && pCurClan && str_comp(Profile.m_pClan, pCurClan) != 0)
		{
			str_copy(Profile.m_pClan, pCurClan, Profile.m_ClanSize);
			SetNeedSendInfo();
		}

		DoSectionHeader("Bayrak / Ülke Seçimi");
		CUIRect CurFlagRow;
		Content.HSplitTop(28.0f, &CurFlagRow, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(CurFlagRow);

		CUIRect CurFlagIcon, CurFlagText;
		CurFlagRow.VSplitLeft(36.0f, &CurFlagIcon, &CurFlagText);
		CurFlagIcon.Margin(2.0f, &CurFlagIcon);
		GameClient()->m_CountryFlags.Render(*Profile.m_pCountry, ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), CurFlagIcon.x, CurFlagIcon.y, CurFlagIcon.w, CurFlagIcon.h);
		char aFlagInfo[64];
		str_format(aFlagInfo, sizeof(aFlagInfo), "Aktif Kod: %d", *Profile.m_pCountry);
		TextRender()->TextColor(0.85f, 0.82f, 0.92f, 0.90f);
		Ui()->DoLabel(&CurFlagText, aFlagInfo, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// Bayrak Arama Kutusu
		static CLineInputBuffered<32> s_DrawerFlagSearch;
		CUIRect FlagSearchRow;
		Content.HSplitTop(24.0f, &FlagSearchRow, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(FlagSearchRow);

		ColorRGBA FlagSearchBorder = s_DrawerFlagSearch.IsActive() ? BorderActive : BorderInactive;
		CUIRect FlagSearchInner, FlagSearchIcon;
		FlagSearchRow.VSplitRight(24.0f, &FlagSearchInner, &FlagSearchIcon);
		FlagSearchInner.Margin(2.0f, &FlagSearchInner);
		Ui()->DoEditBox(&s_DrawerFlagSearch, &FlagSearchRow, 10.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &FlagSearchBorder);

		const char *pFlagSearchStr = s_DrawerFlagSearch.GetString();
		if((!pFlagSearchStr || pFlagSearchStr[0] == '\0') && !s_DrawerFlagSearch.IsActive())
		{
			TextRender()->TextColor(0.58f, 0.64f, 0.72f, 0.85f);
			Ui()->DoLabel(&FlagSearchInner, "Bayrak ara (TR, DE, US...)", 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}

		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		TextRender()->TextColor(0.84f, 0.74f, 0.48f, 0.85f);
		Ui()->DoLabel(&FlagSearchIcon, FontIcon::MAGNIFYING_GLASS, 10.5f, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		// Tam Bayrak Izgarası (Filtrelenmiş tüm bayraklar)
		std::vector<const CCountryFlags::CCountryFlag *> vpDrawerFlags;
		for(size_t f = 0; f < GameClient()->m_CountryFlags.Num(); ++f)
		{
			const CCountryFlags::CCountryFlag &Entry = GameClient()->m_CountryFlags.GetByIndex(f);
			if(pFlagSearchStr && pFlagSearchStr[0] != '\0' && !str_find_nocase(Entry.m_aCountryCodeString, pFlagSearchStr))
				continue;
			vpDrawerFlags.push_back(&Entry);
		}

		const int Cols = 5;
		const float CellHeight = 26.0f;
		const int NumFlags = (int)vpDrawerFlags.size();
		const int NumRows = (NumFlags + Cols - 1) / Cols;

		for(int r = 0; r < NumRows; ++r)
		{
			CUIRect FlagRow;
			Content.HSplitTop(CellHeight, &FlagRow, &Content);
			Content.HSplitTop(4.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(FlagRow);

			float CellWidth = FlagRow.w / (float)Cols;
			for(int c = 0; c < Cols; ++c)
			{
				int Idx = r * Cols + c;
				if(Idx >= NumFlags)
					break;

				const CCountryFlags::CCountryFlag *pFlag = vpDrawerFlags[Idx];
				CUIRect Cell(FlagRow.x + (float)c * CellWidth + 2.0f, FlagRow.y, CellWidth - 4.0f, FlagRow.h);
				bool IsCur = (*Profile.m_pCountry == pFlag->m_CountryCode);
				ColorRGBA CellBg = IsCur ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : ColorRGBA(0.10f, 0.13f, 0.20f, 0.85f);
				if(Ui()->MouseInside(&Cell) && !IsCur)
					CellBg = ColorRGBA(0.20f, 0.25f, 0.38f, 0.92f);
				Cell.Draw(CellBg, IGraphics::CORNER_ALL, 4.0f);

				CUIRect FIcon, FText;
				Cell.VSplitLeft(20.0f, &FIcon, &FText);
				FIcon.Margin(3.0f, &FIcon);
				GameClient()->m_CountryFlags.Render(pFlag->m_CountryCode, ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), FIcon.x, FIcon.y, FIcon.w, FIcon.h);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
				Ui()->DoLabel(&FText, pFlag->m_aCountryCodeString, 9.5f, TEXTALIGN_MC);

				if(Ui()->DoButtonLogic((void*)pFlag, 0, &Cell, BUTTONFLAG_LEFT) & 1)
				{
					*Profile.m_pCountry = pFlag->m_CountryCode;
					SetNeedSendInfo();
				}
			}
		}
	}
	else if(m_SettingsSidebarCategory == 3) // 3: Tee (Skins & Colors)
	{
		DoSectionHeader("Canlı Tee Önizlemesi");
		static int s_aCat3SlotIds[NUM_DUMMIES];
		const void *apCat3SlotIdPtrs[NUM_DUMMIES] = {&s_aCat3SlotIds[0], &s_aCat3SlotIds[1]};
		const bool SwitchedCat3Slot = DoDrawerSlotTabs(m_Dummy, 0, s_apDrawerAllSlotLabels, apCat3SlotIdPtrs);
		const auto Profile = g_Config.SlotProfile(m_Dummy);

		CUIRect TeeBox;
		Content.HSplitTop(86.0f, &TeeBox, &Content);
		Content.HSplitTop(10.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(TeeBox);

		TeeBox.Draw(ColorRGBA(0.12f, 0.10f, 0.17f, 0.90f), IGraphics::CORNER_ALL, 8.0f);
		CTeeRenderInfo CurrentTeeInfo;
		CurrentTeeInfo.Apply(GameClient()->m_Skins.Find(Profile.m_pSkin));
		CurrentTeeInfo.ApplyColors(*Profile.m_pUseCustomColor, *Profile.m_pColorBody, *Profile.m_pColorFeet);
		CurrentTeeInfo.m_Size = 60.0f;
		vec2 TeePreviewCenter(TeeBox.x + TeeBox.w / 2.0f, TeeBox.y + TeeBox.h / 2.0f);
		RenderTools()->RenderTee(CAnimState::GetIdle(), &CurrentTeeInfo, *Profile.m_pDefaultEyes, vec2(1.0f, 0.0f), TeePreviewCenter);

		DoSectionHeader("Skin Seçimi");
		CUIRect SkinRow;
		Content.HSplitTop(28.0f, &SkinRow, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(SkinRow);

		CUIRect BtnPrevSkin, SkinInputBox, BtnNextSkin;
		SkinRow.VSplitLeft(28.0f, &BtnPrevSkin, &SkinInputBox);
		SkinInputBox.VSplitRight(28.0f, &SkinInputBox, &BtnNextSkin);
		SkinInputBox.VMargin(4.0f, &SkinInputBox);

		static CButtonContainer s_BtnPrevSkinId, s_BtnNextSkinId;
		if(DoPillButtonRect(&s_BtnPrevSkinId, "<", BtnPrevSkin, ColorRGBA(0.20f, 0.17f, 0.28f, 0.90f)))
		{
			const auto &vSkins = GameClient()->m_Skins.SkinList().Skins();
			if(!vSkins.empty())
			{
				int Found = 0;
				for(size_t i = 0; i < vSkins.size(); ++i)
				{
					if(str_comp(vSkins[i].SkinContainer()->Name(), Profile.m_pSkin) == 0)
					{
						Found = (int)i;
						break;
					}
				}
				int PrevIdx = (Found - 1 + vSkins.size()) % vSkins.size();
				str_copy(Profile.m_pSkin, vSkins[PrevIdx].SkinContainer()->Name(), Profile.m_SkinSize);
				SetNeedSendInfo();
			}
		}
		if(DoPillButtonRect(&s_BtnNextSkinId, ">", BtnNextSkin, ColorRGBA(0.20f, 0.17f, 0.28f, 0.90f)))
		{
			const auto &vSkins = GameClient()->m_Skins.SkinList().Skins();
			if(!vSkins.empty())
			{
				int Found = 0;
				for(size_t i = 0; i < vSkins.size(); ++i)
				{
					if(str_comp(vSkins[i].SkinContainer()->Name(), Profile.m_pSkin) == 0)
					{
						Found = (int)i;
						break;
					}
				}
				int NextIdx = (Found + 1) % vSkins.size();
				str_copy(Profile.m_pSkin, vSkins[NextIdx].SkinContainer()->Name(), Profile.m_SkinSize);
				SetNeedSendInfo();
			}
		}

		static CLineInputBuffered<64> s_SkinInput;
		if(SwitchedCat3Slot)
			s_SkinInput.Set(Profile.m_pSkin);
		const char *pCurSkin = s_SkinInput.GetString();
		if(!s_SkinInput.IsActive() && (!pCurSkin || str_comp(pCurSkin, Profile.m_pSkin) != 0))
			s_SkinInput.Set(Profile.m_pSkin);

		ColorRGBA SkinBorder = s_SkinInput.IsActive() ? BorderActive : BorderInactive;
		Ui()->DoEditBox(&s_SkinInput, &SkinInputBox, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &SkinBorder);
		pCurSkin = s_SkinInput.GetString();
		if(!SwitchedCat3Slot && pCurSkin && str_comp(Profile.m_pSkin, pCurSkin) != 0)
		{
			str_copy(Profile.m_pSkin, pCurSkin, Profile.m_SkinSize);
			SetNeedSendInfo();
		}

		// Hızlı Skin Arama ve Canlı Önizleme Izgarası
		static CLineInputBuffered<32> s_DrawerSkinFilterInput;
		CUIRect SkinFilterRow;
		Content.HSplitTop(24.0f, &SkinFilterRow, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(SkinFilterRow);

		ColorRGBA SkinFilterBorder = s_DrawerSkinFilterInput.IsActive() ? BorderActive : BorderInactive;
		CUIRect SkinFilterInner, SkinFilterIcon;
		SkinFilterRow.VSplitRight(24.0f, &SkinFilterInner, &SkinFilterIcon);
		SkinFilterInner.Margin(2.0f, &SkinFilterInner);
		Ui()->DoEditBox(&s_DrawerSkinFilterInput, &SkinFilterRow, 10.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &SkinFilterBorder);

		const char *pSkinFilterStr = s_DrawerSkinFilterInput.GetString();
		if((!pSkinFilterStr || pSkinFilterStr[0] == '\0') && !s_DrawerSkinFilterInput.IsActive())
		{
			TextRender()->TextColor(0.58f, 0.64f, 0.72f, 0.85f);
			Ui()->DoLabel(&SkinFilterInner, "Skin ara...", 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}

		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		TextRender()->TextColor(0.84f, 0.74f, 0.48f, 0.85f);
		Ui()->DoLabel(&SkinFilterIcon, FontIcon::MAGNIFYING_GLASS, 10.5f, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		const auto &vAllSkins = GameClient()->m_Skins.SkinList().Skins();
		std::vector<const CSkins::CSkinContainer *> vpFilteredSkinContainers;
		for(size_t s = 0; s < vAllSkins.size(); ++s)
		{
			const CSkins::CSkinContainer *pContainer = vAllSkins[s].SkinContainer();
			if(!pContainer) continue;
			if(pSkinFilterStr && pSkinFilterStr[0] != '\0' && !str_find_nocase(pContainer->Name(), pSkinFilterStr))
				continue;
			vpFilteredSkinContainers.push_back(pContainer);
			if(vpFilteredSkinContainers.size() >= 36)
				break;
		}

		const int SkinCols = 4;
		const float SkinCellH = 50.0f;
		const int NumSkinCells = (int)vpFilteredSkinContainers.size();
		const int NumSkinRows = (NumSkinCells + SkinCols - 1) / SkinCols;

		for(int r = 0; r < NumSkinRows; ++r)
		{
			CUIRect SkinGridRow;
			Content.HSplitTop(SkinCellH, &SkinGridRow, &Content);
			Content.HSplitTop(4.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(SkinGridRow);

			float CellWidth = SkinGridRow.w / (float)SkinCols;
			for(int c = 0; c < SkinCols; ++c)
			{
				int Idx = r * SkinCols + c;
				if(Idx >= NumSkinCells)
					break;

				const CSkins::CSkinContainer *pSkinContainer = vpFilteredSkinContainers[Idx];
				CUIRect Cell(SkinGridRow.x + (float)c * CellWidth + 2.0f, SkinGridRow.y, CellWidth - 4.0f, SkinGridRow.h);
				bool IsCur = (str_comp(Profile.m_pSkin, pSkinContainer->Name()) == 0);
				bool Hovered = Ui()->MouseInside(&Cell);

				ColorRGBA CellBg = IsCur ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : (Hovered ? ColorRGBA(0.18f, 0.22f, 0.35f, 0.92f) : ColorRGBA(0.08f, 0.10f, 0.17f, 0.85f));
				Cell.Draw(CellBg, IGraphics::CORNER_ALL, 5.0f);
				if(IsCur)
					Cell.DrawOutline(ColorRGBA(0.96f, 0.84f, 0.50f, 1.0f));

				CUIRect SkinTeePart, SkinNamePart;
				Cell.HSplitBottom(13.0f, &SkinTeePart, &SkinNamePart);

				CTeeRenderInfo CellTeeInfo;
				CellTeeInfo.Apply(GameClient()->m_Skins.Find(pSkinContainer->Name()));
				CellTeeInfo.ApplyColors(*Profile.m_pUseCustomColor, *Profile.m_pColorBody, *Profile.m_pColorFeet);
				CellTeeInfo.m_Size = 26.0f;
				RenderTools()->RenderTee(CAnimState::GetIdle(), &CellTeeInfo, *Profile.m_pDefaultEyes, vec2(1.0f, 0.0f), SkinTeePart.Center());

				TextRender()->TextColor(IsCur ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(0.82f, 0.86f, 0.94f, 0.90f));
				Ui()->DoLabel(&SkinNamePart, pSkinContainer->Name(), 8.0f, TEXTALIGN_MC);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

				if(Ui()->DoButtonLogic((void*)pSkinContainer, 0, &Cell, BUTTONFLAG_LEFT) & 1)
				{
					str_copy(Profile.m_pSkin, pSkinContainer->Name(), Profile.m_SkinSize);
					SetNeedSendInfo();
				}
			}
		}

		DoSectionSpace(10.0f);
		DoSectionHeader("Özel Renk Ayarları");
		const int PrevUseCustomColor = *Profile.m_pUseCustomColor;
		const unsigned PrevColorBody = *Profile.m_pColorBody;
		const unsigned PrevColorFeet = *Profile.m_pColorFeet;
		static CButtonContainer s_BtnCustomCol;
		DoModernToggle(&s_BtnCustomCol, "Özel Renk Kullan (Custom Color)", Profile.m_pUseCustomColor);

		if(*Profile.m_pUseCustomColor)
		{
			DoModernSlider("Gövde Rengi (Body Color)", Profile.m_pColorBody, 0, 16777215, "%s: #%06X", false);
			DoModernSlider("Ayak Rengi (Feet Color)", Profile.m_pColorFeet, 0, 16777215, "%s: #%06X", false);
		}
		if(*Profile.m_pUseCustomColor != PrevUseCustomColor || *Profile.m_pColorBody != PrevColorBody || *Profile.m_pColorFeet != PrevColorFeet)
		{
			SetNeedSendInfo();
		}
	}
	else if(m_SettingsSidebarCategory == 4) // 4: Görünüm (Appearance & HUD)
	{
		DoSectionHeader("HUD & Görünüm Ayarları");
		static CButtonContainer s_BtnHud1, s_BtnHud2, s_BtnHud3, s_BtnHud4, s_BtnHud5;
		DoModernToggle(&s_BtnHud1, "Oyun İçi HUD'u Göster", &g_Config.m_ClShowhud);
		DoModernToggle(&s_BtnHud2, "Can, Kalkan ve Mermi Göstergesi", &g_Config.m_ClShowhudHealthAmmo);
		DoModernToggle(&s_BtnHud3, "DDRace Özel HUD'u Göster", &g_Config.m_ClShowhudDDRace);
		DoModernToggle(&s_BtnHud4, "Ekran Kare Hızı (FPS) Göstergesi", &g_Config.m_ClShowfps);
		DoModernToggle(&s_BtnHud5, "Oyuncu ID Numaralarını Göster", &g_Config.m_ClShowIds);

		DoSectionSpace(14.0f);
		DoSectionHeader("Özel Arka Plan (PNG / JPG)");
		static CButtonContainer s_BtnGotoBg;
		if(DoModernPillButton(&s_BtnGotoBg, "Arka Plan Resimlerini Seç (İstemci Sekmesi)", ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f)))
		{
			m_SettingsSidebarCategory = 8;
		}
	}
	else if(m_SettingsSidebarCategory == 5) // 5: Kontroller (Controls)
	{
		DoSectionHeader("Hareket Tuşları");
		struct SBindInfo { const char *m_pLabel; const char *m_pCmd; };
		static const SBindInfo s_aMoveBinds[] = {
			{"Sola Git", "+left"},
			{"Sağa Git", "+right"},
			{"Zıpla", "+jump"},
			{"Ateş Et", "+fire"},
			{"Kanca At", "+hook"},
			{"Kanca Çarpışma Çizgisi", "+showhookcoll"}
		};
		static CButtonContainer s_aMoveBtnIds[6], s_aMoveClearIds[6];
		for(int i = 0; i < 6; ++i)
		{
			CUIRect Row;
			Content.HSplitTop(26.0f, &Row, &Content);
			Content.HSplitTop(2.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(Row);

			CUIRect LabelRect, KeyRect;
			Row.VSplitRight(120.0f, &LabelRect, &KeyRect);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.90f);
			Ui()->DoLabel(&LabelRect, s_aMoveBinds[i].m_pLabel, 11.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			char aCurKey[64];
			GameClient()->m_Binds.GetKey(s_aMoveBinds[i].m_pCmd, aCurKey, sizeof(aCurKey));
			if(!aCurKey[0])
				str_copy(aCurKey, "---", sizeof(aCurKey));

			KeyRect.Margin(2.0f, &KeyRect);
			KeyRect.Draw(ColorRGBA(0.18f, 0.16f, 0.24f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(0.85f, 0.75f, 1.0f, 1.0f);
			Ui()->DoLabel(&KeyRect, aCurKey, 10.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			const CKeyBinder::CKeyReaderResult Res = GameClient()->m_KeyBinder.DoKeyReader(&s_aMoveBtnIds[i], &s_aMoveClearIds[i], &KeyRect, EMPTY_BIND_SLOT, false);
			if(Res.m_Bind != EMPTY_BIND_SLOT && Res.m_Bind.m_Key != KEY_UNKNOWN)
			{
				GameClient()->m_Binds.Bind(Res.m_Bind.m_Key, s_aMoveBinds[i].m_pCmd, false, Res.m_Bind.m_ModifierMask);
			}
		}

		DoSectionSpace(14.0f);
		DoSectionHeader("Silah Tuşları");
		static const SBindInfo s_aWeaponBinds[] = {
			{"Çekiç (Hammer)", "+weapon1"},
			{"Tabanca (Pistol)", "+weapon2"},
			{"Pompalı (Shotgun)", "+weapon3"},
			{"Roket (Grenade)", "+weapon4"},
			{"Lazer (Laser)", "+weapon5"}
		};
		static CButtonContainer s_aWepBtnIds[5], s_aWepClearIds[5];
		for(int i = 0; i < 5; ++i)
		{
			CUIRect Row;
			Content.HSplitTop(26.0f, &Row, &Content);
			Content.HSplitTop(2.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(Row);

			CUIRect LabelRect, KeyRect;
			Row.VSplitRight(120.0f, &LabelRect, &KeyRect);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.90f);
			Ui()->DoLabel(&LabelRect, s_aWeaponBinds[i].m_pLabel, 11.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			char aCurKey[64];
			GameClient()->m_Binds.GetKey(s_aWeaponBinds[i].m_pCmd, aCurKey, sizeof(aCurKey));
			if(!aCurKey[0])
				str_copy(aCurKey, "---", sizeof(aCurKey));

			KeyRect.Margin(2.0f, &KeyRect);
			KeyRect.Draw(ColorRGBA(0.18f, 0.16f, 0.24f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(0.85f, 0.75f, 1.0f, 1.0f);
			Ui()->DoLabel(&KeyRect, aCurKey, 10.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			const CKeyBinder::CKeyReaderResult Res = GameClient()->m_KeyBinder.DoKeyReader(&s_aWepBtnIds[i], &s_aWepClearIds[i], &KeyRect, EMPTY_BIND_SLOT, false);
			if(Res.m_Bind != EMPTY_BIND_SLOT && Res.m_Bind.m_Key != KEY_UNKNOWN)
			{
				GameClient()->m_Binds.Bind(Res.m_Bind.m_Key, s_aWeaponBinds[i].m_pCmd, false, Res.m_Bind.m_ModifierMask);
			}
		}

		DoSectionSpace(14.0f);
		DoSectionHeader("Diğer Tuşlar");
		static const SBindInfo s_aMiscBinds[] = {
			{"Evet Oyu Ver", "vote yes"},
			{"Hayır Oyu Ver", "vote no"},
			{"İntihar Et (Kill)", "kill"}
		};
		static CButtonContainer s_aMiscBtnIds[3], s_aMiscClearIds[3];
		for(int i = 0; i < 3; ++i)
		{
			CUIRect Row;
			Content.HSplitTop(26.0f, &Row, &Content);
			Content.HSplitTop(2.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(Row);

			CUIRect LabelRect, KeyRect;
			Row.VSplitRight(120.0f, &LabelRect, &KeyRect);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.90f);
			Ui()->DoLabel(&LabelRect, s_aMiscBinds[i].m_pLabel, 11.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			char aCurKey[64];
			GameClient()->m_Binds.GetKey(s_aMiscBinds[i].m_pCmd, aCurKey, sizeof(aCurKey));
			if(!aCurKey[0])
				str_copy(aCurKey, "---", sizeof(aCurKey));

			KeyRect.Margin(2.0f, &KeyRect);
			KeyRect.Draw(ColorRGBA(0.18f, 0.16f, 0.24f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(0.85f, 0.75f, 1.0f, 1.0f);
			Ui()->DoLabel(&KeyRect, aCurKey, 10.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			const CKeyBinder::CKeyReaderResult Res = GameClient()->m_KeyBinder.DoKeyReader(&s_aMiscBtnIds[i], &s_aMiscClearIds[i], &KeyRect, EMPTY_BIND_SLOT, false);
			if(Res.m_Bind != EMPTY_BIND_SLOT && Res.m_Bind.m_Key != KEY_UNKNOWN)
			{
				GameClient()->m_Binds.Bind(Res.m_Bind.m_Key, s_aMiscBinds[i].m_pCmd, false, Res.m_Bind.m_ModifierMask);
			}
		}
	}
	else if(m_SettingsSidebarCategory == 6) // 6: Grafik (Graphics)
	{
		DoSectionHeader("Ekran & Çözünürlük");

		struct SResOption { int m_W; int m_H; const char *m_pName; };
		static const SResOption s_aResOptions[] = {
			{1920, 1080, "1920x1080"},
			{2560, 1440, "2560x1440"},
			{1600, 900, "1600x900"},
			{1366, 768, "1366x768"},
			{1280, 720, "1280x720"}
		};

		CUIRect ResRow1, ResRow2;
		Content.HSplitTop(26.0f, &ResRow1, &Content);
		Content.HSplitTop(4.0f, nullptr, &Content);
		Content.HSplitTop(26.0f, &ResRow2, &Content);
		Content.HSplitTop(10.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(ResRow1);
		s_SettingsScrollRegion.AddRect(ResRow2);

		static int s_aResBtnIds[5];
		float ResW1 = ResRow1.w / 3.0f;
		for(int i = 0; i < 3; ++i)
		{
			CUIRect Cell(ResRow1.x + i * ResW1 + 2.0f, ResRow1.y, ResW1 - 4.0f, ResRow1.h);
			bool IsActive = (g_Config.m_GfxScreenWidth == s_aResOptions[i].m_W && g_Config.m_GfxScreenHeight == s_aResOptions[i].m_H);
			ColorRGBA CellBg = IsActive ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : ColorRGBA(0.10f, 0.13f, 0.20f, 0.85f);
			if(Ui()->MouseInside(&Cell) && !IsActive)
				CellBg = ColorRGBA(0.20f, 0.25f, 0.38f, 0.92f);
			Cell.Draw(CellBg, IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, IsActive ? 1.0f : 0.85f);
			Ui()->DoLabel(&Cell, s_aResOptions[i].m_pName, 10.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			if(Ui()->DoButtonLogic(&s_aResBtnIds[i], 0, &Cell, BUTTONFLAG_LEFT) & 1)
			{
				g_Config.m_GfxScreenWidth = s_aResOptions[i].m_W;
				g_Config.m_GfxScreenHeight = s_aResOptions[i].m_H;
				Graphics()->Resize(s_aResOptions[i].m_W, s_aResOptions[i].m_H, g_Config.m_GfxScreenRefreshRate);
			}
		}

		float ResW2 = ResRow2.w / 2.0f;
		for(int i = 3; i < 5; ++i)
		{
			CUIRect Cell(ResRow2.x + (i - 3) * ResW2 + 2.0f, ResRow2.y, ResW2 - 4.0f, ResRow2.h);
			bool IsActive = (g_Config.m_GfxScreenWidth == s_aResOptions[i].m_W && g_Config.m_GfxScreenHeight == s_aResOptions[i].m_H);
			ColorRGBA CellBg = IsActive ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : ColorRGBA(0.10f, 0.13f, 0.20f, 0.85f);
			if(Ui()->MouseInside(&Cell) && !IsActive)
				CellBg = ColorRGBA(0.20f, 0.25f, 0.38f, 0.92f);
			Cell.Draw(CellBg, IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, IsActive ? 1.0f : 0.85f);
			Ui()->DoLabel(&Cell, s_aResOptions[i].m_pName, 10.5f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			if(Ui()->DoButtonLogic(&s_aResBtnIds[i], 0, &Cell, BUTTONFLAG_LEFT) & 1)
			{
				g_Config.m_GfxScreenWidth = s_aResOptions[i].m_W;
				g_Config.m_GfxScreenHeight = s_aResOptions[i].m_H;
				Graphics()->Resize(s_aResOptions[i].m_W, s_aResOptions[i].m_H, g_Config.m_GfxScreenRefreshRate);
			}
		}

		DoSectionSpace(14.0f);
		DoSectionHeader("Ekran Oranı Kilidi (Stretched Aspect Ratio)");

		CUIRect AspectCard;
		const float CardHeight = g_Config.m_WnklAspectRatioEnabled ? 205.0f : 54.0f;
		Content.HSplitTop(CardHeight, &AspectCard, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(AspectCard);

		AspectCard.Draw(ColorRGBA(0.065f, 0.060f, 0.085f, 0.85f), IGraphics::CORNER_ALL, 6.0f);
		CUIRect CardBorder(AspectCard.x, AspectCard.y, AspectCard.w, AspectCard.h);
		CardBorder.Draw(ColorRGBA(0.18f, 0.16f, 0.25f, 0.50f), IGraphics::CORNER_ALL, 6.0f);

		CUIRect CardHeader, CardBody;
		AspectCard.Margin(8.0f, &AspectCard);
		AspectCard.HSplitTop(26.0f, &CardHeader, &CardBody);

		// Header: Title and Toggle Switch
		CUIRect HeaderTitle, HeaderToggle;
		CardHeader.VSplitRight(36.0f, &HeaderTitle, &HeaderToggle);
		TextRender()->TextColor(0.95f, 0.95f, 0.98f, 1.0f);
		Ui()->DoLabel(&HeaderTitle, "Ekran Oranını Kilitle", 12.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		CUIRect ARTrack(HeaderToggle.x + 4.0f, HeaderToggle.y + 6.0f, 24.0f, 12.0f);
		ARTrack.Draw(g_Config.m_WnklAspectRatioEnabled ? ColorRGBA(0.84f, 0.68f, 0.30f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.0f);
		CUIRect ARKnob(g_Config.m_WnklAspectRatioEnabled ? ARTrack.x + ARTrack.w - 11.0f : ARTrack.x + 1.0f, ARTrack.y + 1.0f, 10.0f, 10.0f);
		ARKnob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, 5.0f);

		static int s_BtnToggleAspect;
		if(Ui()->DoButtonLogic(&s_BtnToggleAspect, 0, &HeaderToggle, BUTTONFLAG_LEFT) & 1)
		{
			g_Config.m_WnklAspectRatioEnabled = !g_Config.m_WnklAspectRatioEnabled;
		}

		if(!g_Config.m_WnklAspectRatioEnabled)
		{
			CUIRect OffLabel;
			CardBody.HSplitTop(14.0f, &OffLabel, nullptr);
			TextRender()->TextColor(0.45f, 0.43f, 0.55f, 0.85f);
			Ui()->DoLabel(&OffLabel, "Bu özellik kapalıyken varsayılan ekran en/boy oranı kullanılır.", 9.5f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else
		{
			// 1. Oran Seçim Barı (Preset Tabs)
			CUIRect RatioBar;
			CardBody.HSplitTop(22.0f, &RatioBar, &CardBody);
			CardBody.HSplitTop(6.0f, nullptr, &CardBody);

			const char *apRatios[] = {"4:3", "16:10", "16:9", "5:4", "Özel (Custom)"};
			static CButtonContainer s_aRatioButtons[5];
			const float TabWidth = RatioBar.w / 5.0f;
			for(int r = 0; r < 5; ++r)
			{
				CUIRect RBtn(RatioBar.x + r * TabWidth, RatioBar.y, TabWidth, RatioBar.h);
				RBtn.Margin(1.0f, &RBtn);

				bool IsActive = false;
				if(r == 0 && g_Config.m_WnklAspectRatioCustom == 0 && (g_Config.m_WnklAspectRatio == 133 || g_Config.m_WnklAspectRatio == 130)) IsActive = true;
				else if(r == 1 && g_Config.m_WnklAspectRatioCustom == 0 && g_Config.m_WnklAspectRatio == 160) IsActive = true;
				else if(r == 2 && g_Config.m_WnklAspectRatioCustom == 0 && g_Config.m_WnklAspectRatio == 177) IsActive = true;
				else if(r == 3 && g_Config.m_WnklAspectRatioCustom == 0 && (g_Config.m_WnklAspectRatio == 125 || g_Config.m_WnklAspectRatio == 115)) IsActive = true;
				else if(r == 4 && g_Config.m_WnklAspectRatioCustom != 0) IsActive = true;

				bool IsHovered = Ui()->MouseInside(&RBtn);
				ColorRGBA BtnBg = IsActive ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : (IsHovered ? ColorRGBA(0.20f, 0.25f, 0.38f, 0.90f) : ColorRGBA(0.09f, 0.11f, 0.18f, 0.65f));
				RBtn.Draw(BtnBg, IGraphics::CORNER_ALL, 4.0f);

				TextRender()->TextColor(1.0f, 1.0f, 1.0f, IsActive ? 1.0f : 0.75f);
				Ui()->DoLabel(&RBtn, apRatios[r], 9.5f, TEXTALIGN_MC);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

				if(Ui()->DoButtonLogic(&s_aRatioButtons[r], 0, &RBtn, BUTTONFLAG_LEFT) & 1)
				{
					if(r == 0) { g_Config.m_WnklAspectRatioCustom = 0; g_Config.m_WnklAspectRatio = 133; }
					else if(r == 1) { g_Config.m_WnklAspectRatioCustom = 0; g_Config.m_WnklAspectRatio = 160; }
					else if(r == 2) { g_Config.m_WnklAspectRatioCustom = 0; g_Config.m_WnklAspectRatio = 177; }
					else if(r == 3) { g_Config.m_WnklAspectRatioCustom = 0; g_Config.m_WnklAspectRatio = 125; }
					else if(r == 4) { g_Config.m_WnklAspectRatioCustom = 1; }
				}
			}

			// 2. Hızlı Çözünürlük Butonları (Quick Res Presets)
			CUIRect QuickResRow;
			CardBody.HSplitTop(20.0f, &QuickResRow, &CardBody);
			CardBody.HSplitTop(6.0f, nullptr, &CardBody);

			struct SQuickRes { int m_W; int m_H; const char *m_pLabel; };
			static const SQuickRes s_aQuickRes[] = {
				{1440, 1080, "1440x1080"},
				{1280, 960, "1280x960"},
				{1024, 768, "1024x768"},
				{1280, 1024, "1280x1024"},
				{1152, 864, "1152x864"},
				{1350, 1080, "1350x1080"}
			};
			const int NumQuickRes = 6;
			const float QWidth = QuickResRow.w / (float)NumQuickRes;
			static CButtonContainer s_aQuickResBtns[6];

			for(int q = 0; q < NumQuickRes; ++q)
			{
				CUIRect QBtn(QuickResRow.x + q * QWidth, QuickResRow.y, QWidth, QuickResRow.h);
				QBtn.Margin(1.0f, &QBtn);

				bool IsActive = (g_Config.m_WnklAspectRatioCustom != 0 && g_Config.m_WnklAspectRatioCustomX == s_aQuickRes[q].m_W && g_Config.m_WnklAspectRatioCustomY == s_aQuickRes[q].m_H);
				bool IsHovered = Ui()->MouseInside(&QBtn);
				ColorRGBA QBg = IsActive ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.92f) : (IsHovered ? ColorRGBA(0.20f, 0.25f, 0.38f, 0.85f) : ColorRGBA(0.09f, 0.11f, 0.18f, 0.55f));
				QBtn.Draw(QBg, IGraphics::CORNER_ALL, 3.0f);

				TextRender()->TextColor(1.0f, 1.0f, 1.0f, IsActive ? 1.0f : 0.70f);
				Ui()->DoLabel(&QBtn, s_aQuickRes[q].m_pLabel, 8.5f, TEXTALIGN_MC);
				TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

				if(Ui()->DoButtonLogic(&s_aQuickResBtns[q], 0, &QBtn, BUTTONFLAG_LEFT) & 1)
				{
					g_Config.m_WnklAspectRatioCustom = 1;
					g_Config.m_WnklAspectRatioCustomX = s_aQuickRes[q].m_W;
					g_Config.m_WnklAspectRatioCustomY = s_aQuickRes[q].m_H;
					const int CustomX = std::max(g_Config.m_WnklAspectRatioCustomX, 1);
					const int CustomY = std::max(g_Config.m_WnklAspectRatioCustomY, 1);
					g_Config.m_WnklAspectRatio = std::clamp((int)(((int64_t)CustomX * 100 + CustomY / 2) / CustomY), 100, 400);
				}
			}

			// 3. Özel Çözünürlük Girişi (Custom Input Boxes: W x H)
			CUIRect CustomRow;
			CardBody.HSplitTop(24.0f, &CustomRow, &CardBody);
			CardBody.HSplitTop(6.0f, nullptr, &CardBody);

			CUIRect CustomLabel, InputArea;
			CustomRow.VSplitLeft(110.0f, &CustomLabel, &InputArea);
			TextRender()->TextColor(0.80f, 0.78f, 0.88f, 0.90f);
			Ui()->DoLabel(&CustomLabel, "Özel Çözünürlük:", 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			static CLineInputNumber s_CustomAspectXInput;
			static CLineInputNumber s_CustomAspectYInput;
			if(!s_CustomAspectXInput.IsActive() && s_CustomAspectXInput.GetInteger() != g_Config.m_WnklAspectRatioCustomX)
				s_CustomAspectXInput.SetInteger(g_Config.m_WnklAspectRatioCustomX);
			if(!s_CustomAspectYInput.IsActive() && s_CustomAspectYInput.GetInteger() != g_Config.m_WnklAspectRatioCustomY)
				s_CustomAspectYInput.SetInteger(g_Config.m_WnklAspectRatioCustomY);

			CUIRect BoxX, BoxSep, BoxY;
			InputArea.VSplitLeft(70.0f, &BoxX, &InputArea);
			InputArea.VSplitLeft(16.0f, &BoxSep, &BoxY);
			BoxY.VSplitLeft(70.0f, &BoxY, nullptr);

			BoxX.Margin(1.0f, &BoxX);
			BoxY.Margin(1.0f, &BoxY);

			ColorRGBA InputBg(0.08f, 0.07f, 0.11f, 0.90f);
			ColorRGBA BorderCol(0.20f, 0.18f, 0.28f, 0.60f);

			bool ResChanged = false;
			if(Ui()->DoEditBox(&s_CustomAspectXInput, &BoxX, 10.0f, IGraphics::CORNER_ALL, {}, &InputBg, &BorderCol))
			{
				int Val = s_CustomAspectXInput.GetInteger();
				if(Val > 0)
				{
					g_Config.m_WnklAspectRatioCustomX = std::clamp(Val, 1, 100000);
					g_Config.m_WnklAspectRatioCustom = 1;
					ResChanged = true;
				}
			}

			TextRender()->TextColor(0.60f, 0.58f, 0.70f, 0.85f);
			Ui()->DoLabel(&BoxSep, "x", 11.0f, TEXTALIGN_MC);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			if(Ui()->DoEditBox(&s_CustomAspectYInput, &BoxY, 10.0f, IGraphics::CORNER_ALL, {}, &InputBg, &BorderCol))
			{
				int Val = s_CustomAspectYInput.GetInteger();
				if(Val > 0)
				{
					g_Config.m_WnklAspectRatioCustomY = std::clamp(Val, 1, 100000);
					g_Config.m_WnklAspectRatioCustom = 1;
					ResChanged = true;
				}
			}

			if(ResChanged)
			{
				const int CustomX = std::max(g_Config.m_WnklAspectRatioCustomX, 1);
				const int CustomY = std::max(g_Config.m_WnklAspectRatioCustomY, 1);
				g_Config.m_WnklAspectRatio = std::clamp((int)(((int64_t)CustomX * 100 + CustomY / 2) / CustomY), 1, 10000);
			}

			// 4. İnce Ayar Kaydırıcı (Ratio Fine Slider: 1.00 - 2.50)
			CUIRect SliderRow;
			CardBody.HSplitTop(28.0f, &SliderRow, &CardBody);
			CardBody.HSplitTop(6.0f, nullptr, &CardBody);

			CUIRect SLabel, STrack;
			SliderRow.HSplitTop(14.0f, &SLabel, &STrack);

			char aValBuf[128];
			str_format(aValBuf, sizeof(aValBuf), "En/Boy Oranı İnce Ayarı: %d.%02d", g_Config.m_WnklAspectRatio / 100, g_Config.m_WnklAspectRatio % 100);

			TextRender()->TextColor(0.85f, 0.84f, 0.90f, 0.90f);
			Ui()->DoLabel(&SLabel, aValBuf, 9.5f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			STrack.Margin(1.0f, &STrack);
			const float TrackH = 5.0f;
			CUIRect Track(STrack.x, STrack.y + (STrack.h - TrackH) / 2.0f, STrack.w, TrackH);
			Track.Draw(ColorRGBA(0.12f, 0.11f, 0.16f, 0.95f), IGraphics::CORNER_ALL, 2.5f);

			float Range = (250 - 100);
			float Frac = std::clamp((float)(g_Config.m_WnklAspectRatio - 100) / Range, 0.0f, 1.0f);
			CUIRect Fill(Track.x, Track.y, Track.w * Frac, Track.h);
			Fill.Draw(ColorRGBA(0.88f, 0.72f, 0.34f, 1.0f), IGraphics::CORNER_ALL, 2.5f);

			const float KnobSz = 11.0f;
			CUIRect Knob(Track.x + Track.w * Frac - KnobSz / 2.0f, STrack.y + (STrack.h - KnobSz) / 2.0f, KnobSz, KnobSz);
			Knob.Draw(ColorRGBA(0.92f, 0.76f, 0.38f, 1.0f), IGraphics::CORNER_ALL, KnobSz / 2.0f);
			CUIRect KnobIn;
			Knob.Margin(2.0f, &KnobIn);
			KnobIn.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, KnobIn.h / 2.0f);

			if(Ui()->MouseInside(&STrack) && Ui()->MouseButton(0) && Track.w > 0.0f)
			{
				float NewFrac = std::clamp((Ui()->MouseX() - Track.x) / Track.w, 0.0f, 1.0f);
				g_Config.m_WnklAspectRatio = 100 + (int)(NewFrac * Range + 0.5f);
				g_Config.m_WnklAspectRatioCustom = 0;
			}

			// 5. Arayüz ve HUD Koruması Toggle
			CUIRect InterfaceRow;
			CardBody.HSplitTop(22.0f, &InterfaceRow, &CardBody);
			bool ExcludeHover = Ui()->MouseInside(&InterfaceRow);
			if(ExcludeHover)
				InterfaceRow.Draw(ColorRGBA(0.12f, 0.11f, 0.16f, 0.85f), IGraphics::CORNER_ALL, 4.0f);
			else
				InterfaceRow.Draw(ColorRGBA(0.07f, 0.065f, 0.09f, 0.50f), IGraphics::CORNER_ALL, 4.0f);

			CUIRect ExText, ExSwitch;
			InterfaceRow.VSplitRight(36.0f, &ExText, &ExSwitch);
			ExText.VSplitLeft(10.0f, nullptr, &ExText);

			TextRender()->TextColor(0.85f, 0.84f, 0.90f, ExcludeHover ? 1.0f : 0.88f);
			Ui()->DoLabel(&ExText, "Arayüzü ve HUD'ı Koru (Stretchten Etkilenmesin)", 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

			const bool InterfaceExcluded = (g_Config.m_WnklAspectRatioExclude & CWnklClient::ASPECT_RATIO_EXCLUDE_INTERFACE) != 0;
			CUIRect ExTrack(ExSwitch.x + 4.0f, ExSwitch.y + 5.0f, 24.0f, 12.0f);
			ExTrack.Draw(InterfaceExcluded ? ColorRGBA(0.84f, 0.68f, 0.30f, 1.0f) : ColorRGBA(0.14f, 0.17f, 0.26f, 1.0f), IGraphics::CORNER_ALL, 6.0f);
			CUIRect ExKnob(InterfaceExcluded ? ExTrack.x + ExTrack.w - 11.0f : ExTrack.x + 1.0f, ExTrack.y + 1.0f, 10.0f, 10.0f);
			ExKnob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, 5.0f);

			static int s_BtnToggleExcludeInterface;
			if(Ui()->DoButtonLogic(&s_BtnToggleExcludeInterface, 0, &InterfaceRow, BUTTONFLAG_LEFT) & 1)
			{
				g_Config.m_WnklAspectRatioExclude ^= CWnklClient::ASPECT_RATIO_EXCLUDE_INTERFACE;
			}
		}

		DoSectionHeader("Görüntü Modu");
		static CButtonContainer s_BtnFs, s_BtnVsync, s_BtnHighDetail, s_BtnShowFps;
		DoModernToggle(&s_BtnFs, "Tam Ekran (Fullscreen)", &g_Config.m_GfxFullscreen);
		DoModernToggle(&s_BtnVsync, "Dikey Senkronizasyon (V-Sync)", &g_Config.m_GfxVsync);
		DoModernToggle(&s_BtnHighDetail, "Yüksek Detay (High Detail)", &g_Config.m_GfxHighDetail);
		DoModernToggle(&s_BtnShowFps, "FPS Sayacını Göster", &g_Config.m_ClShowfps);

		DoSectionSpace(14.0f);
		DoSectionHeader("Performans & Kare Hızı");
		DoModernSlider("Kare Hızı Sınırı (FPS Limit)", &g_Config.m_GfxRefreshRate, 30, 1000, "%s: %d FPS", true);
		DoModernSlider("İstemci Güncelleme Hızı", &g_Config.m_ClRefreshRate, 10, 1000, "%s: %d Hz", true);
		DoModernSlider("Arayüz Ölçekleme (UI Scale)", &g_Config.m_WnklUiScale, 50, 100, "%s: %d%%", false);
		DoModernSlider("Menü Hassasiyeti (UI Sens)", &g_Config.m_UiMousesens, 50, 500, "%s: %d", false);
	}
	else if(m_SettingsSidebarCategory == 7) // 7: Ses (Sound)
	{
		DoSectionHeader("Ses Seçenekleri");
		static CButtonContainer s_BtnSndEnable, s_BtnSndMusic, s_BtnSndNonactive, s_BtnSndGame, s_BtnSndChat;
		DoModernToggle(&s_BtnSndEnable, "Sesleri Kullan (Enable Audio)", &g_Config.m_SndEnable);
		DoModernToggle(&s_BtnSndMusic, "Arka Plan Müziği Çal", &g_Config.m_SndMusic);
		DoModernToggle(&s_BtnSndNonactive, "Pencere Arka Plandayken Sesi Kapat", &g_Config.m_SndNonactiveMute);
		DoModernToggle(&s_BtnSndGame, "Oyun İçi Efekt Sesleri", &g_Config.m_SndGame);
		DoModernToggle(&s_BtnSndChat, "Sohbet Bildirim Sesleri", &g_Config.m_SndChat);

		DoSectionSpace(14.0f);
		DoSectionHeader("Ses Düzeyleri (Volume)");
		DoModernSlider("Genel Ses (Master Volume)", &g_Config.m_SndVolume, 0, 100, "%s: %d%%", false);
		DoModernSlider("Oyun Efekt Sesi (Game Volume)", &g_Config.m_SndGameVolume, 0, 100, "%s: %d%%", false);
		DoModernSlider("Harita ve Menü Müziği", &g_Config.m_SndBackgroundMusicVolume, 0, 100, "%s: %d%%", false);
	}
	else if(m_SettingsSidebarCategory == 8) // 8: İstemci & Sistem Bilgileri
	{
		DoSectionHeader("Falconia İstemci & Sistem Bilgileri");

		CUIRect InfoCard;
		Content.HSplitTop(32.0f, &InfoCard, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(InfoCard);
		InfoCard.Draw(ColorRGBA(0.085f, 0.105f, 0.170f, 0.90f), IGraphics::CORNER_ALL, 6.0f);
		InfoCard.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.40f));
		InfoCard.Margin(6.0f, &InfoCard);

		char aClientVersion[128];
		str_format(aClientVersion, sizeof(aClientVersion), "İstemci Sürümü: Falconia Client v%s (DDNet %s)", CLIENT_RELEASE_VERSION, GAME_RELEASE_VERSION);
		TextRender()->TextColor(0.96f, 0.84f, 0.50f, 0.98f);
		Ui()->DoLabel(&InfoCard, aClientVersion, 10.5f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		DoSectionSpace(6.0f);
		DoSectionHeader("Özel Arka Plan Sistemi");

		CUIRect InfoRow1, InfoRow2;
		Content.HSplitTop(18.0f, &InfoRow1, &Content);
		Content.HSplitTop(18.0f, &InfoRow2, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(InfoRow1);
		s_SettingsScrollRegion.AddRect(InfoRow2);

		TextRender()->TextColor(0.76f, 0.80f, 0.90f, 0.90f);
		Ui()->DoLabel(&InfoRow1, "Konum: AppData/DDNet/arkaplan", 11.0f, TEXTALIGN_ML);

		char aCurrentBg[128];
		str_format(aCurrentBg, sizeof(aCurrentBg), "Aktif: %s", g_Config.m_WnklBackground[0] ? g_Config.m_WnklBackground : "Varsayılan Falconia Teması");
		TextRender()->TextColor(0.95f, 0.82f, 0.46f, 0.95f);
		Ui()->DoLabel(&InfoRow2, aCurrentBg, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		static CButtonContainer s_BtnOpenBgFolder, s_BtnRefreshBg;
		if(DoModernPillButton(&s_BtnOpenBgFolder, "AppData/DDNet/arkaplan Klasörünü Aç", ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f)))
		{
			GameClient()->m_WnklModClient.m_Background.OpenFolder();
		}
		if(DoModernPillButton(&s_BtnRefreshBg, "Listeyi Yenile (Yeni Eklenenleri Tara)", ColorRGBA(0.20f, 0.25f, 0.38f, 0.95f)))
		{
			GameClient()->m_WnklModClient.m_Background.RefreshList();
		}

		DoSectionSpace(10.0f);
		DoSectionHeader("Yüklü Arka Planlar (Tıkla ve Seç)");

		// List of wallpaper files
		GameClient()->m_WnklModClient.m_Background.AutoRefresh();
		if(GameClient()->m_WnklModClient.m_Background.GetLastError()[0] != '\0')
		{
			CUIRect ErrLabel;
			Content.HSplitTop(20.0f, &ErrLabel, &Content);
			s_SettingsScrollRegion.AddRect(ErrLabel);
			TextRender()->TextColor(1.0f, 0.35f, 0.35f, 0.95f);
			Ui()->DoLabel(&ErrLabel, GameClient()->m_WnklModClient.m_Background.GetLastError(), 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}
		const auto &vFiles = GameClient()->m_WnklModClient.m_Background.GetFiles();
		if(vFiles.empty())
		{
			CUIRect EmptyLabel;
			Content.HSplitTop(28.0f, &EmptyLabel, &Content);
			s_SettingsScrollRegion.AddRect(EmptyLabel);
			TextRender()->TextColor(0.65f, 0.60f, 0.75f, 0.90f);
			Ui()->DoLabel(&EmptyLabel, "Henüz resim bulunamadı. AppData/DDNet/arkaplan içine .png, .jpg veya .webp atın!", 10.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else
		{
			static std::vector<int> s_vBgBtnIds;
			if(s_vBgBtnIds.size() < vFiles.size())
				s_vBgBtnIds.resize(vFiles.size());
			for(size_t fi = 0; fi < vFiles.size(); ++fi)
			{
				bool IsCurrent = (str_comp(g_Config.m_WnklBackground, vFiles[fi].c_str()) == 0);
				char aFileLabel[160];
				str_format(aFileLabel, sizeof(aFileLabel), "%s%s", IsCurrent ? "[Aktif] " : "", vFiles[fi].c_str());

				ColorRGBA BtnCol = IsCurrent ? ColorRGBA(0.76f, 0.60f, 0.25f, 0.95f) : ColorRGBA(0.10f, 0.13f, 0.20f, 0.85f);
				if(DoModernPillButton(&s_vBgBtnIds[fi], aFileLabel, BtnCol))
				{
					if(GameClient()->m_WnklModClient.m_Background.LoadBackground(vFiles[fi].c_str()))
					{
						str_copy(g_Config.m_WnklBackground, vFiles[fi].c_str(), sizeof(g_Config.m_WnklBackground));
						GameClient()->ConfigManager()->Save();
					}
				}
			}
		}

		DoSectionSpace(10.0f);
		static CButtonContainer s_BtnResetBg;
		if(DoModernPillButton(&s_BtnResetBg, "Varsayılan Arka Plana Sıfırla", ColorRGBA(0.22f, 0.27f, 0.40f, 0.92f)))
		{
			g_Config.m_WnklBackground[0] = '\0';
			GameClient()->m_WnklModClient.m_Background.Unload();
			GameClient()->ConfigManager()->Save();
		}
	}
	else if(m_SettingsSidebarCategory == 9) // 9: Kaynaklar (Assets)
	{
		DoSectionHeader("Özel Oyun Varlıkları (Assets)");

		struct SAssetInfo {
			const char *m_pTitle;
			char *m_pTarget;
			size_t m_TargetSize;
		};
		SAssetInfo aAssets[] = {
			{"Varlıklar / Entities", g_Config.m_ClAssetsEntities, sizeof(g_Config.m_ClAssetsEntities)},
			{"Oyun Grafikleri / Game", g_Config.m_ClAssetGame, sizeof(g_Config.m_ClAssetGame)},
			{"İfadeler / Emoticons", g_Config.m_ClAssetEmoticons, sizeof(g_Config.m_ClAssetEmoticons)},
			{"Parçacıklar / Particles", g_Config.m_ClAssetParticles, sizeof(g_Config.m_ClAssetParticles)},
			{"Arayüz / HUD", g_Config.m_ClAssetHud, sizeof(g_Config.m_ClAssetHud)}
		};

		static int s_aResetAssetIds[5];
		for(int i = 0; i < 5; ++i)
		{
			CUIRect Row;
			Content.HSplitTop(28.0f, &Row, &Content);
			Content.HSplitTop(4.0f, nullptr, &Content);
			s_SettingsScrollRegion.AddRect(Row);

			CUIRect AssetTitleRect, ValRect, ResetBtn;
			Row.VSplitLeft(160.0f, &AssetTitleRect, &ValRect);
			ValRect.VSplitRight(65.0f, &ValRect, &ResetBtn);

			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.90f);
			Ui()->DoLabel(&AssetTitleRect, aAssets[i].m_pTitle, 10.5f, TEXTALIGN_ML);

			ValRect.Margin(2.0f, &ValRect);
			ValRect.Draw(ColorRGBA(0.10f, 0.08f, 0.14f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(0.80f, 0.75f, 0.90f, 0.90f);
			Ui()->DoLabel(&ValRect, aAssets[i].m_pTarget[0] ? aAssets[i].m_pTarget : "default", 10.0f, TEXTALIGN_MC);

			ResetBtn.Margin(2.0f, &ResetBtn);
			ResetBtn.Draw(ColorRGBA(0.20f, 0.25f, 0.38f, 0.90f), IGraphics::CORNER_ALL, 4.0f);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
			Ui()->DoLabel(&ResetBtn, "Sıfırla", 10.0f, TEXTALIGN_MC);

			if(Ui()->DoButtonLogic(&s_aResetAssetIds[i], 0, &ResetBtn, BUTTONFLAG_LEFT) & 1)
			{
				str_copy(aAssets[i].m_pTarget, "default", aAssets[i].m_TargetSize);
			}
		}

		DoSectionSpace(14.0f);
		static CButtonContainer s_BtnResetAllAssets;
		if(DoModernPillButton(&s_BtnResetAllAssets, "Tüm Varlıkları Varsayılana Sıfırla", ColorRGBA(0.22f, 0.27f, 0.40f, 0.92f)))
		{
			str_copy(g_Config.m_ClAssetsEntities, "default", sizeof(g_Config.m_ClAssetsEntities));
			str_copy(g_Config.m_ClAssetGame, "default", sizeof(g_Config.m_ClAssetGame));
			str_copy(g_Config.m_ClAssetEmoticons, "default", sizeof(g_Config.m_ClAssetEmoticons));
			str_copy(g_Config.m_ClAssetParticles, "default", sizeof(g_Config.m_ClAssetParticles));
			str_copy(g_Config.m_ClAssetHud, "default", sizeof(g_Config.m_ClAssetHud));
		}
	}
	else if(m_SettingsSidebarCategory == 10) // 10: Profiles (Profiller & Dummy)
	{
		DoSectionHeader("Profil Yönetimi");

		char aProfCount[128];
		str_format(aProfCount, sizeof(aProfCount), "Kayıtlı Profil Sayısı: %d", (int)GameClient()->m_SkinProfiles.m_Profiles.size());
		CUIRect ProfCountRow;
		Content.HSplitTop(18.0f, &ProfCountRow, &Content);
		s_SettingsScrollRegion.AddRect(ProfCountRow);
		TextRender()->TextColor(0.40f, 0.90f, 0.50f, 0.95f);
		Ui()->DoLabel(&ProfCountRow, aProfCount, 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		DoSectionSpace(8.0f);

		static CButtonContainer s_BtnSaveCfg, s_BtnReloadCfg;
		if(DoModernPillButton(&s_BtnSaveCfg, "Mevcut Ayarları Kaydet", ColorRGBA(0.74f, 0.58f, 0.24f, 0.95f)))
		{
			GameClient()->Console()->ExecuteLine("write_config", -1);
		}
		if(DoModernPillButton(&s_BtnReloadCfg, "Ayarları Yeniden Yükle", ColorRGBA(0.20f, 0.25f, 0.38f, 0.95f)))
		{
			GameClient()->Console()->ExecuteLine("exec settings07.cfg", -1);
		}

		DoSectionSpace(14.0f);
		DoSectionHeader("Dummy Oyuncu Yönetimi");
		static CButtonContainer s_BtnDummyEnable, s_BtnDummyCopy, s_BtnDummyHammer;
		DoModernToggle(&s_BtnDummyEnable, "Dummy Oyuncuyu Bağla", &g_Config.m_ClDummy);
		DoModernToggle(&s_BtnDummyCopy, "Dummy Hareketleri Kopyalasın", &g_Config.m_ClDummyCopyMoves);
		DoModernToggle(&s_BtnDummyHammer, "Dummy Hammerfly Modu", &g_Config.m_ClDummyHammer);

		DoSectionSpace(8.0f);
		const auto DummyProfile = g_Config.SlotProfile(1);

		CUIRect DNameLabelRow, DNameInputRow;
		Content.HSplitTop(16.0f, &DNameLabelRow, &Content);
		s_SettingsScrollRegion.AddRect(DNameLabelRow);
		TextRender()->TextColor(0.85f, 0.82f, 0.92f, 0.90f);
		Ui()->DoLabel(&DNameLabelRow, "Dummy İsmi", 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		Content.HSplitTop(28.0f, &DNameInputRow, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		s_SettingsScrollRegion.AddRect(DNameInputRow);

		static CLineInputBuffered<64> s_DummyNameInput;
		const char *pCurDName = s_DummyNameInput.GetString();
		if(!s_DummyNameInput.IsActive() && (!pCurDName || str_comp(pCurDName, DummyProfile.m_pName) != 0))
			s_DummyNameInput.Set(DummyProfile.m_pName);

		ColorRGBA DNameBorder = s_DummyNameInput.IsActive() ? BorderActive : BorderInactive;
		Ui()->DoEditBox(&s_DummyNameInput, &DNameInputRow, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &DNameBorder);
		pCurDName = s_DummyNameInput.GetString();
		if(pCurDName && str_comp(DummyProfile.m_pName, pCurDName) != 0)
		{
			str_copy(DummyProfile.m_pName, pCurDName, DummyProfile.m_NameSize);
			m_NeedSendDummyinfo = true;
		}

		CUIRect DClanLabelRow, DClanInputRow;
		Content.HSplitTop(16.0f, &DClanLabelRow, &Content);
		s_SettingsScrollRegion.AddRect(DClanLabelRow);
		TextRender()->TextColor(0.85f, 0.82f, 0.92f, 0.90f);
		Ui()->DoLabel(&DClanLabelRow, "Dummy Klanı", 11.0f, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		Content.HSplitTop(28.0f, &DClanInputRow, &Content);
		s_SettingsScrollRegion.AddRect(DClanInputRow);

		static CLineInputBuffered<64> s_DummyClanInput;
		const char *pCurDClan = s_DummyClanInput.GetString();
		if(!s_DummyClanInput.IsActive() && (!pCurDClan || str_comp(pCurDClan, DummyProfile.m_pClan) != 0))
			s_DummyClanInput.Set(DummyProfile.m_pClan);

		ColorRGBA DClanBorder = s_DummyClanInput.IsActive() ? BorderActive : BorderInactive;
		Ui()->DoEditBox(&s_DummyClanInput, &DClanInputRow, 11.0f, IGraphics::CORNER_ALL, {}, &DarkInputBg, &DClanBorder);
		pCurDClan = s_DummyClanInput.GetString();
		if(pCurDClan && str_comp(DummyProfile.m_pClan, pCurDClan) != 0)
		{
			str_copy(DummyProfile.m_pClan, pCurDClan, DummyProfile.m_ClanSize);
			m_NeedSendDummyinfo = true;
		}
	}

	s_SettingsScrollRegion.End();
}

void CMenus::RenderLoading(const char *pCaption, const char *pContent, int IncreaseCounter)
{
	const int CurLoadRenderCount = m_LoadingState.m_Current;
	m_LoadingState.m_Current += IncreaseCounter;
	dbg_assert(m_LoadingState.m_Current <= m_LoadingState.m_Total, "Invalid progress for RenderLoading");

	const std::chrono::nanoseconds Now = time_get_nanoseconds();
	if(Now - m_LoadingState.m_LastRender < std::chrono::nanoseconds(1s) / 60l)
		return;

	ms_GuiColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true));
	Ui()->MapScreen();

	m_LoadingState.m_LastRender = Now;

	CUIRect Screen = *Ui()->Screen();
	const float CenterX = Screen.x + Screen.w / 2.0f;
	const float CenterY = Screen.y + Screen.h / 2.0f;
	const float TimeSec = (float)Now.count() / 1e9f;

	Graphics()->BlendNormal();
	Graphics()->TextureClear();

	// 1. Derin Gotik Obsidyen Arka Plan (Deep Obsidian Vampire Background)
	Screen.Draw(ColorRGBA(0.035f, 0.020f, 0.030f, 1.0f), IGraphics::CORNER_NONE, 0.0f);

	// 2. Parıldayan Yıldızlar (Twinkling Stars)
	struct SLoadingStar
	{
		float m_X;
		float m_Y;
		float m_Size;
		float m_Phase;
	};
	static SLoadingStar s_aStars[75];
	static bool s_StarsInit = false;
	if(!s_StarsInit)
	{
		for(int i = 0; i < 75; ++i)
		{
			s_aStars[i].m_X = (float)((i * 137 + 29) % 1000) / 1000.0f;
			s_aStars[i].m_Y = (float)((i * 179 + 61) % 1000) / 1000.0f;
			s_aStars[i].m_Size = 1.0f + (float)((i * 23) % 22) / 10.0f;
			s_aStars[i].m_Phase = (float)((i * 47) % 100) / 10.0f;
		}
		s_StarsInit = true;
	}

	for(int i = 0; i < 75; ++i)
	{
		float SX = Screen.x + s_aStars[i].m_X * Screen.w;
		float SY = Screen.y + s_aStars[i].m_Y * Screen.h;
		float Twinkle = 0.35f + 0.35f * std::sin(TimeSec * 3.2f + s_aStars[i].m_Phase);
		CUIRect StarRect(SX, SY, s_aStars[i].m_Size, s_aStars[i].m_Size);
		ColorRGBA StarCol = (i % 3 == 0)
			? ColorRGBA(0.98f, 0.86f, 0.52f, Twinkle * 0.72f)
			: ColorRGBA(0.88f, 0.93f, 1.0f, Twinkle * 0.70f);
		StarRect.Draw(StarCol, IGraphics::CORNER_ALL, s_aStars[i].m_Size / 2.0f);
	}

	// 3. Parlak Göksel Beyaz-Altın Hilal (Falconia Celestial Crescent Moon - Sağ Üstte)
	const float MoonX = CenterX + Screen.w * 0.285f;
	const float MoonY = CenterY - Screen.h * 0.20f;
	const float MoonR = 26.0f;

	// Hilal etrafındaki yumuşak altın-gümüş parlama aurası
	for(int g = 4; g >= 1; --g)
	{
		float GlowR = MoonR + g * 5.0f;
		CUIRect MoonGlow(MoonX - GlowR, MoonY - GlowR, GlowR * 2.0f, GlowR * 2.0f);
		MoonGlow.Draw(ColorRGBA(0.95f, 0.82f, 0.46f, 0.08f * (5 - g)), IGraphics::CORNER_ALL, GlowR);
	}

	// Hilal dış çemberi (Celestial Ivory-Gold Circle)
	CUIRect MoonOuter(MoonX - MoonR, MoonY - MoonR, MoonR * 2.0f, MoonR * 2.0f);
	MoonOuter.Draw(ColorRGBA(0.98f, 0.92f, 0.74f, 0.96f), IGraphics::CORNER_ALL, MoonR);

	// Hilal kesici daire (Inner Midnight Mask - sağ üste kaydırılmış)
	const float CutR = MoonR * 0.94f;
	const float CutX = MoonX + 8.5f;
	const float CutY = MoonY - 3.5f;
	CUIRect MoonCut(CutX - CutR, CutY - CutR, CutR * 2.0f, CutR * 2.0f);
	MoonCut.Draw(ColorRGBA(0.035f, 0.045f, 0.080f, 1.0f), IGraphics::CORNER_ALL, CutR);

	// 4. Merkez Yuvarlak Falconia Arması (Center Circle Badge)
	const float LogoX = CenterX;
	const float LogoY = CenterY - 58.0f;
	const float LogoRadius = 80.0f;

	// Dışa doğru saçılan Kraliyet Altını & Beyaz Şahin ışınları (Radiant Light Rays)
	const int NumRays = 48;
	for(int r = 0; r < NumRays; ++r)
	{
		float Angle = r * (2.0f * 3.14159f / (float)NumRays);
		float Wave = std::sin(Angle * 4.0f + TimeSec * 5.0f);
		float RayLen = 8.0f + 14.0f * (0.6f + 0.4f * Wave);
		float InnerD = LogoRadius + 1.5f;
		float OuterD = InnerD + RayLen;
		vec2 P2 = vec2(LogoX + std::cos(Angle) * OuterD, LogoY + std::sin(Angle) * OuterD);

		CUIRect RayDot(P2.x - 1.5f, P2.y - 1.5f, 3.0f, 3.0f);
		ColorRGBA RayCol = (r % 2 == 0) ? ColorRGBA(0.96f, 0.82f, 0.44f, 0.88f) : ColorRGBA(0.88f, 0.93f, 1.0f, 0.85f);
		RayDot.Draw(RayCol, IGraphics::CORNER_ALL, 1.5f);
	}

	// Yumuşak Altın/Gümüş Parlama Halkaları (Celestial Halos)
	for(int g = 5; g >= 1; --g)
	{
		float Spread = g * 6.5f;
		CUIRect GlowRect(LogoX - LogoRadius - Spread, LogoY - LogoRadius - Spread,
			(LogoRadius + Spread) * 2.0f, (LogoRadius + Spread) * 2.0f);
		float Alpha = 0.11f * (1.0f - (g - 1) * 0.17f);
		ColorRGBA HaloCol = (g <= 2) ? ColorRGBA(0.95f, 0.80f, 0.42f, Alpha) : ColorRGBA(0.82f, 0.89f, 1.0f, Alpha * 0.85f);
		GlowRect.Draw(HaloCol, IGraphics::CORNER_ALL, GlowRect.w / 2.0f);
	}

	// Dıştaki Parlak Kraliyet Altını Çember (Outer Royal Gold Border)
	CUIRect WhiteRing(LogoX - LogoRadius, LogoY - LogoRadius, LogoRadius * 2.0f, LogoRadius * 2.0f);
	WhiteRing.Draw(ColorRGBA(0.94f, 0.78f, 0.40f, 1.0f), IGraphics::CORNER_ALL, LogoRadius);

	// Koyu Halka (Dark Rim - Midnight Obsidian)
	const float DarkRimRad = LogoRadius - 3.5f;
	CUIRect DarkRim(LogoX - DarkRimRad, LogoY - DarkRimRad, DarkRimRad * 2.0f, DarkRimRad * 2.0f);
	DarkRim.Draw(ColorRGBA(0.042f, 0.052f, 0.092f, 1.0f), IGraphics::CORNER_ALL, DarkRimRad);

	// Zırhlı Safir İç Disk (Armored Celestial Sapphire Inner Circle)
	const float InnerRad = DarkRimRad - 3.5f;
	CUIRect InnerCircle(LogoX - InnerRad, LogoY - InnerRad, InnerRad * 2.0f, InnerRad * 2.0f);
	InnerCircle.Draw(ColorRGBA(0.085f, 0.110f, 0.185f, 1.0f), IGraphics::CORNER_ALL, InnerRad);

	// İç diskteki ince altın geometrik şahin kanat çizgileri
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(ColorRGBA(0.96f, 0.82f, 0.44f, 0.20f));
	IGraphics::CFreeformItem PolyLine1(
		LogoX - InnerRad * 0.55f, LogoY + InnerRad * 0.20f,
		LogoX, LogoY - InnerRad * 0.70f,
		LogoX - InnerRad * 0.53f, LogoY + InnerRad * 0.22f,
		LogoX + 2.0f, LogoY - InnerRad * 0.68f
	);
	Graphics()->QuadsDrawFreeform(&PolyLine1, 1);
	IGraphics::CFreeformItem PolyLine2(
		LogoX, LogoY - InnerRad * 0.70f,
		LogoX + InnerRad * 0.60f, LogoY + InnerRad * 0.15f,
		LogoX + 2.0f, LogoY - InnerRad * 0.68f,
		LogoX + InnerRad * 0.58f, LogoY + InnerRad * 0.17f
	);
	Graphics()->QuadsDrawFreeform(&PolyLine2, 1);
	Graphics()->QuadsEnd();

	// Falconia White Hawk Shield Crest
	if(!m_WnklLoadingLogo.IsValid() || m_WnklLoadingLogo.IsNullTexture())
	{
		m_WnklLoadingLogo = FalconiaLoadCrestTexture(Graphics());
	}

	if(m_WnklLoadingLogo.IsValid() && !m_WnklLoadingLogo.IsNullTexture())
	{
		Graphics()->TextureSet(m_WnklLoadingLogo);
		Graphics()->BlendNormal();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		const float ImgSize = InnerRad * 1.44f;
		IGraphics::CQuadItem Quad(LogoX - ImgSize / 2.0f, LogoY - ImgSize / 2.0f, ImgSize, ImgSize);
		Graphics()->QuadsDrawTL(&Quad, 1);
		Graphics()->QuadsEnd();
	}

	// 5. FALCONIA Başlığı
	CUIRect TitleRect(CenterX - 250.0f, LogoY + LogoRadius + 26.0f, 500.0f, 38.0f);
	TextRender()->TextColor(ColorRGBA(0.98f, 0.96f, 0.90f, 1.0f));
	Ui()->DoLabel(&TitleRect, "FALCONIA", 32.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 6. Alt Başlık / Durum Metni (Subtitle)
	const char *pStatus = "Kaynaklar yükleniyor...";
	if(pContent && str_find(pContent, "Initializing components"))
		pStatus = "Bileşenler yükleniyor...";
	else if(pContent && str_find(pContent, "Initializing assets"))
		pStatus = "Kaynaklar yükleniyor...";
	else if(pContent && str_find(pContent, "skin"))
		pStatus = "Görünümler yükleniyor...";
	else if(pContent && str_find(pContent, "sound"))
		pStatus = "Ses dosyaları yükleniyor...";
	else if(pContent && pContent[0] != '\0')
		pStatus = pContent;

	CUIRect SubtitleRect(CenterX - 300.0f, TitleRect.y + TitleRect.h + 4.0f, 600.0f, 22.0f);
	TextRender()->TextColor(ColorRGBA(0.76f, 0.82f, 0.92f, 0.95f));
	Ui()->DoLabel(&SubtitleRect, pStatus, 15.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 7. İlerleme Çubuğu ve Yüzde Oranı (Progress Bar & Percentage)
	float Progress = (m_LoadingState.m_Total > 0) ? (CurLoadRenderCount / (float)m_LoadingState.m_Total) : 0.05f;
	Progress = std::clamp(Progress, 0.05f, 1.0f);

	const float BarW = 340.0f;
	const float BarH = 7.0f;
	const float BarX = CenterX - BarW / 2.0f;
	const float BarY = SubtitleRect.y + SubtitleRect.h + 24.0f;

	// Sağ üstte yüzen Yüzde Metni ("82%")
	CUIRect PercentRect(BarX + BarW - 80.0f, BarY - 18.0f, 80.0f, 16.0f);
	char aPercent[16];
	str_format(aPercent, sizeof(aPercent), "%d%%", (int)(Progress * 100.0f + 0.5f));
	TextRender()->TextColor(ColorRGBA(0.96f, 0.86f, 0.56f, 0.95f));
	Ui()->DoLabel(&PercentRect, aPercent, 12.0f, TEXTALIGN_MR);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// Arka Plan Çubuğu (Track)
	CUIRect TrackRect(BarX, BarY, BarW, BarH);
	TrackRect.Draw(ColorRGBA(0.055f, 0.068f, 0.115f, 0.92f), IGraphics::CORNER_ALL, 3.5f);
	CUIRect TrackBorder(BarX - 0.5f, BarY - 0.5f, BarW + 1.0f, BarH + 1.0f);
	TrackBorder.Draw(ColorRGBA(0.68f, 0.54f, 0.24f, 0.45f), IGraphics::CORNER_ALL, 4.0f);

	// Dolu Kısım (Kraliyet Altını -> Parlak Şahin Fildişi Altın Geçişli Dolgu)
	const float FillW = std::max(7.0f, BarW * Progress);
	if(FillW > 0.0f)
	{
		// Yumuşak parlama efekti (Glow underneath fill)
		CUIRect GlowFill(BarX - 2.0f, BarY - 2.0f, FillW + 4.0f, BarH + 4.0f);
		GlowFill.Draw(ColorRGBA(0.94f, 0.78f, 0.40f, 0.32f), IGraphics::CORNER_ALL, 5.0f);

		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor4(
			ColorRGBA(0.74f, 0.58f, 0.24f, 1.0f), // Sol üst - Burnished Royal Gold
			ColorRGBA(1.0f, 0.90f, 0.58f, 1.0f),  // Sağ üst - Luminous Hawk Gold
			ColorRGBA(0.74f, 0.58f, 0.24f, 1.0f), // Sol alt
			ColorRGBA(1.0f, 0.90f, 0.58f, 1.0f)   // Sağ alt
		);
		IGraphics::CFreeformItem FillQuad(
			BarX, BarY,
			BarX + FillW, BarY,
			BarX, BarY + BarH,
			BarX + FillW, BarY + BarH
		);
		Graphics()->QuadsDrawFreeform(&FillQuad, 1);
		Graphics()->QuadsEnd();

		// Yuvarlatılmış uçlar (Caps)
		CUIRect LeftCap(BarX, BarY, 7.0f, BarH);
		LeftCap.Draw(ColorRGBA(0.74f, 0.58f, 0.24f, 1.0f), IGraphics::CORNER_L, 3.5f);
		CUIRect RightCap(BarX + FillW - 7.0f, BarY, 7.0f, BarH);
		RightCap.Draw(ColorRGBA(1.0f, 0.90f, 0.58f, 1.0f), IGraphics::CORNER_R, 3.5f);
	}

	// 8. En Alttaki Sürüm Metni (Footer: "Falconia Client v3.12.0")
	CUIRect FooterRect(CenterX - 200.0f, Screen.y + Screen.h - 22.0f, 400.0f, 16.0f);
	TextRender()->TextColor(ColorRGBA(0.62f, 0.68f, 0.78f, 0.80f));
	Ui()->DoLabel(&FooterRect, "Falconia Client v" CLIENT_RELEASE_VERSION, 11.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	Client()->UpdateAndSwap();
}

void CMenus::FinishLoading()
{
	m_LoadingState.m_Current = 0;
	m_LoadingState.m_Total = 0;
}

void CMenus::RenderNews(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_NEWS);

	g_Config.m_UiUnreadNews = false;

	MainView.Draw(ms_ColorTabbarActive, IGraphics::CORNER_B, 10.0f);
	CUIRect TopBorder;
	MainView.HSplitTop(1.0f, &TopBorder, nullptr);
	TopBorder.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.55f), IGraphics::CORNER_NONE, 0.0f);

	MainView.HSplitTop(10.0f, nullptr, &MainView);
	MainView.VSplitLeft(15.0f, nullptr, &MainView);

	CUIRect Label;

	const char *pStr = Client()->News();
	char aLine[256];
	while((pStr = str_next_token(pStr, "\n", aLine, sizeof(aLine))))
	{
		const int Len = str_length(aLine);
		if(Len > 0 && aLine[0] == '|' && aLine[Len - 1] == '|')
		{
			MainView.HSplitTop(30.0f, &Label, &MainView);
			aLine[Len - 1] = '\0';
			Ui()->DoLabel(&Label, aLine + 1, 20.0f, TEXTALIGN_ML);
		}
		else
		{
			MainView.HSplitTop(20.0f, &Label, &MainView);
			Ui()->DoLabel(&Label, aLine, 15.f, TEXTALIGN_ML);
		}
	}
}

void CMenus::OnInterfacesInit(CGameClient *pClient)
{
	CComponentInterfaces::OnInterfacesInit(pClient);
	m_MenusIngameTouchControls.OnInterfacesInit(pClient);
	m_MenusSettingsControls.OnInterfacesInit(pClient);
	m_MenusStart.OnInterfacesInit(pClient);
	m_CommunityIcons.OnInterfacesInit(pClient);
}

void CMenus::OnInit()
{
	m_ClientStartTime = time_get();

	if(g_Config.m_ClShowWelcome)
	{
		m_Popup = POPUP_LANGUAGE;
		m_CreateDefaultFavoriteCommunities = true;
	}

	if(g_Config.m_UiPage >= PAGE_FAVORITE_COMMUNITY_1 && g_Config.m_UiPage <= PAGE_FAVORITE_COMMUNITY_5 &&
		(size_t)(g_Config.m_UiPage - PAGE_FAVORITE_COMMUNITY_1) >= ServerBrowser()->FavoriteCommunities().size())
	{
		// Reset page to internet when there is no favorite community for this page.
		g_Config.m_UiPage = PAGE_INTERNET;
	}

	if(g_Config.m_ClSkipStartMenu)
	{
		m_ShowStart = false;
	}
	m_MenuPage = g_Config.m_UiPage;

	m_RefreshButton.Init(Ui(), -1);
	m_ConnectButton.Init(Ui(), -1);

	Console()->Chain("add_favorite", ConchainFavoritesUpdate, this);
	Console()->Chain("remove_favorite", ConchainFavoritesUpdate, this);
	Console()->Chain("add_friend", ConchainFriendlistUpdate, this);
	Console()->Chain("remove_friend", ConchainFriendlistUpdate, this);

	Console()->Chain("add_excluded_community", ConchainCommunitiesUpdate, this);
	Console()->Chain("remove_excluded_community", ConchainCommunitiesUpdate, this);
	Console()->Chain("add_excluded_country", ConchainCommunitiesUpdate, this);
	Console()->Chain("remove_excluded_country", ConchainCommunitiesUpdate, this);
	Console()->Chain("add_excluded_type", ConchainCommunitiesUpdate, this);
	Console()->Chain("remove_excluded_type", ConchainCommunitiesUpdate, this);

	Console()->Chain("ui_page", ConchainUiPageUpdate, this);

	Console()->Chain("snd_enable", ConchainUpdateMusicState, this);
	Console()->Chain("snd_enable_music", ConchainUpdateMusicState, this);
	Console()->Chain("cl_background_entities", ConchainBackgroundEntities, this);

	Console()->Chain("cl_assets_entities", ConchainAssetsEntities, this);
	Console()->Chain("cl_asset_game", ConchainAssetGame, this);
	Console()->Chain("cl_asset_emoticons", ConchainAssetEmoticons, this);
	Console()->Chain("cl_asset_particles", ConchainAssetParticles, this);
	Console()->Chain("cl_asset_hud", ConchainAssetHud, this);
	Console()->Chain("cl_asset_extras", ConchainAssetExtras, this);
	Console()->Chain("cl_asset_audio", ConchainAssetAudio, this);
	Console()->Chain("cl_asset_arrows", ConchainAssetArrows, this);
	Console()->Chain("cl_asset_cursor", ConchainAssetCursor, this);

	Console()->Chain("demo_play", ConchainDemoPlay, this);
	Console()->Chain("demo_speed", ConchainDemoSpeed, this);

	m_TextureBlob = Graphics()->LoadTexture("blob.png", IStorage::TYPE_ALL);
	m_WnklLoadingLogo = FalconiaLoadCrestTexture(Graphics());

	// setup load amount
	m_LoadingState.m_Current = 0;
	m_LoadingState.m_Total = g_pData->m_NumImages + GameClient()->ComponentCount();
	if(!g_Config.m_ClThreadsoundloading)
		m_LoadingState.m_Total += g_pData->m_NumSounds;

	m_IsInit = true;

	// load menu images
	UnloadMenuImages();
	Storage()->ListDirectory(IStorage::TYPE_ALL, "menuimages", MenuImageScan, this);

	m_CommunityIcons.Load();

	// Quad for the direction arrows above the player
	m_DirectionQuadContainerIndex = Graphics()->CreateQuadContainer(false);
	Graphics()->QuadContainerAddSprite(m_DirectionQuadContainerIndex, 0.f, 0.f, 22.f);
	Graphics()->QuadContainerUpload(m_DirectionQuadContainerIndex);
}

void CMenus::ConchainBackgroundEntities(IConsole::IResult *pResult, void *pUserData, IConsole::FCommandCallback pfnCallback, void *pCallbackUserData)
{
	pfnCallback(pResult, pCallbackUserData);
	if(pResult->NumArguments())
	{
		CMenus *pSelf = (CMenus *)pUserData;
		if(str_comp(g_Config.m_ClBackgroundEntities, pSelf->GameClient()->m_Background.MapName()) != 0)
			pSelf->GameClient()->m_Background.LoadBackground();
	}
}

void CMenus::ConchainUpdateMusicState(IConsole::IResult *pResult, void *pUserData, IConsole::FCommandCallback pfnCallback, void *pCallbackUserData)
{
	pfnCallback(pResult, pCallbackUserData);
	auto *pSelf = (CMenus *)pUserData;
	if(pResult->NumArguments())
		pSelf->UpdateMusicState();
}

void CMenus::UpdateMusicState()
{
	const bool ShouldPlay = Client()->State() == IClient::STATE_OFFLINE && g_Config.m_SndEnable && g_Config.m_SndMusic;
	if(ShouldPlay && !GameClient()->m_Sounds.IsPlaying(SOUND_MENU))
		GameClient()->m_Sounds.Enqueue(CSounds::CHN_MUSIC, SOUND_MENU);
	else if(!ShouldPlay && GameClient()->m_Sounds.IsPlaying(SOUND_MENU))
		GameClient()->m_Sounds.Stop(SOUND_MENU);
}

void CMenus::PopupMessage(const char *pTitle, const char *pMessage, const char *pButtonLabel, int NextPopup, FPopupButtonCallback pfnButtonCallback)
{
	// reset active item
	Ui()->SetActiveItem(nullptr);

	str_copy(m_aPopupTitle, pTitle);
	str_copy(m_aPopupMessage, pMessage);
	str_copy(m_aPopupButtons[BUTTON_CONFIRM].m_aLabel, pButtonLabel);
	m_aPopupButtons[BUTTON_CONFIRM].m_NextPopup = NextPopup;
	m_aPopupButtons[BUTTON_CONFIRM].m_pfnCallback = pfnButtonCallback;
	m_Popup = POPUP_MESSAGE;
}

void CMenus::PopupConfirm(const char *pTitle, const char *pMessage, const char *pConfirmButtonLabel, const char *pCancelButtonLabel,
	FPopupButtonCallback pfnConfirmButtonCallback, int ConfirmNextPopup, FPopupButtonCallback pfnCancelButtonCallback, int CancelNextPopup)
{
	// reset active item
	Ui()->SetActiveItem(nullptr);

	str_copy(m_aPopupTitle, pTitle);
	str_copy(m_aPopupMessage, pMessage);
	str_copy(m_aPopupButtons[BUTTON_CONFIRM].m_aLabel, pConfirmButtonLabel);
	m_aPopupButtons[BUTTON_CONFIRM].m_NextPopup = ConfirmNextPopup;
	m_aPopupButtons[BUTTON_CONFIRM].m_pfnCallback = pfnConfirmButtonCallback;
	str_copy(m_aPopupButtons[BUTTON_CANCEL].m_aLabel, pCancelButtonLabel);
	m_aPopupButtons[BUTTON_CANCEL].m_NextPopup = CancelNextPopup;
	m_aPopupButtons[BUTTON_CANCEL].m_pfnCallback = pfnCancelButtonCallback;
	m_Popup = POPUP_CONFIRM;
}

void CMenus::PopupWarning(const char *pTopic, const char *pBody, const char *pButton, std::chrono::nanoseconds Duration)
{
	// no multiline support for console
	std::string BodyStr = pBody;
	std::replace(BodyStr.begin(), BodyStr.end(), '\n', ' ');
	log_warn("client", "%s: %s", pTopic, BodyStr.c_str());

	Ui()->SetActiveItem(nullptr);

	str_copy(m_aMessageTopic, pTopic);
	str_copy(m_aMessageBody, pBody);
	str_copy(m_aMessageButton, pButton);
	m_Popup = POPUP_WARNING;
	SetActive(true);

	m_PopupWarningDuration = Duration;
	m_PopupWarningLastTime = time_get_nanoseconds();
}

bool CMenus::CanDisplayWarning() const
{
	return m_Popup == POPUP_NONE;
}

void CMenus::Render()
{
	Ui()->MapScreen();
	Ui()->SetMouseSlow(false);

	static int s_Frame = 0;
	if(s_Frame == 0)
	{
		RefreshBrowserTab(true);
		s_Frame++;
	}
	else if(s_Frame == 1)
	{
		UpdateMusicState();
		s_Frame++;
	}
	else
	{
		m_CommunityIcons.Update();
	}

	// Initially add DDNet as favorite community and select its tab.
	// This must be delayed until the DDNet info is available.
	if(m_CreateDefaultFavoriteCommunities &&
		ServerBrowser()->DDNetInfoAvailable())
	{
		m_CreateDefaultFavoriteCommunities = false;
		if(ServerBrowser()->Community(IServerBrowser::COMMUNITY_DDNET) != nullptr)
		{
			ServerBrowser()->FavoriteCommunitiesFilter().Clear();
			ServerBrowser()->FavoriteCommunitiesFilter().Add(IServerBrowser::COMMUNITY_DDNET);
			SetMenuPage(PAGE_FAVORITE_COMMUNITY_1);
			ServerBrowser()->Refresh(IServerBrowser::TYPE_FAVORITE_COMMUNITY_1);
		}
	}
	if(m_JoinTutorial.m_Queued && m_Popup == POPUP_NONE)
	{
		const char *pAddr = ServerBrowser()->GetTutorialServer();
		if(pAddr)
		{
			Client()->Connect(pAddr);
		}
		else
		{
			m_Popup = POPUP_JOIN_TUTORIAL;
		}
		m_JoinTutorial.m_Queued = false;
	}

	// Determine the client state once before rendering because it can change
	// while rendering which causes frames with broken user interface.
	const IClient::EClientState ClientState = Client()->State();

	if(ClientState == IClient::STATE_ONLINE || ClientState == IClient::STATE_DEMOPLAYBACK)
	{
		ms_ColorTabbarInactive = ms_ColorTabbarInactiveIngame;
		ms_ColorTabbarActive = ms_ColorTabbarActiveIngame;
		ms_ColorTabbarHover = ms_ColorTabbarHoverIngame;
	}
	else
	{
		if(!GameClient()->m_WnklModClient.m_Background.Render(Ui()->Screen()->w, Ui()->Screen()->h))
		{
			if(!GameClient()->m_MenuBackground.Render())
			{
				RenderBackground();
			}
		}
		ms_ColorTabbarInactive = ms_ColorTabbarInactiveOutgame;
		ms_ColorTabbarActive = ms_ColorTabbarActiveOutgame;
		ms_ColorTabbarHover = ms_ColorTabbarHoverOutgame;
	}

	CUIRect Screen = *Ui()->Screen();
	if(Client()->State() != IClient::STATE_DEMOPLAYBACK || m_Popup != POPUP_NONE)
	{
		Screen.Margin(10.0f, &Screen);
	}

	if(IsFirstRunSetupActive() && m_Popup == POPUP_NONE && (ClientState == IClient::STATE_OFFLINE || ClientState == IClient::STATE_ONLINE))
	{
		m_ShowStart = false;
		if(ClientState == IClient::STATE_OFFLINE && m_MenuPage != PAGE_SETTINGS)
			SetMenuPage(PAGE_SETTINGS);
		else if(ClientState == IClient::STATE_ONLINE && m_GamePage != PAGE_SETTINGS)
			m_GamePage = PAGE_SETTINGS;
		UpdateFirstRunSetupRouting();
	}

	switch(ClientState)
	{
	case IClient::STATE_QUITTING:
	case IClient::STATE_RESTARTING:
		// Render nothing except menu background. This should not happen for more than one frame.
		return;

	case IClient::STATE_CONNECTING:
		RenderPopupConnecting(Screen);
		break;

	case IClient::STATE_LOADING:
		RenderPopupLoading(Screen);
		break;

	case IClient::STATE_OFFLINE:
		if(m_Popup != POPUP_NONE)
		{
			if(m_Popup == POPUP_QUIT && m_ShowStart)
			{
				CUIRect FullScreen = *Ui()->Screen();
				CUIRect TopBar, MainArea;
				FullScreen.HSplitTop(36.0f, &TopBar, &MainArea);
				m_MenusStart.RenderStartMenu(MainArea);
			}
			RenderPopupFullscreen(Screen);
		}
		else
		{
			CUIRect FullScreen = *Ui()->Screen();
			CUIRect TopBar, MainArea;
			FullScreen.HSplitTop(36.0f, &TopBar, &MainArea);

			if(m_ShowStart)
			{
				m_MenusStart.RenderStartMenu(MainArea);
			}
			else
			{
				MainArea.Margin(10.0f, &MainArea);
				CUIRect TabBar, MainView;
				MainArea.HSplitTop(24.0f, &TabBar, &MainView);
				CUIRect AnimatedMainView;
				BeginPageTransition(m_MainPageTransition, m_MenuPage, MainView, AnimatedMainView);

				if(m_MenuPage == PAGE_NEWS)
				{
					RenderNews(AnimatedMainView);
				}
				else if(m_MenuPage >= PAGE_INTERNET && m_MenuPage <= PAGE_FAVORITE_COMMUNITY_5)
				{
					RenderServerbrowser(AnimatedMainView);
				}
				else if(m_MenuPage == PAGE_DEMOS)
				{
					RenderDemoBrowser(AnimatedMainView);
				}
				else if(m_MenuPage == PAGE_SETTINGS)
				{
					RenderSettings(AnimatedMainView);
				}
				else
				{
					dbg_assert_failed("Invalid m_MenuPage: %d", m_MenuPage);
				}
				EndPageTransition();

				RenderMenubar(TabBar, ClientState);
			}

			RenderWnklSettingsDrawer(FullScreen);

			RenderWnklTopBar(TopBar);
		}
		break;

	case IClient::STATE_ONLINE:
		if(m_Popup != POPUP_NONE)
		{
			RenderPopupFullscreen(Screen);
		}
		else
		{
			CUIRect TabBar, MainView;
			Screen.HSplitTop(24.0f, &TabBar, &MainView);
			CUIRect AnimatedMainView;
			BeginPageTransition(m_MainPageTransition, 100 + m_GamePage, MainView, AnimatedMainView);

			if(m_GamePage == PAGE_GAME)
			{
				RenderGame(AnimatedMainView);
				RenderIngameHint();
			}
			else if(m_GamePage == PAGE_PLAYERS)
			{
				RenderPlayers(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_SERVER_INFO)
			{
				RenderServerInfo(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_NETWORK)
			{
				RenderInGameNetwork(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_GHOST)
			{
				RenderGhost(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_CALLVOTE)
			{
				RenderServerControl(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_DEMOS)
			{
				RenderDemoBrowser(AnimatedMainView);
			}
			else if(m_GamePage == PAGE_SETTINGS)
			{
				RenderSettings(AnimatedMainView);
			}
			else
			{
				dbg_assert_failed("Invalid m_GamePage: %d", m_GamePage);
			}
			EndPageTransition();

			RenderMenubar(TabBar, ClientState);
		}
		break;

	case IClient::STATE_DEMOPLAYBACK:
		if(m_Popup != POPUP_NONE)
		{
			RenderPopupFullscreen(Screen);
		}
		else
		{
			RenderDemoPlayer(Screen);
		}
		break;
	}

	Ui()->RenderPopupMenus();

	// Prevent UI elements from being hovered while a key reader is active
	if(GameClient()->m_KeyBinder.IsActive())
	{
		Ui()->SetHotItem(nullptr);
	}

	// Handle this escape hotkey after popup menus
	if(!m_ShowStart && ClientState == IClient::STATE_OFFLINE && Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
	{
		m_ShowStart = true;
	}
}

void CMenus::RenderPopupQuit(CUIRect Screen)
{
	const float CenterX = Screen.x + Screen.w / 2.0f;
	const float CenterY = Screen.y + Screen.h / 2.0f;
	const float FrameTime = Client()->RenderFrameTime();

	// 1. Arka planı hafif karart (Dim background overlay)
	Screen.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.52f), 0, 0.0f);

	// 2. Merkezi Kart (Centered Modal Card)
	const float CardW = 390.0f;
	const float CardH = 345.0f;
	const float CardX = CenterX - CardW / 2.0f;
	const float CardY = CenterY - CardH / 2.0f - 18.0f;
	CUIRect CardRect(CardX, CardY, CardW, CardH);

	// Yumuşak kart gölgeleri (Multi-layer soft drop shadow)
	for(int s = 3; s >= 1; --s)
	{
		float Spread = s * 3.5f;
		CUIRect ShadowRect(CardX - Spread, CardY - Spread + s * 1.5f, CardW + Spread * 2.0f, CardH + Spread * 2.0f);
		ShadowRect.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.12f * (4 - s)), IGraphics::CORNER_ALL, 18.0f + Spread);
	}

	// Kart dış çerçeve parıltısı (Royal Falconia Gold border outline)
	CUIRect CardOutline(CardX - 1.0f, CardY - 1.0f, CardW + 2.0f, CardH + 2.0f);
	CardOutline.Draw(ColorRGBA(0.86f, 0.70f, 0.34f, 0.50f), IGraphics::CORNER_ALL, 19.0f);

	// Kart gövdesi (Falconia Midnight Obsidian)
	CardRect.Draw(ColorRGBA(0.050f, 0.062f, 0.105f, 0.98f), IGraphics::CORNER_ALL, 18.0f);

	// 3. Üst Falconia Beyaz Şahin Rozeti (Circular Crest Badge at Top)
	const float BadgeCenterX = CenterX;
	const float BadgeCenterY = CardY + 70.0f;
	const float BadgeRadius = 40.0f;

	// Dış göksel altın-gümüş hare katmanları (Soft outer Falconia celestial glow)
	for(int g = 4; g >= 1; --g)
	{
		float Spread = g * 4.0f;
		CUIRect GlowRect(BadgeCenterX - BadgeRadius - Spread, BadgeCenterY - BadgeRadius - Spread,
			(BadgeRadius + Spread) * 2.0f, (BadgeRadius + Spread) * 2.0f);
		ColorRGBA GlowCol = (g <= 2)
			? ColorRGBA(0.95f, 0.80f, 0.42f, 0.08f * (5 - g))
			: ColorRGBA(0.84f, 0.90f, 1.0f, 0.07f * (5 - g));
		GlowRect.Draw(GlowCol, IGraphics::CORNER_ALL, BadgeRadius + Spread);
	}

	// Göksel yıldız patlaması altın-gümüş ışınları (Radiating Falconia celestial rays)
	Graphics()->TextureClear();
	Graphics()->LinesBegin();
	const int NumRays = 72;
	for(int i = 0; i < NumRays; ++i)
	{
		float Angle = i * (2.0f * pi / NumRays);
		float Noise = 0.5f + 0.5f * std::sin(i * 5.7f);
		float RayLen = ((i % 2 == 0) ? 13.0f : 6.0f) + 8.0f * Noise;
		float RayInner = BadgeRadius + 1.0f;
		float RayOuter = BadgeRadius + RayLen;
		float Alpha = (i % 2 == 0) ? 0.90f : 0.45f;
		Graphics()->SetColor((i % 2 == 0) ? ColorRGBA(0.96f, 0.82f, 0.44f, Alpha) : ColorRGBA(0.86f, 0.92f, 1.0f, Alpha));
		IGraphics::CLineItem Line(
			BadgeCenterX + std::cos(Angle) * RayInner,
			BadgeCenterY + std::sin(Angle) * RayInner,
			BadgeCenterX + std::cos(Angle) * RayOuter,
			BadgeCenterY + std::sin(Angle) * RayOuter
		);
		Graphics()->LinesDraw(&Line, 1);
	}
	Graphics()->LinesEnd();

	// Dış kraliyet altını çember
	CUIRect RingOuter(BadgeCenterX - BadgeRadius, BadgeCenterY - BadgeRadius, BadgeRadius * 2.0f, BadgeRadius * 2.0f);
	RingOuter.Draw(ColorRGBA(0.94f, 0.78f, 0.40f, 1.0f), IGraphics::CORNER_ALL, BadgeRadius);

	// İç koyu disk (Midnight Sapphire)
	const float InnerBadgeR = BadgeRadius - 3.0f;
	CUIRect RingInner(BadgeCenterX - InnerBadgeR, BadgeCenterY - InnerBadgeR, InnerBadgeR * 2.0f, InnerBadgeR * 2.0f);
	RingInner.Draw(ColorRGBA(0.055f, 0.068f, 0.115f, 1.0f), IGraphics::CORNER_ALL, InnerBadgeR);

	// Falconia White Hawk Shield Crest
	if(!m_WnklLoadingLogo.IsValid() || m_WnklLoadingLogo.IsNullTexture())
	{
		m_WnklLoadingLogo = FalconiaLoadCrestTexture(Graphics());
	}
	if(m_WnklLoadingLogo.IsValid() && !m_WnklLoadingLogo.IsNullTexture())
	{
		Graphics()->TextureSet(m_WnklLoadingLogo);
		Graphics()->BlendNormal();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));
		const float ImgSize = 54.0f;
		IGraphics::CQuadItem Quad(BadgeCenterX - ImgSize / 2.0f, BadgeCenterY - ImgSize / 2.0f, ImgSize, ImgSize);
		Graphics()->QuadsDrawTL(&Quad, 1);
		Graphics()->QuadsEnd();
	}

	// 4. Başlık ve Alt Başlık (Typography)
	// Başlık
	CUIRect TitleRect(CardX + 10.0f, CardY + 148.0f, CardW - 20.0f, 22.0f);
	TextRender()->TextColor(ColorRGBA(0.98f, 0.96f, 0.90f, 1.0f));
	Ui()->DoLabel(&TitleRect, "Falconia'dan çıkmak istediğinden emin misin?", 14.5f, TEXTALIGN_MC);

	// Alt Başlık
	CUIRect SubtitleRect(CardX + 10.0f, CardY + 175.0f, CardW - 20.0f, 18.0f);
	if(GameClient()->Editor()->HasUnsavedData())
	{
		TextRender()->TextColor(ColorRGBA(1.0f, 0.55f, 0.38f, 1.0f));
		Ui()->DoLabel(&SubtitleRect, "Editörde kaydedilmemiş haritanız var!", 11.5f, TEXTALIGN_MC);
	}
	else
	{
		TextRender()->TextColor(ColorRGBA(0.74f, 0.80f, 0.90f, 1.0f));
		Ui()->DoLabel(&SubtitleRect, "Geri dönmek için son şans", 11.5f, TEXTALIGN_MC);
	}
	TextRender()->TextColor(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f));

	// 5. Şık Paralelkenar / Eğimli Düğmeler (Slanted Action Buttons)
	auto RenderExitButton = [&](CButtonContainer *pBtn, const char *pText, float Y, ColorRGBA BaseColor, bool IsQuit) -> bool
	{
		const float BtnW = 316.0f;
		const float BtnH = 35.0f;
		const float Skew = 12.0f;
		const float StartX = CenterX - (BtnW + Skew) / 2.0f;

		CUIRect HitRect(StartX, Y, BtnW + Skew, BtnH);
		bool Hovered = Ui()->MouseInside(&HitRect);

		static float s_QuitHover = 0.0f;
		static float s_StayHover = 0.0f;
		float &HoverAnim = IsQuit ? s_QuitHover : s_StayHover;
		HoverAnim = std::lerp(HoverAnim, Hovered ? 1.0f : 0.0f, minimum(1.0f, FrameTime * 14.0f));

		float TopY = Y - 1.0f * HoverAnim;
		float BotY = Y + BtnH + 1.0f * HoverAnim;
		float ExpandW = 1.0f * HoverAnim;

		ColorRGBA DrawCol(
			minimum(BaseColor.r * (1.0f + 0.15f * HoverAnim), 1.0f),
			minimum(BaseColor.g * (1.0f + 0.15f * HoverAnim), 1.0f),
			minimum(BaseColor.b * (1.0f + 0.15f * HoverAnim), 1.0f),
			1.0f
		);

		// Butonun arkasında hover ışığı (Soft glow)
		if(HoverAnim > 0.02f)
		{
			Graphics()->TextureClear();
			Graphics()->QuadsBegin();
			Graphics()->SetColor(ColorRGBA(BaseColor.r, BaseColor.g, BaseColor.b, 0.35f * HoverAnim));
			IGraphics::CFreeformItem GlowQuad(
				StartX + Skew - ExpandW - 4.0f * HoverAnim, TopY - 4.0f * HoverAnim,
				StartX + BtnW + Skew + ExpandW + 4.0f * HoverAnim, TopY - 4.0f * HoverAnim,
				StartX - ExpandW - 4.0f * HoverAnim, BotY + 4.0f * HoverAnim,
				StartX + BtnW + ExpandW + 4.0f * HoverAnim, BotY + 4.0f * HoverAnim
			);
			Graphics()->QuadsDrawFreeform(&GlowQuad, 1);
			Graphics()->QuadsEnd();
		}

		// Paralelkenar gövde
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(DrawCol);
		IGraphics::CFreeformItem Freeform(
			StartX + Skew - ExpandW, TopY,
			StartX + BtnW + Skew + ExpandW, TopY,
			StartX - ExpandW, BotY,
			StartX + BtnW + ExpandW, BotY
		);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);

		// İç geometrik poligon detayları (Subtle low-poly polygon accents)
		Graphics()->SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.06f));
		IGraphics::CFreeformItem Tri1(
			StartX + Skew * 0.5f + 30.0f, TopY,
			StartX + Skew + 110.0f, TopY,
			StartX + 10.0f, BotY,
			StartX + 90.0f, BotY
		);
		Graphics()->QuadsDrawFreeform(&Tri1, 1);

		Graphics()->SetColor(ColorRGBA(0.0f, 0.0f, 0.0f, 0.06f));
		IGraphics::CFreeformItem Tri2(
			StartX + BtnW * 0.55f + Skew, TopY,
			StartX + BtnW * 0.85f + Skew, TopY,
			StartX + BtnW * 0.45f, BotY,
			StartX + BtnW * 0.75f, BotY
		);
		Graphics()->QuadsDrawFreeform(&Tri2, 1);
		Graphics()->QuadsEnd();

		// Buton Başlığı
		CUIRect TextRect(StartX + Skew * 0.5f, TopY, BtnW, BtnH);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		Ui()->DoLabel(&TextRect, pText, 13.5f + 0.5f * HoverAnim, TEXTALIGN_MC);

		return (Ui()->DoButtonLogic(pBtn, 0, &HitRect, BUTTONFLAG_LEFT) & 1);
	};

	static CButtonContainer s_BtnQuitConfirm;
	static CButtonContainer s_BtnStayCancel;

	// Düğme 1: "Bırak çıkayım!" (Royal Falconia Gold)
	bool ClickedQuit = RenderExitButton(&s_BtnQuitConfirm, "Bırak çıkayım!", CardY + 224.0f, ColorRGBA(0.74f, 0.58f, 0.24f, 1.0f), true);

	// Düğme 2: "Azıcık daha..." (Armored Royal Steel)
	bool ClickedStay = RenderExitButton(&s_BtnStayCancel, "Azıcık daha...", CardY + 268.0f, ColorRGBA(0.18f, 0.22f, 0.34f, 1.0f), false);

	// 6. Ekranın altındaki İpucu Barı (Tip Bar - Periyodik Değişen İpuçları)
	static const char *const s_apTips[] = {
		"Hayat geçici DDNet kalıcı",
		"Beyaz Şahin'in kanatları altında bir tur daha?",
		"F3'e bas geç, dert etme.",
		"Falconia krallığı seni her zaman bekler...",
		"Biraz mola vermek iyidir, ama DDNet asla bitmez!",
		"Çıkmadan önce haritanı kaydettiğinden emin ol!",
		"Son bir harita daha atsaydık?",
		"Yarın tekrar bekleriz..."
	};
	const int NumTips = (int)(sizeof(s_apTips) / sizeof(s_apTips[0]));
	const float TipDuration = 4.2f;
	const float FadeDuration = 0.45f;

	float GlobalTime = Client()->GlobalTime();
	float CycleTime = std::fmod(GlobalTime, TipDuration * NumTips);
	if(CycleTime < 0.0f)
		CycleTime += TipDuration * NumTips;

	int TipIndex = (int)(CycleTime / TipDuration);
	float TimeInTip = std::fmod(CycleTime, TipDuration);

	float TipAlpha = 1.0f;
	if(TimeInTip < FadeDuration)
		TipAlpha = std::clamp(TimeInTip / FadeDuration, 0.05f, 1.0f);
	else if(TimeInTip > TipDuration - FadeDuration)
		TipAlpha = std::clamp((TipDuration - TimeInTip) / FadeDuration, 0.05f, 1.0f);

	const char *pCurrentTip = s_apTips[TipIndex % NumTips];

	const float TipW = 390.0f;
	const float TipH = 42.0f;
	const float TipX = CenterX - TipW / 2.0f;
	const float TipY = Screen.y + Screen.h - 52.0f;
	CUIRect TipRect(TipX, TipY, TipW, TipH);
	TipRect.Draw(ColorRGBA(0.050f, 0.062f, 0.105f, 0.92f), IGraphics::CORNER_ALL, 8.0f);
	TipRect.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.35f));

	// İpucu Satır 1: Ampul + " Size bir ipucu:"
	const float Line1FontSize = 11.0f;
	const char *pTipTitle = " Size bir ipucu:";
	float TextW = TextRender()->TextWidth(Line1FontSize, pTipTitle);
	float IconW = 12.0f;
	float TotalLine1W = IconW + TextW;
	float StartL1X = CenterX - TotalLine1W / 2.0f;

	CUIRect IconR(StartL1X, TipY + 5.0f, IconW, 15.0f);
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->TextColor(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f));
	Ui()->DoLabel(&IconR, FontIcon::LIGHTBULB, 11.5f, TEXTALIGN_ML);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);

	CUIRect TextR(StartL1X + IconW, TipY + 5.0f, TextW + 4.0f, 15.0f);
	TextRender()->TextColor(ColorRGBA(0.96f, 0.82f, 0.44f, 1.0f));
	Ui()->DoLabel(&TextR, pTipTitle, Line1FontSize, TEXTALIGN_ML);

	// İpucu Satır 2: Periyodik değişen ipucu metni
	CUIRect Line2Rect(TipX + 10.0f, TipY + 22.0f, TipW - 20.0f, 14.0f);
	TextRender()->TextColor(ColorRGBA(0.80f, 0.85f, 0.94f, TipAlpha));
	Ui()->DoLabel(&Line2Rect, pCurrentTip, 10.5f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 7. Tuş ve Olay Yönetimi (Hotkeys and Events)
	if(ClickedQuit || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
	{
		m_Popup = POPUP_NONE;
		Client()->Quit();
	}
	else if(ClickedStay || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) ||
		(Ui()->MouseButtonClicked(0) && !Ui()->MouseInside(&CardRect) && !Ui()->MouseInside(&TipRect)))
	{
		m_Popup = POPUP_NONE;
	}
}

void CMenus::RenderPopupFullscreen(CUIRect Screen)
{
	if(m_Popup == POPUP_QUIT)
	{
		RenderPopupQuit(Screen);
		return;
	}

	char aBuf[1536];
	const char *pTitle = "";
	const char *pExtraText = "";
	const char *pButtonText = "";
	bool TopAlign = false;

	ColorRGBA BgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.5f);
	if(m_Popup == POPUP_MESSAGE || m_Popup == POPUP_CONFIRM)
	{
		pTitle = m_aPopupTitle;
		pExtraText = m_aPopupMessage;
		TopAlign = true;
	}
	else if(m_Popup == POPUP_DISCONNECTED)
	{
		pTitle = Localize("Disconnected");
		pExtraText = Client()->ErrorString();
		pButtonText = Localize("Ok");
		if(Client()->ReconnectTime() > 0)
		{
			str_format(aBuf, sizeof(aBuf), Localize("Reconnect in %d sec"), (int)((Client()->ReconnectTime() - time_get()) / time_freq()) + 1);
			pTitle = Client()->ErrorString();
			pExtraText = aBuf;
			pButtonText = Localize("Abort");
		}
	}
	else if(m_Popup == POPUP_RENAME_DEMO)
	{
		dbg_assert(m_DemolistSelectedIndex >= 0, "m_DemolistSelectedIndex invalid for POPUP_RENAME_DEMO");
		pTitle = m_vpFilteredDemos[m_DemolistSelectedIndex]->m_IsDir ? Localize("Rename folder") : Localize("Rename demo");
	}
#if defined(CONF_VIDEORECORDER)
	else if(m_Popup == POPUP_RENDER_DEMO)
	{
		pTitle = Localize("Render demo");
	}
	else if(m_Popup == POPUP_RENDER_DONE)
	{
		pTitle = Localize("Render complete");
	}
#endif
	else if(m_Popup == POPUP_PASSWORD)
	{
		pTitle = Localize("Password incorrect");
		pButtonText = Localize("Try again");
	}
	else if(m_Popup == POPUP_RESTART)
	{
		pTitle = Localize("Restart");
		pExtraText = Localize("Are you sure that you want to restart?");
	}
	else if(m_Popup == POPUP_QUIT)
	{
		pTitle = Localize("Quit");
		pExtraText = Localize("Are you sure that you want to quit?");
	}
	else if(m_Popup == POPUP_FIRST_LAUNCH)
	{
		pTitle = Localize("Welcome to DDNet");
		str_format(aBuf, sizeof(aBuf), "%s\n\n%s\n\n%s\n\n%s",
			Localize("DDraceNetwork is a cooperative online game where the goal is for you and your group of tees to reach the finish line of the map. As a newcomer you should start on Novice servers, which host the easiest maps. Consider the ping to choose a server close to you."),
			Localize("Use k key to kill (restart), q to pause and watch other players. See settings for other key binds."),
			Localize("It's recommended that you check the settings to adjust them to your liking before joining a server."),
			Localize("Please enter your nickname below."));
		pExtraText = aBuf;
		pButtonText = Localize("Ok");
		TopAlign = true;
	}
	else if(m_Popup == POPUP_JOIN_TUTORIAL)
	{
		pTitle = Localize("Joining Tutorial server");
	}
	else if(m_Popup == POPUP_POINTS)
	{
		pTitle = Localize("Existing Player");
		if(Client()->InfoState() == IClient::EInfoState::SUCCESS && Client()->Points() > 50)
		{
			str_format(aBuf, sizeof(aBuf), Localize("Your nickname '%s' is already used (%d points). Do you still want to use it?"), Client()->PlayerName(), Client()->Points());
			pExtraText = aBuf;
			TopAlign = true;
		}
		else
		{
			pExtraText = Localize("Checking for existing player with your name");
		}
	}
	else if(m_Popup == POPUP_WARNING)
	{
		BgColor = ColorRGBA(0.5f, 0.0f, 0.0f, 0.7f);
		pTitle = m_aMessageTopic;
		pExtraText = m_aMessageBody;
		pButtonText = m_aMessageButton;
		TopAlign = true;
	}
	else if(m_Popup == POPUP_SAVE_SKIN)
	{
		pTitle = Localize("Save skin");
		pExtraText = Localize("Are you sure you want to save your skin? If a skin with this name already exists, it will be replaced.");
	}

	CUIRect Box, Part;
	Box = Screen;
	if(m_Popup != POPUP_FIRST_LAUNCH)
	{
		Box.Margin(150.0f, &Box);
	}

	// Background
	Box.Draw(BgColor, IGraphics::CORNER_ALL, 15.0f);

	// Title
	{
		CUIRect Title;
		Box.HSplitTop(20.0f, nullptr, &Box);
		Box.HSplitTop(24.0f, &Title, &Box);
		Box.HSplitTop(20.0f, nullptr, &Box);
		Title.VMargin(20.0f, &Title);

		const float TitleFontSize = 24.0f;
		if(TextRender()->TextWidth(TitleFontSize, pTitle) > Title.w)
			Ui()->DoLabel(&Title, pTitle, TitleFontSize, TEXTALIGN_ML, {.m_MaxWidth = Title.w});
		else
			Ui()->DoLabel(&Title, pTitle, TitleFontSize, TEXTALIGN_MC);
	}

	// Extra text (optional)
	if(m_Popup != POPUP_JOIN_TUTORIAL)
	{
		CUIRect ExtraText;
		Box.HSplitTop(24.0f, &ExtraText, &Box);
		ExtraText.VMargin(20.0f, &ExtraText);
		if(pExtraText[0] != '\0')
		{
			const float ExtraTextFontSize = m_Popup == POPUP_FIRST_LAUNCH ? 16.0f : 20.0f;

			if(TopAlign)
				Ui()->DoLabel(&ExtraText, pExtraText, ExtraTextFontSize, TEXTALIGN_TL, {.m_MaxWidth = ExtraText.w});
			else if(TextRender()->TextWidth(ExtraTextFontSize, pExtraText) > ExtraText.w)
				Ui()->DoLabel(&ExtraText, pExtraText, ExtraTextFontSize, TEXTALIGN_ML, {.m_MaxWidth = ExtraText.w});
			else
				Ui()->DoLabel(&ExtraText, pExtraText, ExtraTextFontSize, TEXTALIGN_MC);
		}
	}

	if(m_Popup == POPUP_MESSAGE || m_Popup == POPUP_CONFIRM)
	{
		CUIRect ButtonBar;
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &ButtonBar);
		ButtonBar.VMargin(100.0f, &ButtonBar);

		if(m_Popup == POPUP_MESSAGE)
		{
			static CButtonContainer s_ButtonConfirm;
			if(DoButton_Menu(&s_ButtonConfirm, m_aPopupButtons[BUTTON_CONFIRM].m_aLabel, 0, &ButtonBar) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
			{
				m_Popup = m_aPopupButtons[BUTTON_CONFIRM].m_NextPopup;
				(this->*m_aPopupButtons[BUTTON_CONFIRM].m_pfnCallback)();
			}
		}
		else if(m_Popup == POPUP_CONFIRM)
		{
			CUIRect CancelButton, ConfirmButton;
			ButtonBar.VSplitMid(&CancelButton, &ConfirmButton, 40.0f);

			static CButtonContainer s_ButtonCancel;
			if(DoButton_Menu(&s_ButtonCancel, m_aPopupButtons[BUTTON_CANCEL].m_aLabel, 0, &CancelButton) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
			{
				m_Popup = m_aPopupButtons[BUTTON_CANCEL].m_NextPopup;
				(this->*m_aPopupButtons[BUTTON_CANCEL].m_pfnCallback)();
			}

			static CButtonContainer s_ButtonConfirm;
			if(DoButton_Menu(&s_ButtonConfirm, m_aPopupButtons[BUTTON_CONFIRM].m_aLabel, 0, &ConfirmButton) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
			{
				m_Popup = m_aPopupButtons[BUTTON_CONFIRM].m_NextPopup;
				(this->*m_aPopupButtons[BUTTON_CONFIRM].m_pfnCallback)();
			}
		}
	}
	else if(m_Popup == POPUP_QUIT || m_Popup == POPUP_RESTART)
	{
		CUIRect Yes, No;
		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);

		// additional info
		Box.VMargin(20.f, &Box);
		if(GameClient()->Editor()->HasUnsavedData())
		{
			str_format(aBuf, sizeof(aBuf), "%s\n\n%s", Localize("There's an unsaved map in the editor, you might want to save it."), Localize("Continue anyway?"));
			Ui()->DoLabel(&Box, aBuf, 20.0f, TEXTALIGN_ML, {.m_MaxWidth = Part.w - 20.0f});
		}
		else if(GameClient()->m_TouchControls.HasEditingChanges() || m_MenusIngameTouchControls.UnsavedChanges())
		{
			str_format(aBuf, sizeof(aBuf), "%s\n\n%s", Localize("There's an unsaved change in the touch controls editor, you might want to save it."), Localize("Continue anyway?"));
			Ui()->DoLabel(&Box, aBuf, 20.0f, TEXTALIGN_ML, {.m_MaxWidth = Part.w - 20.0f});
		}

		// buttons
		Part.VMargin(80.0f, &Part);
		Part.VSplitMid(&No, &Yes);
		Yes.VMargin(20.0f, &Yes);
		No.VMargin(20.0f, &No);

		static CButtonContainer s_ButtonAbort;
		if(DoButton_Menu(&s_ButtonAbort, Localize("No"), 0, &No) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
			m_Popup = POPUP_NONE;

		static CButtonContainer s_ButtonTryAgain;
		if(DoButton_Menu(&s_ButtonTryAgain, Localize("Yes"), 0, &Yes) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			if(m_Popup == POPUP_RESTART)
			{
				m_Popup = POPUP_NONE;
				Client()->Restart();
			}
			else
			{
				m_Popup = POPUP_NONE;
				Client()->Quit();
			}
		}
	}
	else if(m_Popup == POPUP_PASSWORD)
	{
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Part);
		Part.VMargin(100.0f, &Part);

		CUIRect TryAgain, Abort;
		Part.VSplitMid(&Abort, &TryAgain, 40.0f);

		static CButtonContainer s_ButtonAbort;
		if(DoButton_Menu(&s_ButtonAbort, Localize("Abort"), 0, &Abort) ||
			Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
		{
			m_Popup = POPUP_NONE;
		}

		char aAddr[NETADDR_MAXSTRSIZE];
		net_addr_str(&Client()->ServerAddress(), aAddr, sizeof(aAddr), true);

		static CButtonContainer s_ButtonTryAgain;
		if(DoButton_Menu(&s_ButtonTryAgain, Localize("Try again"), 0, &TryAgain) ||
			Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			Client()->Connect(aAddr, g_Config.m_Password);
		}

		Box.VMargin(60.0f, &Box);
		Box.HSplitBottom(32.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Part);

		CUIRect Label, TextBox;
		Part.VSplitLeft(100.0f, &Label, &TextBox);
		TextBox.VSplitLeft(20.0f, nullptr, &TextBox);
		Ui()->DoLabel(&Label, Localize("Password"), 18.0f, TEXTALIGN_ML);
		Ui()->DoClearableEditBox(&m_PasswordInput, &TextBox, 12.0f);

		Box.HSplitBottom(32.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Part);

		CUIRect Address;
		Part.VSplitLeft(100.0f, &Label, &Address);
		Address.VSplitLeft(20.0f, nullptr, &Address);
		Ui()->DoLabel(&Label, Localize("Address"), 18.0f, TEXTALIGN_ML);
		char aMaskedAddr[NETADDR_MAXSTRSIZE];
		Ui()->DoLabel(&Address, GameClient()->m_WnklClient.MaskServerAddress(aAddr, aMaskedAddr, sizeof(aMaskedAddr)), 18.0f, TEXTALIGN_ML);

		const CServerBrowser::CServerEntry *pEntry = ServerBrowser()->Find(Client()->ServerAddress());
		if(pEntry != nullptr && pEntry->m_GotInfo)
		{
			const CCommunity *pCommunity = ServerBrowser()->Community(pEntry->m_Info.m_aCommunityId);
			const CCommunityIcon *pIcon = pCommunity == nullptr ? nullptr : m_CommunityIcons.Find(pCommunity->Id());

			Box.HSplitBottom(32.0f, &Box, nullptr);
			Box.HSplitBottom(24.0f, &Box, &Part);

			CUIRect Name;
			Part.VSplitLeft(100.0f, &Label, &Name);
			Name.VSplitLeft(20.0f, nullptr, &Name);
			if(pIcon != nullptr)
			{
				CUIRect Icon;
				static char s_CommunityTooltipButtonId;
				Name.VSplitLeft(2.5f * Name.h, &Icon, &Name);
				m_CommunityIcons.Render(pIcon, Icon, true);
				Ui()->DoButtonLogic(&s_CommunityTooltipButtonId, 0, &Icon, BUTTONFLAG_NONE);
				GameClient()->m_Tooltips.DoToolTip(&s_CommunityTooltipButtonId, &Icon, pCommunity->Name());
			}

			Ui()->DoLabel(&Label, Localize("Name"), 18.0f, TEXTALIGN_ML);
			Ui()->DoLabel(&Name, pEntry->m_Info.m_aName, 18.0f, TEXTALIGN_ML);
		}
	}
	else if(m_Popup == POPUP_LANGUAGE)
	{
		CUIRect Button;
		Screen.Margin(150.0f, &Box);
		Box.HSplitTop(20.0f, nullptr, &Box);
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Button);
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.VMargin(20.0f, &Box);
		const bool Activated = RenderLanguageSelection(Box);
		Button.VMargin(120.0f, &Button);

		static CButtonContainer s_Button;
		if(DoButton_Menu(&s_Button, Localize("Ok"), 0, &Button) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || Activated)
			m_Popup = POPUP_FIRST_LAUNCH;
	}
	else if(m_Popup == POPUP_RENAME_DEMO)
	{
		CUIRect Label, TextBox, Ok, Abort;

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(80.0f, &Part);

		Part.VSplitMid(&Abort, &Ok);

		Ok.VMargin(20.0f, &Ok);
		Abort.VMargin(20.0f, &Abort);

		static CButtonContainer s_ButtonAbort;
		if(DoButton_Menu(&s_ButtonAbort, Localize("Abort"), 0, &Abort) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
			m_Popup = POPUP_NONE;

		static CButtonContainer s_ButtonOk;
		if(DoButton_Menu(&s_ButtonOk, Localize("Ok"), 0, &Ok) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			m_Popup = POPUP_NONE;
			// rename demo
			char aBufOld[IO_MAX_PATH_LENGTH];
			str_format(aBufOld, sizeof(aBufOld), "%s/%s", m_aCurrentDemoFolder, m_vpFilteredDemos[m_DemolistSelectedIndex]->m_aFilename);
			char aBufNew[IO_MAX_PATH_LENGTH];
			str_format(aBufNew, sizeof(aBufNew), "%s/%s", m_aCurrentDemoFolder, m_DemoRenameInput.GetString());
			if(!m_vpFilteredDemos[m_DemolistSelectedIndex]->m_IsDir && !str_endswith(aBufNew, ".demo"))
				str_append(aBufNew, ".demo");

			if(str_comp(aBufOld, aBufNew) == 0)
			{
				// Nothing to rename, also same capitalization
			}
			else if(!str_valid_filename(m_DemoRenameInput.GetString()))
			{
				PopupMessage(Localize("Error"), Localize("This name cannot be used for files and folders"), Localize("Ok"), POPUP_RENAME_DEMO);
			}
			else if(str_utf8_comp_nocase(aBufOld, aBufNew) != 0 && // Allow renaming if it only changes capitalization to support case-insensitive filesystems
				Storage()->FileExists(aBufNew, m_vpFilteredDemos[m_DemolistSelectedIndex]->m_StorageType))
			{
				PopupMessage(Localize("Error"), Localize("A demo with this name already exists"), Localize("Ok"), POPUP_RENAME_DEMO);
			}
			else if(Storage()->FolderExists(aBufNew, m_vpFilteredDemos[m_DemolistSelectedIndex]->m_StorageType))
			{
				PopupMessage(Localize("Error"), Localize("A folder with this name already exists"), Localize("Ok"), POPUP_RENAME_DEMO);
			}
			else if(Storage()->RenameFile(aBufOld, aBufNew, m_vpFilteredDemos[m_DemolistSelectedIndex]->m_StorageType))
			{
				str_copy(m_aCurrentDemoSelectionName, m_DemoRenameInput.GetString());
				if(!m_vpFilteredDemos[m_DemolistSelectedIndex]->m_IsDir)
					fs_split_file_extension(m_DemoRenameInput.GetString(), m_aCurrentDemoSelectionName, sizeof(m_aCurrentDemoSelectionName));
				DemolistPopulate();
				DemolistOnUpdate(false);
			}
			else
			{
				PopupMessage(Localize("Error"), m_vpFilteredDemos[m_DemolistSelectedIndex]->m_IsDir ? Localize("Unable to rename the folder") : Localize("Unable to rename the demo"), Localize("Ok"), POPUP_RENAME_DEMO);
			}
		}

		Box.HSplitBottom(60.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);

		Part.VSplitLeft(60.0f, nullptr, &Label);
		Label.VSplitLeft(120.0f, nullptr, &TextBox);
		TextBox.VSplitLeft(20.0f, nullptr, &TextBox);
		TextBox.VSplitRight(60.0f, &TextBox, nullptr);
		Ui()->DoLabel(&Label, Localize("New name:"), 18.0f, TEXTALIGN_ML);
		Ui()->DoEditBox(&m_DemoRenameInput, &TextBox, 12.0f);
	}
#if defined(CONF_VIDEORECORDER)
	else if(m_Popup == POPUP_RENDER_DEMO)
	{
		CUIRect Row, Ok, Abort;
		Box.VMargin(60.0f, &Box);
		Box.HMargin(20.0f, &Box);
		Box.HSplitBottom(24.0f, &Box, &Row);
		Box.HSplitBottom(40.0f, &Box, nullptr);
		Row.VMargin(40.0f, &Row);
		Row.VSplitMid(&Abort, &Ok, 40.0f);

		static CButtonContainer s_ButtonAbort;
		if(DoButton_Menu(&s_ButtonAbort, Localize("Abort"), 0, &Abort) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
		{
			m_DemoRenderInput.Clear();
			m_Popup = POPUP_NONE;
		}

		static CButtonContainer s_ButtonOk;
		if(DoButton_Menu(&s_ButtonOk, Localize("Ok"), 0, &Ok) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			m_Popup = POPUP_NONE;
			// render video
			char aVideoPath[IO_MAX_PATH_LENGTH];
			str_format(aVideoPath, sizeof(aVideoPath), "videos/%s", m_DemoRenderInput.GetString());
			if(!str_endswith(aVideoPath, ".mp4"))
				str_append(aVideoPath, ".mp4");

			if(!str_valid_filename(m_DemoRenderInput.GetString()))
			{
				PopupMessage(Localize("Error"), Localize("This name cannot be used for files and folders"), Localize("Ok"), POPUP_RENDER_DEMO);
			}
			else if(Storage()->FolderExists(aVideoPath, IStorage::TYPE_SAVE))
			{
				PopupMessage(Localize("Error"), Localize("A folder with this name already exists"), Localize("Ok"), POPUP_RENDER_DEMO);
			}
			else if(Storage()->FileExists(aVideoPath, IStorage::TYPE_SAVE))
			{
				char aMessage[128 + IO_MAX_PATH_LENGTH];
				str_format(aMessage, sizeof(aMessage), Localize("File '%s' already exists, do you want to overwrite it?"), m_DemoRenderInput.GetString());
				PopupConfirm(Localize("Replace video"), aMessage, Localize("Yes"), Localize("No"), &CMenus::PopupConfirmDemoReplaceVideo, POPUP_NONE, &CMenus::DefaultButtonCallback, POPUP_RENDER_DEMO);
			}
			else
			{
				PopupConfirmDemoReplaceVideo();
			}
		}

		CUIRect ShowChatCheckbox, UseSoundsCheckbox;
		Box.HSplitBottom(20.0f, &Box, &Row);
		Box.HSplitBottom(10.0f, &Box, nullptr);
		Row.VSplitMid(&ShowChatCheckbox, &UseSoundsCheckbox, 20.0f);

		if(DoButton_CheckBox(&g_Config.m_ClVideoShowChat, Localize("Show chat"), g_Config.m_ClVideoShowChat, &ShowChatCheckbox))
			g_Config.m_ClVideoShowChat ^= 1;

		if(DoButton_CheckBox(&g_Config.m_ClVideoSndEnable, Localize("Use sounds"), g_Config.m_ClVideoSndEnable, &UseSoundsCheckbox))
			g_Config.m_ClVideoSndEnable ^= 1;

		CUIRect ShowHudButton;
		Box.HSplitBottom(20.0f, &Box, &Row);
		Row.VSplitMid(&Row, &ShowHudButton, 20.0f);

		if(DoButton_CheckBox(&g_Config.m_ClVideoShowhud, Localize("Show ingame HUD"), g_Config.m_ClVideoShowhud, &ShowHudButton))
			g_Config.m_ClVideoShowhud ^= 1;

		// slowdown
		CUIRect SlowDownButton;
		Row.VSplitLeft(20.0f, &SlowDownButton, &Row);
		Row.VSplitLeft(5.0f, nullptr, &Row);
		static CButtonContainer s_SlowDownButton;
		if(Ui()->DoButton_FontIcon(&s_SlowDownButton, FontIcon::BACKWARD, 0, &SlowDownButton, BUTTONFLAG_LEFT))
			m_Speed = std::clamp(m_Speed - 1, 0, (int)(std::size(DEMO_SPEEDS) - 1));

		// paused
		CUIRect PausedButton;
		Row.VSplitLeft(20.0f, &PausedButton, &Row);
		Row.VSplitLeft(5.0f, nullptr, &Row);
		static CButtonContainer s_PausedButton;
		if(Ui()->DoButton_FontIcon(&s_PausedButton, FontIcon::PAUSE, 0, &PausedButton, BUTTONFLAG_LEFT))
			m_StartPaused ^= 1;

		// fastforward
		CUIRect FastForwardButton;
		Row.VSplitLeft(20.0f, &FastForwardButton, &Row);
		Row.VSplitLeft(8.0f, nullptr, &Row);
		static CButtonContainer s_FastForwardButton;
		if(Ui()->DoButton_FontIcon(&s_FastForwardButton, FontIcon::FORWARD, 0, &FastForwardButton, BUTTONFLAG_LEFT))
			m_Speed = std::clamp(m_Speed + 1, 0, (int)(std::size(DEMO_SPEEDS) - 1));

		// speed meter
		char aBuffer[128];
		const char *pPaused = m_StartPaused ? Localize("(paused)") : "";
		str_format(aBuffer, sizeof(aBuffer), "%s: ×%g %s", Localize("Speed"), DEMO_SPEEDS[m_Speed], pPaused);
		Ui()->DoLabel(&Row, aBuffer, 12.8f, TEXTALIGN_ML);
		Box.HSplitBottom(16.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Row);

		CUIRect Label, TextBox;
		Row.VSplitLeft(110.0f, &Label, &TextBox);
		TextBox.VSplitLeft(10.0f, nullptr, &TextBox);
		Ui()->DoLabel(&Label, Localize("Video name:"), 12.8f, TEXTALIGN_ML);
		Ui()->DoEditBox(&m_DemoRenderInput, &TextBox, 12.8f);

		// Warn about disconnect if online
		if(Client()->State() == IClient::STATE_ONLINE)
		{
			Box.HSplitBottom(10.0f, &Box, nullptr);
			Box.HSplitBottom(20.0f, &Box, &Row);
			SLabelProperties LabelProperties;
			LabelProperties.SetColor(ColorRGBA(1.0f, 0.0f, 0.0f));
			Ui()->DoLabel(&Row, Localize("You will be disconnected from the server."), 12.8f, TEXTALIGN_MC, LabelProperties);
		}
	}
	else if(m_Popup == POPUP_RENDER_DONE)
	{
		CUIRect Ok, OpenFolder;

		char aFilePath[IO_MAX_PATH_LENGTH];
		char aSaveFolder[IO_MAX_PATH_LENGTH];
		Storage()->GetCompletePath(IStorage::TYPE_SAVE, "videos", aSaveFolder, sizeof(aSaveFolder));
		str_format(aFilePath, sizeof(aFilePath), "%s/%s.mp4", aSaveFolder, m_DemoRenderInput.GetString());

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(80.0f, &Part);

		Part.VSplitMid(&OpenFolder, &Ok);

		Ok.VMargin(20.0f, &Ok);
		OpenFolder.VMargin(20.0f, &OpenFolder);

		static CButtonContainer s_ButtonOpenFolder;
		if(DoButton_Menu(&s_ButtonOpenFolder, Localize("Videos directory"), 0, &OpenFolder))
		{
			Client()->ViewFile(aSaveFolder);
		}

		static CButtonContainer s_ButtonOk;
		if(DoButton_Menu(&s_ButtonOk, Localize("Ok"), 0, &Ok) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			m_Popup = POPUP_NONE;
			m_DemoRenderInput.Clear();
		}

		Box.HSplitBottom(160.f, &Box, &Part);
		Part.VMargin(20.0f, &Part);

		str_format(aBuf, sizeof(aBuf), Localize("Video was saved to '%s'"), aFilePath);

		SLabelProperties MessageProps;
		MessageProps.m_MaxWidth = (int)Part.w;
		Ui()->DoLabel(&Part, aBuf, 18.0f, TEXTALIGN_TL, MessageProps);
	}
#endif
	else if(m_Popup == POPUP_FIRST_LAUNCH)
	{
		CUIRect Label, TextBox, Skip, Join;

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(80.0f, &Part);
		Part.VSplitMid(&Skip, &Join);
		Skip.VMargin(20.0f, &Skip);
		Join.VMargin(20.0f, &Join);

		static CButtonContainer s_JoinTutorialButton;
		if(DoButton_Menu(&s_JoinTutorialButton, Localize("Join Tutorial Server"), 0, &Join) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			Client()->RequestDDNetInfo();
			m_Popup = g_Config.m_BrIndicateFinished ? POPUP_POINTS : POPUP_NONE;
			JoinTutorial();
		}

		static CButtonContainer s_SkipTutorialButton;
		if(DoButton_Menu(&s_SkipTutorialButton, Localize("Skip Tutorial"), 0, &Skip) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
		{
			Client()->RequestDDNetInfo();
			m_Popup = g_Config.m_BrIndicateFinished ? POPUP_POINTS : POPUP_NONE;
		}

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);

		Part.VSplitLeft(30.0f, nullptr, &Part);
		str_format(aBuf, sizeof(aBuf), "%s\n(%s)",
			Localize("Show DDNet map finishes in server browser"),
			Localize("transmits your player name to info.ddnet.org"));

		if(DoButton_CheckBox(&g_Config.m_BrIndicateFinished, aBuf, g_Config.m_BrIndicateFinished, &Part))
			g_Config.m_BrIndicateFinished ^= 1;

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);

		Part.VSplitLeft(60.0f, nullptr, &Label);
		Label.VSplitLeft(100.0f, nullptr, &TextBox);
		TextBox.VSplitLeft(20.0f, nullptr, &TextBox);
		TextBox.VSplitRight(60.0f, &TextBox, nullptr);
		Ui()->DoLabel(&Label, Localize("Nickname"), 16.0f, TEXTALIGN_ML);
		static CLineInput s_PlayerNameInput(g_Config.m_PlayerName, sizeof(g_Config.m_PlayerName));
		s_PlayerNameInput.SetEmptyText(Client()->PlayerName());
		Ui()->DoEditBox(&s_PlayerNameInput, &TextBox, 12.0f);
	}
	else if(m_Popup == POPUP_JOIN_TUTORIAL)
	{
		CUIRect ButtonBar, StatusLabel, ProgressLabel, ProgressIndicator;
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &ButtonBar);
		ButtonBar.VMargin(120.0f, &ButtonBar);
		Box.HSplitBottom(20.0f, &StatusLabel, nullptr);
		StatusLabel.VMargin(20.0f, &StatusLabel);
		StatusLabel.HSplitMid(&StatusLabel, &ProgressLabel);
		ProgressLabel.VSplitLeft(50.0f, &ProgressIndicator, &ProgressLabel);

		if(m_JoinTutorial.m_Status == CJoinTutorial::EStatus::REFRESHING)
		{
			if(ServerBrowser()->IsGettingServerlist() ||
				Client()->InfoState() == IClient::EInfoState::LOADING)
			{
				// Still refreshing
			}
			else if(ServerBrowser()->IsServerlistError() ||
				Client()->InfoState() == IClient::EInfoState::ERROR)
			{
				m_JoinTutorial.m_Status = CJoinTutorial::EStatus::SERVER_LIST_ERROR;
			}
			else
			{
				const char *pAddr = ServerBrowser()->GetTutorialServer();
				if(pAddr)
				{
					Client()->Connect(pAddr);
				}
				else
				{
					m_JoinTutorial.m_Status = CJoinTutorial::EStatus::NO_TUTORIAL_AVAILABLE;
				}
			}
		}

		const char *pStatusLabel = nullptr;
		switch(m_JoinTutorial.m_Status)
		{
		case CJoinTutorial::EStatus::REFRESHING:
			pStatusLabel = Localize("Getting server list from master server");
			break;
		case CJoinTutorial::EStatus::SERVER_LIST_ERROR:
			pStatusLabel = Localize("Could not get server list from master server");
			break;
		case CJoinTutorial::EStatus::NO_TUTORIAL_AVAILABLE:
			pStatusLabel = Localize("There are no Tutorial servers available");
			break;
		}
		if(pStatusLabel != nullptr)
		{
			Ui()->DoLabel(&StatusLabel, pStatusLabel, 20.0f, TEXTALIGN_ML);
		}

		const char *pProgressLabel = nullptr;
		bool ProgressDeterminate = true;
		const float LastStateChangeSeconds = std::chrono::duration_cast<std::chrono::duration<float>>(time_get_nanoseconds() - m_JoinTutorial.m_StateChange).count();
		constexpr float RefreshDelay = 5.0f;

		if(m_JoinTutorial.m_Status == CJoinTutorial::EStatus::REFRESHING)
		{
			pProgressLabel = Localize("Please wait…");
			ProgressDeterminate = false;
		}
		else if(!m_JoinTutorial.m_TryRefresh)
		{
			if(!m_JoinTutorial.m_TriedRefresh)
			{
				m_JoinTutorial.m_TryRefresh = true;
				m_JoinTutorial.m_StateChange = time_get_nanoseconds();
			}
			else if(m_JoinTutorial.m_LocalServerState == CJoinTutorial::ELocalServerState::NOT_TRIED)
			{
				m_JoinTutorial.m_LocalServerState = CJoinTutorial::ELocalServerState::TRY;
				m_JoinTutorial.m_StateChange = time_get_nanoseconds();
			}
		}

		if(m_JoinTutorial.m_TryRefresh)
		{
			if(LastStateChangeSeconds >= RefreshDelay)
			{
				// Activate internet tab before joining tutorial to make sure the server info
				// for the tutorial servers is available.
				GameClient()->m_Menus.SetMenuPage(CMenus::PAGE_INTERNET);
				GameClient()->m_Menus.RefreshBrowserTab(true);
				m_JoinTutorial.m_Status = CJoinTutorial::EStatus::REFRESHING;
				m_JoinTutorial.m_TryRefresh = false;
				m_JoinTutorial.m_TriedRefresh = true;
				m_JoinTutorial.m_StateChange = time_get_nanoseconds();
			}
			else
			{
				pProgressLabel = Localize("Retrying…");
			}
		}

		const auto &&ShowFinalErrorMessage = [&]() {
			PopupMessage(Localize("Error joining Tutorial server"), Localize("Could not find a Tutorial server. Check your internet connection."), Localize("Ok"));
		};
		const auto &&RunServer = [&]() {
			char aMotd[256];
			str_copy(aMotd, "sv_motd \"");
			char *pDst = aMotd + str_length(aMotd);
			str_escape(&pDst, Localize("You're playing on a local server because no online Tutorial server could be found.\n\nYour record will only be saved locally."), aMotd + sizeof(aMotd) - 1);
			str_append(aMotd, "\"");
			if(GameClient()->m_LocalServer.RunServer({"sv_register 0", "sv_map Tutorial", aMotd}))
			{
				m_JoinTutorial.m_LocalServerState = CJoinTutorial::ELocalServerState::WAITING_START;
				m_JoinTutorial.m_StateChange = time_get_nanoseconds();
			}
			else
			{
				ShowFinalErrorMessage();
			}
		};
		if(m_JoinTutorial.m_LocalServerState == CJoinTutorial::ELocalServerState::TRY)
		{
			if(LastStateChangeSeconds >= RefreshDelay)
			{
				if(GameClient()->m_LocalServer.IsServerRunning())
				{
					GameClient()->m_LocalServer.KillServer();
					m_JoinTutorial.m_LocalServerState = CJoinTutorial::ELocalServerState::WAITING_STOP;
					m_JoinTutorial.m_StateChange = time_get_nanoseconds();
				}
				else
				{
					RunServer();
				}
			}
			else
			{
				pProgressLabel = Localize("Could not find online Tutorial server.\nStarting and connecting to local server…");
			}
		}
		else if(m_JoinTutorial.m_LocalServerState == CJoinTutorial::ELocalServerState::WAITING_STOP)
		{
			if(LastStateChangeSeconds >= 5.0f)
			{
				ShowFinalErrorMessage();
			}
			else
			{
				if(!GameClient()->m_LocalServer.IsServerRunning())
				{
					RunServer();
				}

				pProgressLabel = Localize("Waiting for local server to stop…");
				ProgressDeterminate = false;
			}
		}
		else if(m_JoinTutorial.m_LocalServerState == CJoinTutorial::ELocalServerState::WAITING_START)
		{
			if(LastStateChangeSeconds >= 5.0f)
			{
				ShowFinalErrorMessage();
			}
			else
			{
				if(LastStateChangeSeconds >= 2.0f &&
					GameClient()->m_LocalServer.IsServerRunning())
				{
					Client()->Connect("localhost");
				}

				pProgressLabel = Localize("Waiting for local server to start…");
				ProgressDeterminate = false;
			}
		}

		if(pProgressLabel != nullptr)
		{
			Ui()->RenderProgressSpinner(ProgressIndicator.Center(), 12.0f, {.m_Progress = ProgressDeterminate ? (LastStateChangeSeconds / RefreshDelay) : -1.0f});
			Ui()->DoLabel(&ProgressLabel, pProgressLabel, 20.0f, TEXTALIGN_ML);
		}

		static CButtonContainer s_Button;
		if(DoButton_Menu(&s_Button, Localize("Cancel"), 0, &ButtonBar) ||
			Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) ||
			Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			m_Popup = POPUP_NONE;
		}
	}
	else if(m_Popup == POPUP_POINTS)
	{
		Box.HSplitBottom(20.0f, &Box, nullptr);
		Box.HSplitBottom(24.0f, &Box, &Part);
		Part.VMargin(120.0f, &Part);

		if(Client()->InfoState() == IClient::EInfoState::SUCCESS && Client()->Points() > 50)
		{
			CUIRect Yes, No;
			Part.VSplitMid(&No, &Yes, 40.0f);
			static CButtonContainer s_ButtonNo;
			if(DoButton_Menu(&s_ButtonNo, Localize("No"), 0, &No) ||
				Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
			{
				m_Popup = POPUP_FIRST_LAUNCH;
			}

			static CButtonContainer s_ButtonYes;
			if(DoButton_Menu(&s_ButtonYes, Localize("Yes"), 0, &Yes) ||
				Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
			{
				m_Popup = POPUP_NONE;
			}
		}
		else
		{
			static CButtonContainer s_Button;
			if(DoButton_Menu(&s_Button, Localize("Cancel"), 0, &Part) ||
				Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) ||
				Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) ||
				Client()->InfoState() == IClient::EInfoState::SUCCESS)
			{
				m_Popup = POPUP_NONE;
			}
			if(Client()->InfoState() == IClient::EInfoState::ERROR)
			{
				PopupMessage(Localize("Error checking player name"), Localize("Could not check for existing player with your name. Check your internet connection."), Localize("Ok"));
			}
		}
	}
	else if(m_Popup == POPUP_WARNING)
	{
		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(120.0f, &Part);

		static CButtonContainer s_Button;
		if(DoButton_Menu(&s_Button, pButtonText, 0, &Part) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || (m_PopupWarningDuration > 0s && time_get_nanoseconds() - m_PopupWarningLastTime >= m_PopupWarningDuration))
		{
			m_Popup = POPUP_NONE;
			SetActive(false);
		}
	}
	else if(m_Popup == POPUP_SAVE_SKIN)
	{
		CUIRect Label, TextBox, Yes, No;

		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(80.0f, &Part);

		Part.VSplitMid(&No, &Yes);

		Yes.VMargin(20.0f, &Yes);
		No.VMargin(20.0f, &No);

		static CButtonContainer s_ButtonNo;
		if(DoButton_Menu(&s_ButtonNo, Localize("No"), 0, &No) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
			m_Popup = POPUP_NONE;

		static CButtonContainer s_ButtonYes;
		if(DoButton_Menu(&s_ButtonYes, Localize("Yes"), m_SkinNameInput.IsEmpty() ? 1 : 0, &Yes) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			if(!str_valid_filename(m_SkinNameInput.GetString()))
			{
				PopupMessage(Localize("Error"), Localize("This name cannot be used for files and folders"), Localize("Ok"), POPUP_SAVE_SKIN);
			}
			else if(CSkins7::IsSpecialSkin(m_SkinNameInput.GetString()))
			{
				PopupMessage(Localize("Error"), Localize("Unable to save the skin with a reserved name"), Localize("Ok"), POPUP_SAVE_SKIN);
			}
			else if(!GameClient()->m_Skins7.SaveSkinfile(m_SkinNameInput.GetString(), m_Dummy))
			{
				PopupMessage(Localize("Error"), Localize("Unable to save the skin"), Localize("Ok"), POPUP_SAVE_SKIN);
			}
			else
			{
				m_Popup = POPUP_NONE;
				m_SkinList7LastRefreshTime = std::nullopt;
			}
		}

		Box.HSplitBottom(60.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);

		Part.VMargin(60.0f, &Label);
		Label.VSplitLeft(100.0f, &Label, &TextBox);
		TextBox.VSplitLeft(20.0f, nullptr, &TextBox);
		Ui()->DoLabel(&Label, Localize("Name"), 18.0f, TEXTALIGN_ML);
		Ui()->DoClearableEditBox(&m_SkinNameInput, &TextBox, 12.0f);
	}
	else
	{
		Box.HSplitBottom(20.f, &Box, &Part);
		Box.HSplitBottom(24.f, &Box, &Part);
		Part.VMargin(120.0f, &Part);

		static CButtonContainer s_Button;
		if(DoButton_Menu(&s_Button, pButtonText, 0, &Part) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER))
		{
			if(m_Popup == POPUP_DISCONNECTED && Client()->ReconnectTime() > 0)
				Client()->SetReconnectTime(0);
			m_Popup = POPUP_NONE;
		}
	}

	if(m_Popup == POPUP_NONE)
		Ui()->SetActiveItem(nullptr);
}

void CMenus::RenderWnklServerConnectingCard(CUIRect Screen, const char *pStatusText, float Progress, bool IsIndeterminate, const char *pServerAddr)
{
	CUIRect FullScreen = *Ui()->Screen();
	CUIRect TopBar, MainArea;
	FullScreen.HSplitTop(36.0f, &TopBar, &MainArea);

	// 1. Render modern Top Bar across the top
	RenderWnklTopBar(TopBar);

	// 2. Center Card
	const float CardW = 540.0f;
	const float CardH = 320.0f;
	CUIRect Card(
		MainArea.x + (MainArea.w - CardW) / 2.0f,
		MainArea.y + (MainArea.h - CardH) / 2.0f,
		CardW,
		CardH);

	// Falconia Royal Gold glowing border
	CUIRect CardGlow1 = Card;
	CardGlow1.Margin(-3.0f, &CardGlow1);
	CardGlow1.Draw(ColorRGBA(0.92f, 0.76f, 0.36f, 0.22f), IGraphics::CORNER_ALL, 16.0f);

	CUIRect CardGlow2 = Card;
	CardGlow2.Margin(-1.5f, &CardGlow2);
	CardGlow2.Draw(ColorRGBA(0.96f, 0.82f, 0.44f, 0.60f), IGraphics::CORNER_ALL, 14.5f);

	// Midnight sapphire translucent card body
	Card.Draw(ColorRGBA(0.050f, 0.062f, 0.105f, 0.96f), IGraphics::CORNER_ALL, 13.0f);

	// Header: Title
	CUIRect TitleRect(Card.x, Card.y + 24.0f, Card.w, 20.0f);
	TextRender()->TextColor(0.98f, 0.96f, 0.90f, 1.0f);
	Ui()->DoLabel(&TitleRect, "SUNUCUYA BAĞLANILIYOR", 17.5f, TEXTALIGN_MC);

	// Header: Subtitle (Server address)
	CUIRect SubtitleRect(Card.x, Card.y + 47.0f, Card.w, 15.0f);
	TextRender()->TextColor(0.76f, 0.82f, 0.92f, 0.88f);
	Ui()->DoLabel(&SubtitleRect, pServerAddr, 11.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 3. Left Node (Player Tee Avatar & Nickname)
	const float NodeSize = 66.0f;
	const float NodeY = Card.y + 92.0f;
	CUIRect LeftNodeRect(Card.x + 40.0f, NodeY, NodeSize, NodeSize);

	CUIRect LeftGlow = LeftNodeRect;
	LeftGlow.Margin(-2.0f, &LeftGlow);
	LeftGlow.Draw(ColorRGBA(0.92f, 0.76f, 0.38f, 0.34f), IGraphics::CORNER_ALL, LeftGlow.w / 2.0f);

	LeftNodeRect.Draw(ColorRGBA(0.88f, 0.72f, 0.34f, 0.92f), IGraphics::CORNER_ALL, LeftNodeRect.w / 2.0f);

	CUIRect LeftInner;
	LeftNodeRect.Margin(2.0f, &LeftInner);
	LeftInner.Draw(ColorRGBA(0.055f, 0.068f, 0.115f, 0.98f), IGraphics::CORNER_ALL, LeftInner.w / 2.0f);

	// Live Player Tee inside circle (looking right)
	CTeeRenderInfo OwnSkinInfo;
	OwnSkinInfo.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	OwnSkinInfo.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	OwnSkinInfo.m_Size = 44.0f;
	vec2 TeeCenter(LeftInner.x + LeftInner.w / 2.0f, LeftInner.y + LeftInner.h / 2.0f + 1.0f);
	RenderTools()->RenderTee(CAnimState::GetIdle(), &OwnSkinInfo, EMOTE_NORMAL, vec2(1.0f, 0.0f), TeeCenter);

	// Player Nickname underneath
	CUIRect NickRect(LeftNodeRect.x - 20.0f, LeftNodeRect.y + LeftNodeRect.h + 8.0f, LeftNodeRect.w + 40.0f, 15.0f);
	TextRender()->TextColor(0.95f, 0.96f, 1.0f, 0.95f);
	Ui()->DoLabel(&NickRect, g_Config.m_PlayerName, 11.5f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 4. Right Node (Server Globe Icon & Server Address)
	CUIRect RightNodeRect(Card.x + Card.w - 40.0f - NodeSize, NodeY, NodeSize, NodeSize);

	CUIRect RightGlow = RightNodeRect;
	RightGlow.Margin(-2.0f, &RightGlow);
	RightGlow.Draw(ColorRGBA(0.84f, 0.90f, 1.0f, 0.34f), IGraphics::CORNER_ALL, RightGlow.w / 2.0f);

	RightNodeRect.Draw(ColorRGBA(0.92f, 0.76f, 0.38f, 0.92f), IGraphics::CORNER_ALL, RightNodeRect.w / 2.0f);

	CUIRect RightInner;
	RightNodeRect.Margin(2.0f, &RightInner);
	RightInner.Draw(ColorRGBA(0.055f, 0.068f, 0.115f, 0.98f), IGraphics::CORNER_ALL, RightInner.w / 2.0f);

	// Glowing Royal Gold Globe Icon
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
	TextRender()->TextColor(0.96f, 0.84f, 0.48f, 1.0f);
	Ui()->DoLabel(&RightInner, FontIcon::GLOBE, 29.0f, TEXTALIGN_MC);
	TextRender()->SetRenderFlags(0);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// Server address underneath
	CUIRect ServerAddrRect(RightNodeRect.x - 30.0f, RightNodeRect.y + RightNodeRect.h + 8.0f, RightNodeRect.w + 60.0f, 15.0f);
	SLabelProperties ServerAddrProps;
	ServerAddrProps.m_MaxWidth = ServerAddrRect.w;
	ServerAddrProps.m_EllipsisAtEnd = true;
	TextRender()->TextColor(0.78f, 0.83f, 0.93f, 0.90f);
	Ui()->DoLabel(&ServerAddrRect, pServerAddr, 10.5f, TEXTALIGN_MC, ServerAddrProps);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 5. Data Flow (Between LeftNode and RightNode)
	float StartX = LeftNodeRect.x + LeftNodeRect.w + 10.0f;
	float EndX = RightNodeRect.x - 10.0f;
	float CenterY = LeftNodeRect.y + LeftNodeRect.h / 2.0f;
	float FlowWidth = EndX - StartX;

	int64_t TimeVal = time_get();
	int64_t FreqVal = time_freq();
	float TimeSec = (float)(TimeVal % (FreqVal * 100)) / (float)FreqVal;

	// Luminous Falconia Gold beam line
	CUIRect BeamLine(StartX, CenterY - 1.0f, FlowWidth - 10.0f, 2.0f);
	BeamLine.Draw(ColorRGBA(0.94f, 0.78f, 0.40f, 0.90f), IGraphics::CORNER_ALL, 1.0f);

	// Gold Arrowhead pointing right
	CUIRect ArrowHead(EndX - 10.0f, CenterY - 9.0f, 10.0f, 18.0f);
	TextRender()->TextColor(0.98f, 0.86f, 0.50f, 0.95f);
	Ui()->DoLabel(&ArrowHead, ">", 14.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// Flowing Chevrons ">>" along beam
	float Phase = fmodf(TimeSec * 0.75f, 1.0f);
	for(int c = 0; c < 2; ++c)
	{
		float ChevOffset = fmodf(Phase + c * 0.50f, 1.0f);
		float ChevX = StartX + ChevOffset * (FlowWidth - 25.0f);
		float ChevAlpha = sinf(ChevOffset * 3.14159f);
		CUIRect ChevRect(ChevX, CenterY - 8.0f, 16.0f, 16.0f);
		ColorRGBA ChevCol = (c == 0) ? ColorRGBA(0.98f, 0.86f, 0.50f, ChevAlpha * 0.95f) : ColorRGBA(0.88f, 0.93f, 1.0f, ChevAlpha * 0.95f);
		TextRender()->TextColor(ChevCol.r, ChevCol.g, ChevCol.b, ChevCol.a);
		Ui()->DoLabel(&ChevRect, ">>", 11.0f, TEXTALIGN_MC);
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// Animated Celestial Data Dots (Above and Below Beam)
	const int DotCount = 12;
	float DotStep = (FlowWidth - 20.0f) / (float)DotCount;
	for(int i = 0; i < DotCount; ++i)
	{
		float DotX = StartX + 8.0f + i * DotStep;

		// Row A
		float DotPhaseA = sinf(TimeSec * 4.0f + i * 0.6f) * 0.5f + 0.5f;
		ColorRGBA DotColA = (i % 2 == 0) ? ColorRGBA(0.96f, 0.82f, 0.44f, 0.35f + DotPhaseA * 0.55f) : ColorRGBA(0.84f, 0.90f, 1.0f, 0.35f + DotPhaseA * 0.55f);
		CUIRect DotRectA(DotX, CenterY - 13.0f, 2.5f, 2.5f);
		DotRectA.Draw(DotColA, IGraphics::CORNER_ALL, 1.25f);

		// Row B
		float DotPhaseB = cosf(TimeSec * 5.0f + i * 0.5f) * 0.5f + 0.5f;
		ColorRGBA DotColB = (i % 3 == 0) ? ColorRGBA(1.0f, 0.90f, 0.60f, 0.30f + DotPhaseB * 0.60f) : ColorRGBA(0.76f, 0.62f, 0.28f, 0.30f + DotPhaseB * 0.60f);
		CUIRect DotRectB(DotX, CenterY - 7.0f, 2.5f, 2.5f);
		DotRectB.Draw(DotColB, IGraphics::CORNER_ALL, 1.25f);

		// Row C
		float DotPhaseC = sinf(TimeSec * 3.5f - i * 0.7f) * 0.5f + 0.5f;
		ColorRGBA DotColC = (i % 2 == 0) ? ColorRGBA(0.84f, 0.90f, 1.0f, 0.35f + DotPhaseC * 0.55f) : ColorRGBA(0.96f, 0.82f, 0.44f, 0.35f + DotPhaseC * 0.55f);
		CUIRect DotRectC(DotX, CenterY + 6.0f, 2.5f, 2.5f);
		DotRectC.Draw(DotColC, IGraphics::CORNER_ALL, 1.25f);

		// Row D
		float DotPhaseD = cosf(TimeSec * 4.5f - i * 0.6f) * 0.5f + 0.5f;
		ColorRGBA DotColD = (i % 3 == 0) ? ColorRGBA(0.95f, 0.97f, 1.0f, 0.30f + DotPhaseD * 0.60f) : ColorRGBA(0.72f, 0.58f, 0.26f, 0.30f + DotPhaseD * 0.60f);
		CUIRect DotRectD(DotX, CenterY + 12.0f, 2.5f, 2.5f);
		DotRectD.Draw(DotColD, IGraphics::CORNER_ALL, 1.25f);
	}

	// Flowing mini chevrons ">>>" below beam in celestial gold
	float SubChevOffset = fmodf(TimeSec * 0.5f + 0.25f, 1.0f);
	float SubChevX = StartX + 15.0f + SubChevOffset * (FlowWidth - 45.0f);
	float SubChevAlpha = sinf(SubChevOffset * 3.14159f) * 0.90f;
	CUIRect SubChevRect(SubChevX, CenterY + 14.0f, 24.0f, 12.0f);
	TextRender()->TextColor(0.96f, 0.82f, 0.44f, SubChevAlpha);
	Ui()->DoLabel(&SubChevRect, ">>>", 9.0f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 6. Status Text
	CUIRect StatusRect(Card.x + 20.0f, Card.y + 208.0f, Card.w - 40.0f, 16.0f);
	TextRender()->TextColor(0.84f, 0.88f, 0.96f, 0.92f);
	Ui()->DoLabel(&StatusRect, pStatusText, 11.5f, TEXTALIGN_MC);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	// 7. Progress Bar (Burnished Royal Gold -> Luminous Hawk Ivory-Gold Gradient)
	float BarW = 380.0f;
	float BarH = 5.5f;
	CUIRect BarTrack(Card.x + (Card.w - BarW) / 2.0f, Card.y + 232.0f, BarW, BarH);
	BarTrack.Draw(ColorRGBA(0.08f, 0.10f, 0.16f, 0.95f), IGraphics::CORNER_ALL, 2.75f);

	if(IsIndeterminate)
	{
		float SweepPhase = fmodf(TimeSec * 0.65f, 1.0f);
		float PulseW = BarTrack.w * 0.40f;
		float StartSweepX = BarTrack.x + SweepPhase * (BarTrack.w + PulseW) - PulseW;
		float ClipLeft = maximum(BarTrack.x, StartSweepX);
		float ClipRight = minimum(BarTrack.x + BarTrack.w, StartSweepX + PulseW);
		if(ClipRight > ClipLeft)
		{
			const int NumSlices = 16;
			float SliceW = (ClipRight - ClipLeft) / (float)NumSlices;
			for(int s = 0; s < NumSlices; ++s)
			{
				float SliceX = ClipLeft + s * SliceW;
				float RelPos = std::clamp((SliceX - BarTrack.x) / BarTrack.w, 0.0f, 1.0f);
				ColorRGBA GradCol(
					std::lerp(0.74f, 1.0f, RelPos),
					std::lerp(0.58f, 0.90f, RelPos),
					std::lerp(0.24f, 0.58f, RelPos),
					0.95f
				);
				CUIRect Slice(SliceX, BarTrack.y, SliceW + 0.5f, BarTrack.h);
				Slice.Draw(GradCol, IGraphics::CORNER_NONE, 0.0f);
			}
		}
	}
	else
	{
		float FilledW = std::clamp(Progress, 0.0f, 1.0f) * BarTrack.w;
		if(FilledW > 1.0f)
		{
			const int NumSlices = 24;
			float SliceW = FilledW / (float)NumSlices;
			for(int s = 0; s < NumSlices; ++s)
			{
				float SliceX = BarTrack.x + s * SliceW;
				float RelPos = std::clamp((SliceX - BarTrack.x) / BarTrack.w, 0.0f, 1.0f);
				ColorRGBA GradCol(
					std::lerp(0.74f, 1.0f, RelPos),
					std::lerp(0.58f, 0.90f, RelPos),
					std::lerp(0.24f, 0.58f, RelPos),
					0.95f
				);
				int Corners = (s == 0) ? IGraphics::CORNER_L : ((s == NumSlices - 1) ? IGraphics::CORNER_R : IGraphics::CORNER_NONE);
				CUIRect Slice(SliceX, BarTrack.y, SliceW + 0.5f, BarTrack.h);
				Slice.Draw(GradCol, Corners, 2.75f);
			}
		}
	}

	// 8. Cancel Button
	float BtnW = 145.0f;
	float BtnH = 28.0f;
	CUIRect CancelBtn(Card.x + (Card.w - BtnW) / 2.0f, Card.y + 258.0f, BtnW, BtnH);

	bool Hovered = Ui()->MouseInside(&CancelBtn);
	ColorRGBA BtnBg = Hovered ? ColorRGBA(0.88f, 0.72f, 0.34f, 1.0f) : ColorRGBA(0.72f, 0.56f, 0.22f, 0.95f);
	CancelBtn.Draw(BtnBg, IGraphics::CORNER_ALL, 6.0f);

	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	Ui()->DoLabel(&CancelBtn, "✕ İptal (ESC)", 11.5f, TEXTALIGN_MC);

	static CButtonContainer s_BtnCancel;
	if((Ui()->DoButtonLogic(&s_BtnCancel, 0, &CancelBtn, BUTTONFLAG_LEFT) & 1) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
	{
		Client()->Disconnect();
		Ui()->SetActiveItem(nullptr);
		RefreshBrowserTab(true);
	}
}

void CMenus::RenderPopupConnecting(CUIRect Screen)
{
	char aMaskedAddr[NETADDR_MAXSTRSIZE];
	const char *pServerAddr = GameClient()->m_WnklClient.MaskServerAddress(Client()->ConnectAddressString(), aMaskedAddr, sizeof(aMaskedAddr));
	if(!pServerAddr || pServerAddr[0] == '\0')
		pServerAddr = "127.0.0.1:8303";

	const char *pStatus = "Bağlantı kuruluyor...";
	if(time_get() - Client()->StateStartTime() > time_freq())
	{
		switch(Client()->UdpConnectivity(Client()->ConnectNetTypes()))
		{
		case IClient::CONNECTIVITY_UNKNOWN:
			break;
		case IClient::CONNECTIVITY_CHECKING:
			pStatus = "UDP bağlantısı kontrol ediliyor…";
			break;
		case IClient::CONNECTIVITY_UNREACHABLE:
			pStatus = "UDP filtrelenmiş olabilir.";
			break;
		case IClient::CONNECTIVITY_DIFFERING_UDP_TCP_IP_ADDRESSES:
			pStatus = "Farklı UDP ve TCP IP adresleri algılandı.";
			break;
		case IClient::CONNECTIVITY_REACHABLE:
			pStatus = "Sunucudan yanıt bekleniyor...";
			break;
		}
	}

	RenderWnklServerConnectingCard(Screen, pStatus, 0.0f, true, pServerAddr);
}

void CMenus::RenderPopupLoading(CUIRect Screen)
{
	char aMaskedAddr[NETADDR_MAXSTRSIZE];
	const char *pServerAddr = GameClient()->m_WnklClient.MaskServerAddress(Client()->ConnectAddressString(), aMaskedAddr, sizeof(aMaskedAddr));
	if(!pServerAddr || pServerAddr[0] == '\0')
		pServerAddr = "127.0.0.1:8303";

	char aStatus[256];
	float Progress = 0.0f;
	bool IsIndeterminate = true;

	if(Client()->MapDownloadTotalsize() > 0)
	{
		const int64_t Now = time_get();
		if(Now - m_DownloadLastCheckTime >= time_freq())
		{
			if(m_DownloadLastCheckSize > Client()->MapDownloadAmount())
			{
				m_DownloadLastCheckSize = 0;
			}

			const float Diff = (Client()->MapDownloadAmount() - m_DownloadLastCheckSize) / ((int)((Now - m_DownloadLastCheckTime) / time_freq()));
			const float StartDiff = m_DownloadLastCheckSize - 0.0f;
			if(StartDiff + Diff > 0.0f)
				m_DownloadSpeed = (Diff / (StartDiff + Diff)) * (Diff / 1.0f) + (StartDiff / (Diff + StartDiff)) * m_DownloadSpeed;
			else
				m_DownloadSpeed = 0.0f;
			m_DownloadLastCheckTime = Now;
			m_DownloadLastCheckSize = Client()->MapDownloadAmount();
		}

		Progress = Client()->MapDownloadAmount() / (float)Client()->MapDownloadTotalsize();
		IsIndeterminate = false;

		str_format(aStatus, sizeof(aStatus), "Harita İndiriliyor: %s  (%d/%d KiB, %.1f KiB/s)",
			Client()->MapDownloadName(),
			Client()->MapDownloadAmount() / 1024,
			Client()->MapDownloadTotalsize() / 1024,
			m_DownloadSpeed / 1024.0f);
	}
	else
	{
		switch(Client()->LoadingStateDetail())
		{
		case IClient::LOADING_STATE_DETAIL_INITIAL:
			str_copy(aStatus, "Oyun bilgileri alınıyor...", sizeof(aStatus));
			break;
		case IClient::LOADING_STATE_DETAIL_LOADING_MAP:
			str_copy(aStatus, "Harita dosyası yükleniyor...", sizeof(aStatus));
			break;
		case IClient::LOADING_STATE_DETAIL_LOADING_DEMO:
			str_copy(aStatus, "Demo dosyası yükleniyor...", sizeof(aStatus));
			break;
		case IClient::LOADING_STATE_DETAIL_SENDING_READY:
			str_copy(aStatus, "Oyuna katılma isteği gönderiliyor...", sizeof(aStatus));
			break;
		case IClient::LOADING_STATE_DETAIL_GETTING_READY:
			str_copy(aStatus, "İstemci bilgileri senkronize ediliyor...", sizeof(aStatus));
			break;
		default:
			str_copy(aStatus, "Hazırlanıyor...", sizeof(aStatus));
			break;
		}
	}

	RenderWnklServerConnectingCard(Screen, aStatus, Progress, IsIndeterminate, pServerAddr);
}

#if defined(CONF_VIDEORECORDER)
void CMenus::PopupConfirmDemoReplaceVideo()
{
	char aBuf[IO_MAX_PATH_LENGTH];
	str_format(aBuf, sizeof(aBuf), "%s/%s.demo", m_aCurrentDemoFolder, m_aCurrentDemoSelectionName);
	char aVideoName[IO_MAX_PATH_LENGTH];
	str_copy(aVideoName, m_DemoRenderInput.GetString());
	const char *pError = Client()->DemoPlayer_Render(aBuf, m_DemolistStorageType, aVideoName, m_Speed, m_StartPaused);
	m_Speed = DEMO_SPEED_INDEX_DEFAULT;
	m_StartPaused = false;
	m_LastPauseChange = -1.0f;
	m_LastSpeedChange = -1.0f;
	if(pError)
	{
		m_DemoRenderInput.Clear();
		PopupMessage(Localize("Error loading demo"), pError, Localize("Ok"));
	}
}
#endif

void CMenus::RenderThemeSelection(CUIRect MainView)
{
	auto &BackgroundMgr = GameClient()->m_WnklModClient.m_Background;
	BackgroundMgr.AutoRefresh();
	const std::vector<std::string> &vCustomBgs = BackgroundMgr.GetFiles();
	const std::vector<CTheme> &vThemes = GameClient()->m_MenuBackground.GetThemes();

	const int NumCustom = (int)vCustomBgs.size();
	const int TotalItems = NumCustom + (int)vThemes.size();

	int SelectedIdx = -1;
	if(g_Config.m_WnklBackground[0] != '\0')
	{
		for(int i = 0; i < NumCustom; i++)
		{
			if(str_comp(vCustomBgs[i].c_str(), g_Config.m_WnklBackground) == 0)
			{
				SelectedIdx = i;
				break;
			}
		}
	}
	if(SelectedIdx < 0)
	{
		for(int i = 0; i < (int)vThemes.size(); i++)
		{
			if(str_comp(vThemes[i].m_Name.c_str(), g_Config.m_ClMenuMap) == 0)
			{
				SelectedIdx = NumCustom + i;
				break;
			}
		}
	}
	const int OldSelected = SelectedIdx;

	static std::vector<int> s_vCustomThemeIds;
	if((int)s_vCustomThemeIds.size() < NumCustom)
		s_vCustomThemeIds.resize(NumCustom);

	static CListBox s_ListBox;
	s_ListBox.DoHeader(&MainView, Localize("Theme"), 20.0f);
	s_ListBox.DoStart(20.0f, TotalItems, 1, 3, SelectedIdx);

	for(int i = 0; i < NumCustom; i++)
	{
		const CListboxItem Item = s_ListBox.DoNextItem(&s_vCustomThemeIds[i], i == SelectedIdx);
		if(!Item.m_Visible)
			continue;

		CUIRect Icon, Label;
		Item.m_Rect.VSplitLeft(Item.m_Rect.h * 2.0f, &Icon, &Label);
		Icon.VMargin(10.0f, &Icon);
		Icon.HMargin(4.0f, &Icon);
		Icon.Draw(ColorRGBA(0.84f, 0.68f, 0.32f, 0.95f), IGraphics::CORNER_ALL, 3.0f);

		char aName[256];
		str_format(aName, sizeof(aName), "[Özel] %s", vCustomBgs[i].c_str());
		if(i == SelectedIdx)
			TextRender()->TextColor(0.98f, 0.86f, 0.50f, 1.0f);
		Ui()->DoLabel(&Label, aName, 16.0f * CUi::ms_FontmodHeight, TEXTALIGN_ML);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	for(int i = 0; i < (int)vThemes.size(); i++)
	{
		const CTheme &Theme = vThemes[i];
		const int ListIdx = NumCustom + i;
		const CListboxItem Item = s_ListBox.DoNextItem(&Theme.m_Name, ListIdx == SelectedIdx);

		if(!Item.m_Visible)
			continue;

		CUIRect Icon, Label;
		Item.m_Rect.VSplitLeft(Item.m_Rect.h * 2.0f, &Icon, &Label);

		// draw icon if it exists
		if(Theme.m_IconTexture.IsValid())
		{
			Icon.VMargin(6.0f, &Icon);
			Icon.HMargin(3.0f, &Icon);
			Graphics()->TextureSet(Theme.m_IconTexture);
			Graphics()->QuadsBegin();
			Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
			IGraphics::CQuadItem QuadItem(Icon.x, Icon.y, Icon.w, Icon.h);
			Graphics()->QuadsDrawTL(&QuadItem, 1);
			Graphics()->QuadsEnd();
		}

		char aName[128];
		if(Theme.m_Name.empty())
			str_copy(aName, "(none)");
		else if(str_comp(Theme.m_Name.c_str(), "auto") == 0)
			str_copy(aName, "(seasons)");
		else if(str_comp(Theme.m_Name.c_str(), "rand") == 0)
			str_copy(aName, "(random)");
		else if(Theme.m_HasDay && Theme.m_HasNight)
			str_copy(aName, Theme.m_Name.c_str());
		else if(Theme.m_HasDay && !Theme.m_HasNight)
			str_format(aName, sizeof(aName), "%s (day)", Theme.m_Name.c_str());
		else if(!Theme.m_HasDay && Theme.m_HasNight)
			str_format(aName, sizeof(aName), "%s (night)", Theme.m_Name.c_str());
		else // generic
			str_copy(aName, Theme.m_Name.c_str());

		Ui()->DoLabel(&Label, aName, 16.0f * CUi::ms_FontmodHeight, TEXTALIGN_ML);
	}

	SelectedIdx = s_ListBox.DoEnd();

	if(OldSelected != SelectedIdx && SelectedIdx >= 0 && SelectedIdx < TotalItems)
	{
		if(SelectedIdx < NumCustom)
		{
			const std::string &Filename = vCustomBgs[SelectedIdx];
			if(BackgroundMgr.LoadBackground(Filename.c_str()))
			{
				str_copy(g_Config.m_WnklBackground, Filename.c_str(), sizeof(g_Config.m_WnklBackground));
				GameClient()->ConfigManager()->Save();
			}
		}
		else
		{
			g_Config.m_WnklBackground[0] = '\0';
			BackgroundMgr.Unload();
			const CTheme &Theme = vThemes[SelectedIdx - NumCustom];
			str_copy(g_Config.m_ClMenuMap, Theme.m_Name.c_str());
			GameClient()->m_MenuBackground.LoadMenuBackground(Theme.m_HasDay, Theme.m_HasNight);
			GameClient()->ConfigManager()->Save();
		}
	}
}

void CMenus::SetActive(bool Active)
{
	if(Active != m_MenuActive)
	{
		Ui()->SetHotItem(nullptr);
		Ui()->SetActiveItem(nullptr);
		Ui()->ClosePopupMenus();
	}
	m_MenuActive = Active;
	if(!m_MenuActive)
	{
		if(m_GamePage == PAGE_SETTINGS)
			m_GamePage = PAGE_GAME;
		if(m_NeedSendinfo)
		{
			GameClient()->SendInfo(false);
			m_NeedSendinfo = false;
		}

		if(m_NeedSendDummyinfo)
		{
			GameClient()->SendDummyInfo(false);
			m_NeedSendDummyinfo = false;
		}

		if(Client()->State() == IClient::STATE_ONLINE)
		{
			GameClient()->OnRelease();
		}
	}
	else if(Client()->State() == IClient::STATE_DEMOPLAYBACK)
	{
		GameClient()->OnRelease();
	}
}

void CMenus::OnReset()
{
}

void CMenus::OnShutdown()
{
	m_CommunityIcons.Shutdown();
	UnloadMenuImages();
	UnloadCustomItems();
	Graphics()->UnloadTexture(&m_TextureBlob);
	if(m_WnklLoadingLogo.IsValid())
		Graphics()->UnloadTexture(&m_WnklLoadingLogo);
	Graphics()->DeleteQuadContainer(m_DirectionQuadContainerIndex);
}

bool CMenus::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!m_MenuActive)
		return false;

	Ui()->ConvertMouseMove(&x, &y, CursorType);
	Ui()->OnCursorMove(x, y);

	return true;
}

bool CMenus::OnInput(const IInput::CEvent &Event)
{
	// Escape key is always handled to activate/deactivate menu
	if((Event.m_Flags & IInput::FLAG_PRESS && Event.m_Key == KEY_ESCAPE) || IsActive())
	{
		Ui()->OnInput(Event);
		return true;
	}
	return false;
}

void CMenus::OnStateChange(int NewState, int OldState)
{
	// reset active item
	Ui()->SetActiveItem(nullptr);

	if(OldState == IClient::STATE_ONLINE || OldState == IClient::STATE_OFFLINE)
		TextRender()->DeleteTextContainer(m_MotdTextContainerIndex);

	if(NewState == IClient::STATE_OFFLINE)
	{
		if(OldState >= IClient::STATE_ONLINE && NewState < IClient::STATE_QUITTING)
			UpdateMusicState();
		m_Popup = POPUP_NONE;
		if(Client()->ErrorString() && Client()->ErrorString()[0] != 0)
		{
			if(str_find(Client()->ErrorString(), "password"))
			{
				m_Popup = POPUP_PASSWORD;
				m_PasswordInput.SelectAll();
				Ui()->SetActiveItem(&m_PasswordInput);
			}
			else
				m_Popup = POPUP_DISCONNECTED;
		}
	}
	else if(NewState == IClient::STATE_LOADING)
	{
		m_DownloadLastCheckTime = time_get();
		m_DownloadLastCheckSize = 0;
		m_DownloadSpeed = 0.0f;
	}
	else if(NewState == IClient::STATE_ONLINE || NewState == IClient::STATE_DEMOPLAYBACK)
	{
		if(m_Popup != POPUP_WARNING)
		{
			m_Popup = POPUP_NONE;
			SetActive(false);
		}
	}
}

void CMenus::OnWindowResize()
{
	TextRender()->DeleteTextContainer(m_MotdTextContainerIndex);
}

void CMenus::OnRender()
{
	const bool MenuActive = IsActive();
	const float MenuScale = MenuActive ? g_Config.m_WnklUiScale / 100.0f : 1.0f;
	Ui()->SetScreenMode(MenuActive, MenuScale);

	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		SetActive(true);

	if(Client()->State() == IClient::STATE_ONLINE && GameClient()->m_ServerMode == CGameClient::SERVERMODE_PUREMOD)
	{
		Client()->Disconnect();
		SetActive(true);
		PopupMessage(Localize("Disconnected"), Localize("The server is running a non-standard tuning on a pure game type."), Localize("Ok"));
	}

	if(!IsActive())
	{
		if(Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
		{
			SetActive(true);
		}
		else if(Client()->State() != IClient::STATE_DEMOPLAYBACK)
		{
			Ui()->ClearHotkeys();
			return;
		}
	}

	Ui()->SetScreenMode(IsActive(), IsActive() ? g_Config.m_WnklUiScale / 100.0f : 1.0f);

	Ui()->StartCheck();
	UpdateColors();

	Ui()->Update();

	Render();

	if(IsActive())
	{
		RenderTools()->RenderCursor(Ui()->MousePos(), 24.0f);
	}

	// render debug information
	if(g_Config.m_Debug)
		Ui()->DebugRender(2.0f, Ui()->Screen()->h - 12.0f);

	if(Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
		SetActive(false);

	Ui()->FinishCheck();
	Ui()->ClearHotkeys();
}

void CMenus::UpdateColors()
{
	ms_GuiColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true));

	ms_ColorTabbarInactiveOutgame = ColorRGBA(0.095f, 0.115f, 0.180f, 0.90f);
	ms_ColorTabbarActiveOutgame = ColorRGBA(0.045f, 0.055f, 0.095f, 0.98f);
	ms_ColorTabbarHoverOutgame = ColorRGBA(0.22f, 0.27f, 0.40f, 0.92f);

	ms_ColorTabbarInactiveIngame = ColorRGBA(0.095f, 0.115f, 0.180f, 0.90f);
	ms_ColorTabbarActiveIngame = ColorRGBA(0.045f, 0.055f, 0.095f, 0.98f);
	ms_ColorTabbarHoverIngame = ColorRGBA(0.22f, 0.27f, 0.40f, 0.92f);
}

void CMenus::RenderBackground()
{
	Graphics()->BlendNormal();

	const float ScreenHeight = 300.0f;
	const float ScreenWidth = ScreenHeight * ((float)Graphics()->WindowWidth() / (float)maximum(Graphics()->WindowHeight(), 1));
	Graphics()->MapScreen(0.0f, 0.0f, ScreenWidth, ScreenHeight);

	// render Falconia deep midnight celestial sapphire background
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.032f, 0.042f, 0.075f, 1.0f);
	const IGraphics::CQuadItem BackgroundQuadItem = IGraphics::CQuadItem(0, 0, ScreenWidth, ScreenHeight);
	Graphics()->QuadsDrawTL(&BackgroundQuadItem, 1);
	Graphics()->QuadsEnd();

	// render the tiles
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.045f);
	const float Size = 15.0f;
	const float OffsetTime = std::fmod(Client()->GlobalTime() * 0.15f, 2.0f);
	IGraphics::CQuadItem aCheckerItems[64];
	size_t NumCheckerItems = 0;
	const int NumItemsWidth = std::ceil(ScreenWidth / Size);
	const int NumItemsHeight = std::ceil(ScreenHeight / Size);
	for(int y = -2; y < NumItemsHeight; y++)
	{
		for(int x = 0; x < NumItemsWidth + 4; x += 2)
		{
			aCheckerItems[NumCheckerItems] = IGraphics::CQuadItem((x - 2 * OffsetTime + (y & 1)) * Size, (y + OffsetTime) * Size, Size, Size);
			NumCheckerItems++;
			if(NumCheckerItems == std::size(aCheckerItems))
			{
				Graphics()->QuadsDrawTL(aCheckerItems, NumCheckerItems);
				NumCheckerItems = 0;
			}
		}
	}
	if(NumCheckerItems != 0)
		Graphics()->QuadsDrawTL(aCheckerItems, NumCheckerItems);
	Graphics()->QuadsEnd();

	// render border fade
	Graphics()->TextureSet(m_TextureBlob);
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	const IGraphics::CQuadItem BlobQuadItem = IGraphics::CQuadItem(-100, -100, ScreenWidth + 200, ScreenHeight + 200);
	Graphics()->QuadsDrawTL(&BlobQuadItem, 1);
	Graphics()->QuadsEnd();

	// restore screen
	Ui()->MapScreen();
}

int CMenus::DoButton_CheckBox_Tristate(const void *pId, const char *pText, TRISTATE Checked, const CUIRect *pRect)
{
	switch(Checked)
	{
	case TRISTATE::NONE:
		return DoButton_CheckBox_Common(pId, pText, "", pRect, BUTTONFLAG_LEFT);
	case TRISTATE::SOME:
		return DoButton_CheckBox_Common(pId, pText, "O", pRect, BUTTONFLAG_LEFT);
	case TRISTATE::ALL:
		return DoButton_CheckBox_Common(pId, pText, "X", pRect, BUTTONFLAG_LEFT);
	default:
		dbg_assert_failed("Invalid tristate. Checked: %d", static_cast<int>(Checked));
	}
}

int CMenus::MenuImageScan(const char *pName, int IsDir, int DirType, void *pUser)
{
	const char *pExtension = ".png";
	CMenuImage MenuImage;
	CMenus *pSelf = static_cast<CMenus *>(pUser);
	if(IsDir || !str_endswith(pName, pExtension) || str_length(pName) - str_length(pExtension) >= (int)sizeof(MenuImage.m_aName))
		return 0;

	char aPath[IO_MAX_PATH_LENGTH];
	str_format(aPath, sizeof(aPath), "menuimages/%s", pName);

	CImageInfo Info;
	if(!pSelf->Graphics()->LoadPng(Info, aPath, DirType))
	{
		char aError[IO_MAX_PATH_LENGTH + 64];
		str_format(aError, sizeof(aError), "Failed to load menu image from '%s'", aPath);
		pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_ADDINFO, "menus", aError);
		return 0;
	}
	if(Info.m_Format != CImageInfo::FORMAT_RGBA)
	{
		Info.Free();
		char aError[IO_MAX_PATH_LENGTH + 64];
		str_format(aError, sizeof(aError), "Failed to load menu image from '%s': must be an RGBA image", aPath);
		pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_ADDINFO, "menus", aError);
		return 0;
	}

	MenuImage.m_OrgTexture = pSelf->Graphics()->LoadTextureRaw(Info, 0, aPath);

	ConvertToGrayscale(Info);
	MenuImage.m_GreyTexture = pSelf->Graphics()->LoadTextureRawMove(Info, 0, aPath);

	str_truncate(MenuImage.m_aName, sizeof(MenuImage.m_aName), pName, str_length(pName) - str_length(pExtension));
	pSelf->m_vMenuImages.push_back(MenuImage);

	pSelf->RenderLoading(WNKLLocalize("Loading Falconia"), Localize("Loading menu images"), 0);

	return 0;
}

const CMenus::CMenuImage *CMenus::FindMenuImage(const char *pName)
{
	for(auto &Image : m_vMenuImages)
		if(str_comp(Image.m_aName, pName) == 0)
			return &Image;
	return nullptr;
}

void CMenus::BeginPageTransition(SPageTransitionState &State, int Page, const CUIRect &ClipRect, CUIRect &RenderRect)
{
	const auto Now = time_get_nanoseconds();
	if(State.m_Page != Page)
	{
		State.m_PreviousPage = State.m_Page;
		State.m_Direction = State.m_PreviousPage == -1 || State.m_PreviousPage <= Page ? 1 : -1;
		State.m_Page = Page;
		State.m_StartTime = Now;
	}

	RenderRect = ClipRect;
	if(State.m_StartTime == std::chrono::nanoseconds::zero())
	{
		Ui()->SetTransitionAlpha(1.0f);
		CUIRect::SetGlobalAlpha(1.0f);
		Ui()->ClipEnable(&ClipRect);
		return;
	}

	constexpr auto Duration = std::chrono::milliseconds(110);
	const float RawProgress = std::clamp(std::chrono::duration<float>(Now - State.m_StartTime).count() / std::chrono::duration<float>(Duration).count(), 0.0f, 1.0f);
	const float SmoothProgress = RawProgress * RawProgress * (3.0f - 2.0f * RawProgress);
	const float ContentAlpha = 0.90f + SmoothProgress * 0.10f;
	Ui()->SetTransitionAlpha(ContentAlpha);
	CUIRect::SetGlobalAlpha(ContentAlpha);
	Ui()->ClipEnable(&ClipRect);
}

void CMenus::EndPageTransition()
{
	Ui()->ClipDisable();
	Ui()->SetTransitionAlpha(1.0f);
	CUIRect::SetGlobalAlpha(1.0f);
}

void CMenus::SetMenuPage(int NewPage)
{
	const int OldPage = m_MenuPage;
	m_MenuPage = NewPage;
	if(NewPage >= PAGE_INTERNET && NewPage <= PAGE_FAVORITE_COMMUNITY_5)
	{
		g_Config.m_UiPage = NewPage;
		bool ForceRefresh = false;
		if(m_ForceRefreshLanPage && NewPage == PAGE_LAN)
		{
			ForceRefresh = true;
			m_ForceRefreshLanPage = false;
		}
		if(OldPage != NewPage || ForceRefresh)
		{
			RefreshBrowserTab(ForceRefresh);
		}
	}
}

void CMenus::RefreshBrowserTab(bool Force)
{
	if(g_Config.m_UiPage >= PAGE_INTERNET && g_Config.m_UiPage <= PAGE_FAVORITE_COMMUNITY_5)
	{
		m_LastBrowserAutoRefreshPage = g_Config.m_UiPage;
		m_LastBrowserAutoRefresh = time_get_nanoseconds();
	}

	if(g_Config.m_UiPage == PAGE_INTERNET)
	{
		if(Force || ServerBrowser()->GetCurrentType() != IServerBrowser::TYPE_INTERNET)
		{
			if(Force || ServerBrowser()->GetCurrentType() == IServerBrowser::TYPE_LAN)
			{
				Client()->RequestDDNetInfo();
			}
			ServerBrowser()->Refresh(IServerBrowser::TYPE_INTERNET);
			UpdateCommunityCache(true);
		}
	}
	else if(g_Config.m_UiPage == PAGE_LAN)
	{
		if(Force || ServerBrowser()->GetCurrentType() != IServerBrowser::TYPE_LAN)
		{
			ServerBrowser()->Refresh(IServerBrowser::TYPE_LAN);
			UpdateCommunityCache(true);
		}
	}
	else if(g_Config.m_UiPage == PAGE_FAVORITES)
	{
		if(Force || ServerBrowser()->GetCurrentType() != IServerBrowser::TYPE_FAVORITES)
		{
			if(Force || ServerBrowser()->GetCurrentType() == IServerBrowser::TYPE_LAN)
			{
				Client()->RequestDDNetInfo();
			}
			ServerBrowser()->Refresh(IServerBrowser::TYPE_FAVORITES);
			UpdateCommunityCache(true);
		}
	}
	else if(g_Config.m_UiPage >= PAGE_FAVORITE_COMMUNITY_1 && g_Config.m_UiPage <= PAGE_FAVORITE_COMMUNITY_5)
	{
		const int BrowserType = g_Config.m_UiPage - PAGE_FAVORITE_COMMUNITY_1 + IServerBrowser::TYPE_FAVORITE_COMMUNITY_1;
		if(Force || ServerBrowser()->GetCurrentType() != BrowserType)
		{
			if(Force || ServerBrowser()->GetCurrentType() == IServerBrowser::TYPE_LAN)
			{
				Client()->RequestDDNetInfo();
			}
			ServerBrowser()->Refresh(BrowserType);
			UpdateCommunityCache(true);
		}
	}
}

void CMenus::ForceRefreshLanPage()
{
	m_ForceRefreshLanPage = true;
}

void CMenus::SetShowStart(bool ShowStart)
{
	m_ShowStart = ShowStart;
}

void CMenus::ShowQuitPopup()
{
	SetActive(true);
	m_Popup = POPUP_QUIT;
}

bool CMenus::ShouldConfirmQuit() const
{
	return g_Config.m_WnklAntiQuit ||
	       GameClient()->Editor()->HasUnsavedData() ||
	       (GameClient()->CurrentRaceTime() / 60 >= g_Config.m_ClConfirmQuitTime && g_Config.m_ClConfirmQuitTime >= 0) ||
	       m_MenusIngameTouchControls.UnsavedChanges() ||
	       GameClient()->m_TouchControls.HasEditingChanges();
}

void CMenus::RequestQuit()
{
	if(ShouldConfirmQuit())
		ShowQuitPopup();
	else
		Client()->Quit();
}

void CMenus::JoinTutorial()
{
	m_JoinTutorial.m_Queued = true;
	m_JoinTutorial.m_Status = CJoinTutorial::EStatus::REFRESHING;
	m_JoinTutorial.m_TryRefresh = false;
	m_JoinTutorial.m_TriedRefresh = false;
	m_JoinTutorial.m_LocalServerState = CJoinTutorial::ELocalServerState::NOT_TRIED;
	m_JoinTutorial.m_StateChange = time_get_nanoseconds();
}
