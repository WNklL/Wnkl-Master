#include "wnkl_visuals.h"

#include <base/system.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/render.h>

#include <algorithm>
#include <cmath>

CWnklModVisuals::CWnklModVisuals() = default;

void CWnklModVisuals::Init(CGameClient *pClient)
{
	m_pClient = pClient;
	Reset();
}

void CWnklModVisuals::Reset()
{
	m_HudEditorActive = false;
	m_CardDragging = false;
	m_CardDragOffset = vec2(0.0f, 0.0f);
	m_ResizeCorner = -1;
	m_MouseDownLast = false;
}

void CWnklModVisuals::ActivateHudEditor()
{
	m_HudEditorActive = true;
	m_CardDragging = false;
	m_ResizeCorner = -1;
	m_MouseDownLast = false;
}

void CWnklModVisuals::DeactivateHudEditor()
{
	m_HudEditorActive = false;
	m_CardDragging = false;
	m_ResizeCorner = -1;
	m_MouseDownLast = false;
}

void CWnklModVisuals::ToggleHudEditor()
{
	if(IsHudEditorActive())
		DeactivateHudEditor();
	else
		ActivateHudEditor();
}

bool CWnklModVisuals::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!IsHudEditorActive() || !m_pClient)
		return false;

	m_pClient->Ui()->ConvertMouseMove(&x, &y, CursorType);
	m_pClient->Ui()->OnCursorMove(x, y);
	return true;
}

bool CWnklModVisuals::OnInput(const IInput::CEvent &Event)
{
	if(!m_pClient || !IsHudEditorActive())
		return false;

	if((Event.m_Flags & IInput::FLAG_PRESS) != 0)
	{
		if(Event.m_Key == KEY_ESCAPE)
		{
			DeactivateHudEditor();
			return true;
		}
		else if(Event.m_Key == KEY_LEFT)
		{
			g_Config.m_WnklModKeystrokesX = std::clamp(g_Config.m_WnklModKeystrokesX - 1, 0, 100);
			return true;
		}
		else if(Event.m_Key == KEY_RIGHT)
		{
			g_Config.m_WnklModKeystrokesX = std::clamp(g_Config.m_WnklModKeystrokesX + 1, 0, 100);
			return true;
		}
		else if(Event.m_Key == KEY_UP)
		{
			g_Config.m_WnklModKeystrokesY = std::clamp(g_Config.m_WnklModKeystrokesY - 1, 0, 100);
			return true;
		}
		else if(Event.m_Key == KEY_DOWN)
		{
			g_Config.m_WnklModKeystrokesY = std::clamp(g_Config.m_WnklModKeystrokesY + 1, 0, 100);
			return true;
		}
		else if(Event.m_Key == KEY_EQUALS || Event.m_Key == KEY_KP_PLUS)
		{
			g_Config.m_WnklModKeystrokesScale = std::clamp(g_Config.m_WnklModKeystrokesScale + 5, 30, 250);
			return true;
		}
		else if(Event.m_Key == KEY_MINUS || Event.m_Key == KEY_KP_MINUS)
		{
			g_Config.m_WnklModKeystrokesScale = std::clamp(g_Config.m_WnklModKeystrokesScale - 5, 30, 250);
			return true;
		}
		else if(Event.m_Key == KEY_R)
		{
			g_Config.m_WnklModKeystrokesX = 85;
			g_Config.m_WnklModKeystrokesY = 75;
			g_Config.m_WnklModKeystrokesScale = 100;
			return true;
		}
	}

	if(Event.m_Key == KEY_MOUSE_WHEEL_UP)
	{
		g_Config.m_WnklModKeystrokesScale = std::clamp(g_Config.m_WnklModKeystrokesScale + 5, 30, 250);
		return true;
	}
	else if(Event.m_Key == KEY_MOUSE_WHEEL_DOWN)
	{
		g_Config.m_WnklModKeystrokesScale = std::clamp(g_Config.m_WnklModKeystrokesScale - 5, 30, 250);
		return true;
	}

	return true;
}

void CWnklModVisuals::OnRender()
{
	if(!m_pClient || !IsHudEditorActive())
		return;

	if(m_pClient->Client()->State() != IClient::STATE_ONLINE && m_pClient->Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	const float ScreenH = 300.0f;
	const float ScreenW = ScreenH * m_pClient->Graphics()->ScreenAspect();
	m_pClient->Graphics()->MapScreen(0.0f, 0.0f, ScreenW, ScreenH);

	vec2 UiMouse = m_pClient->Ui()->MousePos();
	const CUIRect *pUiScreen = m_pClient->Ui()->Screen();
	vec2 MousePos(0.0f, 0.0f);
	if(pUiScreen && pUiScreen->w > 0.0f && pUiScreen->h > 0.0f)
	{
		MousePos.x = (UiMouse.x / pUiScreen->w) * ScreenW;
		MousePos.y = (UiMouse.y / pUiScreen->h) * ScreenH;
	}

	RenderHudEditorOverlay(ScreenW, ScreenH, MousePos);
	m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}

void CWnklModVisuals::RenderHudEditorOverlay(float ScreenW, float ScreenH, vec2 MousePos)
{
	const bool LeftDown = m_pClient->Input()->KeyIsPressed(KEY_MOUSE_1);
	const bool LeftClicked = LeftDown && !m_MouseDownLast;

	const ColorRGBA AccentCol(0.92f, 0.76f, 0.36f, 1.0f);

	// 1. Top Navigation Toolbar
	const float BarH = 17.0f;
	const float BarW = ScreenW - 16.0f;
	const float BarX = 8.0f;
	const float BarY = 4.0f;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->DrawRect(BarX - 0.5f, BarY - 0.5f, BarW + 1.0f, BarH + 1.0f, ColorRGBA(AccentCol.r, AccentCol.g, AccentCol.b, 0.35f), IGraphics::CORNER_ALL, 4.5f);
	m_pClient->Graphics()->DrawRect(BarX, BarY, BarW, BarH, ColorRGBA(0.05f, 0.07f, 0.12f, 0.95f), IGraphics::CORNER_ALL, 4.0f);

	const char *pTitle = "KEYSTROKES HUD DUZENLEYICI";
	const float TitleFont = 4.0f;
	m_pClient->TextRender()->TextColor(AccentCol);
	m_pClient->TextRender()->Text(BarX + 6.0f, BarY + (BarH - TitleFont) * 0.5f, TitleFont, pTitle, -1);

	float CurBtnX = BarX + 86.0f;
	auto DoBtn = [&](float BtnW, const char *pLabel, ColorRGBA BaseColor) -> bool {
		float BtnY = BarY + 2.0f;
		float BtnH = BarH - 4.0f;
		bool Hovered = (MousePos.x >= CurBtnX && MousePos.x <= CurBtnX + BtnW && MousePos.y >= BtnY && MousePos.y <= BtnY + BtnH);
		ColorRGBA Col = Hovered ? ColorRGBA(BaseColor.r * 1.35f, BaseColor.g * 1.35f, BaseColor.b * 1.35f, 0.98f) : BaseColor;
		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->DrawRect(CurBtnX, BtnY, BtnW, BtnH, Col, IGraphics::CORNER_ALL, 3.0f);
		float FontSize = 3.6f;
		float Tw = m_pClient->TextRender()->TextWidth(FontSize, pLabel);
		m_pClient->TextRender()->TextColor(1.0f, 1.0f, 1.0f, Hovered ? 1.0f : 0.82f);
		m_pClient->TextRender()->Text(CurBtnX + (BtnW - Tw) * 0.5f, BtnY + (BtnH - FontSize) * 0.5f, FontSize, pLabel, -1);
		bool Clicked = Hovered && LeftClicked;
		CurBtnX += BtnW + 3.0f;
		return Clicked;
	};

	const ColorRGBA NormalBtnCol(0.12f, 0.18f, 0.28f, 0.85f);
	if(DoBtn(22.0f, "Sol Ust", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 15;
		g_Config.m_WnklModKeystrokesY = 15;
	}
	if(DoBtn(24.0f, "Ust Orta", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 50;
		g_Config.m_WnklModKeystrokesY = 15;
	}
	if(DoBtn(22.0f, "Sag Ust", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 85;
		g_Config.m_WnklModKeystrokesY = 15;
	}
	if(DoBtn(22.0f, "Sol Alt", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 15;
		g_Config.m_WnklModKeystrokesY = 80;
	}
	if(DoBtn(24.0f, "Alt Orta", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 50;
		g_Config.m_WnklModKeystrokesY = 80;
	}
	if(DoBtn(22.0f, "Sag Alt", NormalBtnCol))
	{
		g_Config.m_WnklModKeystrokesX = 85;
		g_Config.m_WnklModKeystrokesY = 80;
	}
	if(DoBtn(22.0f, "Sifirla", ColorRGBA(0.35f, 0.25f, 0.15f, 0.85f)))
	{
		g_Config.m_WnklModKeystrokesX = 85;
		g_Config.m_WnklModKeystrokesY = 75;
		g_Config.m_WnklModKeystrokesScale = 100;
	}
	if(DoBtn(30.0f, "Cikis (ESC)", ColorRGBA(0.55f, 0.18f, 0.18f, 0.85f)))
	{
		DeactivateHudEditor();
	}

	// 2. Guidance subtitle
	const char *pHint = "[Sol Tik]: Tasi  |  [Kose Tutamaclari / Tekerlek]: Boyutlandir  |  [R]: Sifirla  |  [ESC]: Cikis";
	const float HintFont = 3.5f;
	const float HintW = m_pClient->TextRender()->TextWidth(HintFont, pHint);
	const float HintX = (ScreenW - HintW) * 0.5f;
	const float HintY = BarY + BarH + 3.0f;
	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->DrawRect(HintX - 4.0f, HintY - 1.0f, HintW + 8.0f, HintFont + 3.0f, ColorRGBA(0.04f, 0.06f, 0.10f, 0.80f), IGraphics::CORNER_ALL, 2.5f);
	m_pClient->TextRender()->TextColor(0.80f, 0.86f, 0.95f, 0.90f);
	m_pClient->TextRender()->Text(HintX, HintY, HintFont, pHint, -1);

	// 3. Keystrokes box bounds & interaction
	float ActiveBoxX = 0.0f, ActiveBoxY = 0.0f, ActiveBoxW = 0.0f, ActiveBoxH = 0.0f;
	m_pClient->m_WnklModClient.m_Keystrokes.GetBounds(ActiveBoxX, ActiveBoxY, ActiveBoxW, ActiveBoxH);

	const float TargetCenterX = (float)std::clamp(g_Config.m_WnklModKeystrokesX, 0, 100) / 100.0f * ScreenW;
	const float TargetCenterY = (float)std::clamp(g_Config.m_WnklModKeystrokesY, 0, 100) / 100.0f * ScreenH;

	vec2 aCorners[4] = {
		vec2(ActiveBoxX, ActiveBoxY),
		vec2(ActiveBoxX + ActiveBoxW, ActiveBoxY),
		vec2(ActiveBoxX, ActiveBoxY + ActiveBoxH),
		vec2(ActiveBoxX + ActiveBoxW, ActiveBoxY + ActiveBoxH)
	};

	const float HandleRadius = 4.2f;
	int HoverCorner = -1;
	for(int i = 0; i < 4; ++i)
	{
		if(distance(MousePos, aCorners[i]) <= HandleRadius + 2.0f)
		{
			HoverCorner = i;
			break;
		}
	}

	const bool InsideActive = (MousePos.x >= ActiveBoxX && MousePos.x <= ActiveBoxX + ActiveBoxW && MousePos.y >= ActiveBoxY && MousePos.y <= ActiveBoxY + ActiveBoxH);

	if(LeftClicked)
	{
		if(HoverCorner != -1)
		{
			m_ResizeCorner = HoverCorner;
			m_ResizeStartCenter = vec2(TargetCenterX, TargetCenterY);
			m_ResizeStartDist = std::max(10.0f, distance(MousePos, m_ResizeStartCenter));
			m_ResizeStartScale = g_Config.m_WnklModKeystrokesScale;
			m_CardDragging = false;
		}
		else if(InsideActive)
		{
			m_CardDragging = true;
			m_CardDragOffset = vec2(MousePos.x - TargetCenterX, MousePos.y - TargetCenterY);
			m_ResizeCorner = -1;
		}
	}

	if(LeftDown)
	{
		if(m_ResizeCorner != -1)
		{
			float CurDist = distance(MousePos, m_ResizeStartCenter);
			g_Config.m_WnklModKeystrokesScale = std::clamp((int)(m_ResizeStartScale * (CurDist / m_ResizeStartDist) + 0.5f), 30, 250);
		}
		else if(m_CardDragging)
		{
			float NewCenterX = MousePos.x - m_CardDragOffset.x;
			float NewCenterY = MousePos.y - m_CardDragOffset.y;
			g_Config.m_WnklModKeystrokesX = std::clamp((int)(NewCenterX / ScreenW * 100.0f + 0.5f), 0, 100);
			g_Config.m_WnklModKeystrokesY = std::clamp((int)(NewCenterY / ScreenH * 100.0f + 0.5f), 0, 100);
		}
	}
	else
	{
		m_CardDragging = false;
		m_ResizeCorner = -1;
	}

	m_MouseDownLast = LeftDown;

	// 4. Draw Highlight Outline Around Keystrokes Box
	const float CurTime = (float)time_get() / (float)time_freq();
	const float EditPulse = 0.5f + 0.5f * std::sin(CurTime * 5.0f);
	const ColorRGBA OutlineCol(0.92f, 0.76f, 0.36f, 0.45f + 0.40f * EditPulse);

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->DrawRect(ActiveBoxX - 1.5f, ActiveBoxY - 1.5f, ActiveBoxW + 3.0f, ActiveBoxH + 3.0f, OutlineCol, IGraphics::CORNER_ALL, 5.0f);
	m_pClient->Graphics()->DrawRect(ActiveBoxX - 0.5f, ActiveBoxY - 0.5f, ActiveBoxW + 1.0f, ActiveBoxH + 1.0f, ColorRGBA(0.04f, 0.06f, 0.10f, 0.70f), IGraphics::CORNER_ALL, 4.2f);

	// 5. Draw 4 Corner Resize Handles
	for(int i = 0; i < 4; ++i)
	{
		bool CornerActive = (m_ResizeCorner == i) || (HoverCorner == i);
		ColorRGBA HandleCol = CornerActive ? ColorRGBA(1.0f, 0.85f, 0.25f, 1.0f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f);
		float Hr = HandleRadius * (CornerActive ? 1.25f : 1.0f);

		m_pClient->Graphics()->TextureClear();
		m_pClient->Graphics()->DrawRect(aCorners[i].x - Hr, aCorners[i].y - Hr, Hr * 2.0f, Hr * 2.0f, ColorRGBA(0.04f, 0.05f, 0.08f, 0.85f), IGraphics::CORNER_ALL, 2.0f);
		m_pClient->Graphics()->DrawRect(aCorners[i].x - Hr + 0.7f, aCorners[i].y - Hr + 0.7f, (Hr - 0.7f) * 2.0f, (Hr - 0.7f) * 2.0f, HandleCol, IGraphics::CORNER_ALL, 1.5f);
	}

	// 6. Floating Status Pill Above Box
	char aCardInfo[128];
	str_format(aCardInfo, sizeof(aCardInfo), "Keystrokes HUD  |  X: %%%d  Y: %%%d  Olcek: %%%d", g_Config.m_WnklModKeystrokesX, g_Config.m_WnklModKeystrokesY, g_Config.m_WnklModKeystrokesScale);
	const float CardFont = 3.6f;
	const float CardInfoW = m_pClient->TextRender()->TextWidth(CardFont, aCardInfo);
	const float CardInfoX = ActiveBoxX + (ActiveBoxW - CardInfoW) * 0.5f;
	float CardInfoY = ActiveBoxY - 8.5f;
	if(CardInfoY < BarY + BarH + 5.0f)
		CardInfoY = ActiveBoxY + ActiveBoxH + 4.0f;

	m_pClient->Graphics()->TextureClear();
	m_pClient->Graphics()->DrawRect(CardInfoX - 3.5f, CardInfoY - 1.0f, CardInfoW + 7.0f, CardFont + 3.0f, ColorRGBA(0.04f, 0.06f, 0.10f, 0.92f), IGraphics::CORNER_ALL, 2.5f);
	m_pClient->TextRender()->TextColor(AccentCol);
	m_pClient->TextRender()->Text(CardInfoX, CardInfoY, CardFont, aCardInfo, -1);

	// 7. Render Visible Mouse Pointer
	m_pClient->RenderTools()->RenderCursor(MousePos, 14.0f);
}
