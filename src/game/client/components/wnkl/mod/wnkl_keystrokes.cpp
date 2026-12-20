#include "wnkl_keystrokes.h"

#include <base/color.h>
#include <base/str.h>
#include <base/system.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/input.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/components/controls.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>

void CWnklModKeystrokes::Init(CGameClient *pGameClient)
{
	m_pClient = pGameClient;
	Reset();
}

void CWnklModKeystrokes::Reset()
{
	m_SmoothedLeft = 0.0f;
	m_SmoothedRight = 0.0f;
	m_SmoothedUp = 0.0f;
	m_SmoothedDown = 0.0f;
	m_SmoothedJump = 0.0f;
	m_SmoothedFire = 0.0f;
	m_SmoothedHook = 0.0f;
	m_LastAnimTime = 0;
	m_aLmbClicks.clear();
	m_aRmbClicks.clear();
	m_PrevFireActive = false;
	m_PrevHookActive = false;
}

void CWnklModKeystrokes::GetBounds(float &OutX, float &OutY, float &OutW, float &OutH) const
{
	if(!m_pClient || !m_pClient->Graphics())
	{
		OutX = OutY = OutW = OutH = 0.0f;
		return;
	}

	IGraphics *pGraphics = m_pClient->Graphics();
	const float ScreenH = 300.0f;
	const float ScreenW = ScreenH * pGraphics->ScreenAspect();

	const float Scale = std::clamp(g_Config.m_WnklModKeystrokesScale / 100.0f, 0.3f, 2.5f);
	const float KeySize = 22.0f * Scale;
	const float Gap = 3.0f * Scale;
	const float TotalW = KeySize * 3.0f + Gap * 2.0f;

	const bool ShowWS = (g_Config.m_WnklModKeystrokesShowWS != 0);
	const bool ShowMouse = (g_Config.m_WnklModKeystrokesShowMouse != 0);
	const bool ShowSpace = (g_Config.m_WnklModKeystrokesShowSpace != 0);
	const bool ShowCps = (g_Config.m_WnklModKeystrokesShowCps != 0);

	float TotalH = 0.0f;
	if(ShowWS)
	{
		TotalH += KeySize + Gap; // W row
		TotalH += KeySize;       // ASD row
	}
	else
	{
		TotalH += KeySize;       // AD row
	}

	const float MouseBtnH = ShowCps ? KeySize * 1.05f : KeySize * 0.85f;
	if(ShowMouse)
		TotalH += Gap + MouseBtnH;

	const float SpaceH = KeySize * 0.65f;
	if(ShowSpace)
		TotalH += Gap + SpaceH;

	OutX = (ScreenW - TotalW) * (g_Config.m_WnklModKeystrokesX / 100.0f);
	OutY = (ScreenH - TotalH) * (g_Config.m_WnklModKeystrokesY / 100.0f);
	OutW = TotalW;
	OutH = TotalH;
}

void CWnklModKeystrokes::DrawKey(float X, float Y, float W, float H, float ActiveVal, const char *pLabel, const char *pSubLabel)
{
	if(W <= 0.0f || H <= 0.0f || !m_pClient)
		return;

	IGraphics *pGraphics = m_pClient->Graphics();
	ITextRender *pTextRender = m_pClient->TextRender();

	const float Scale = std::clamp(g_Config.m_WnklModKeystrokesScale / 100.0f, 0.3f, 2.5f);
	const float CornerRadius = std::clamp(3.5f * Scale, 2.0f, 6.0f);

	// Theme color selection
	ColorRGBA InactiveBg, ActiveBg;
	ColorRGBA InactiveBorder, ActiveBorder;
	ColorRGBA InactiveText, ActiveText;

	switch(g_Config.m_WnklModKeystrokesTheme)
	{
	case 0: // Klasik Koyu (Classic Dark/White)
		InactiveBg = ColorRGBA(0.08f, 0.08f, 0.10f, 0.70f);
		ActiveBg = ColorRGBA(0.95f, 0.95f, 0.98f, 0.92f);
		InactiveBorder = ColorRGBA(0.30f, 0.30f, 0.35f, 0.50f);
		ActiveBorder = ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f);
		InactiveText = ColorRGBA(0.85f, 0.85f, 0.88f, 0.95f);
		ActiveText = ColorRGBA(0.05f, 0.05f, 0.08f, 1.0f);
		break;
	default:
	case 1: // Siber Neon (Cyber Cyan)
		InactiveBg = ColorRGBA(0.04f, 0.07f, 0.13f, 0.75f);
		ActiveBg = ColorRGBA(0.0f, 0.78f, 0.96f, 0.90f);
		InactiveBorder = ColorRGBA(0.0f, 0.55f, 0.80f, 0.40f);
		ActiveBorder = ColorRGBA(0.55f, 0.95f, 1.0f, 1.0f);
		InactiveText = ColorRGBA(0.70f, 0.90f, 1.0f, 0.95f);
		ActiveText = ColorRGBA(0.02f, 0.05f, 0.09f, 1.0f);
		break;
	case 2: // RGB Prizma (Chroma Wave)
	{
		const int64_t NowNs = time_get_nanoseconds().count();
		const float Hue = std::fmod((float)(NowNs % 3'000'000'000LL) / 3'000'000'000.0f + (X * 0.003f), 1.0f);
		// HSV to RGB (S=0.85, V=1.0)
		float r = 0, g = 0, b = 0;
		const float h6 = Hue * 6.0f;
		const int hi = (int)h6;
		const float f = h6 - (float)hi;
		const float q = 1.0f - 0.85f * f;
		const float t = 1.0f - 0.85f * (1.0f - f);
		switch(hi % 6)
		{
		case 0: r = 1.0f; g = t; b = 0.15f; break;
		case 1: r = q; g = 1.0f; b = 0.15f; break;
		case 2: r = 0.15f; g = 1.0f; b = t; break;
		case 3: r = 0.15f; g = q; b = 1.0f; break;
		case 4: r = t; g = 0.15f; b = 1.0f; break;
		case 5: r = 1.0f; g = 0.15f; b = q; break;
		}
		InactiveBg = ColorRGBA(0.06f, 0.06f, 0.09f, 0.75f);
		ActiveBg = ColorRGBA(r, g, b, 0.92f);
		InactiveBorder = ColorRGBA(r * 0.7f, g * 0.7f, b * 0.7f, 0.45f);
		ActiveBorder = ColorRGBA(r, g, b, 1.0f);
		InactiveText = ColorRGBA(0.90f, 0.92f, 0.95f, 0.95f);
		ActiveText = ColorRGBA(0.02f, 0.02f, 0.04f, 1.0f);
		break;
	}
	case 3: // Karbon Altin (Carbon Amber Gold)
		InactiveBg = ColorRGBA(0.09f, 0.09f, 0.11f, 0.75f);
		ActiveBg = ColorRGBA(0.98f, 0.68f, 0.12f, 0.90f);
		InactiveBorder = ColorRGBA(0.40f, 0.32f, 0.15f, 0.45f);
		ActiveBorder = ColorRGBA(1.0f, 0.88f, 0.35f, 1.0f);
		InactiveText = ColorRGBA(0.92f, 0.85f, 0.70f, 0.95f);
		ActiveText = ColorRGBA(0.12f, 0.06f, 0.0f, 1.0f);
		break;
	}

	const float Act = std::clamp(ActiveVal, 0.0f, 1.0f);
	auto BlendCol = [](const ColorRGBA &A, const ColorRGBA &B, float T) -> ColorRGBA {
		return ColorRGBA(
			A.r + (B.r - A.r) * T,
			A.g + (B.g - A.g) * T,
			A.b + (B.b - A.b) * T,
			A.a + (B.a - A.a) * T);
	};
	const ColorRGBA BgCol = BlendCol(InactiveBg, ActiveBg, Act);
	const ColorRGBA BorderCol = BlendCol(InactiveBorder, ActiveBorder, Act);
	const ColorRGBA TextCol = BlendCol(InactiveText, ActiveText, Act);

	pGraphics->TextureClear();

	// Subtle outer border / outline
	if(g_Config.m_WnklModKeystrokesOutline)
	{
		const float BorderWidth = std::max(0.8f, 1.0f * Scale);
		pGraphics->DrawRect(X - BorderWidth, Y - BorderWidth, W + BorderWidth * 2.0f, H + BorderWidth * 2.0f, BorderCol, IGraphics::CORNER_ALL, CornerRadius + 0.5f);
	}

	// Main Key Box
	pGraphics->DrawRect(X, Y, W, H, BgCol, IGraphics::CORNER_ALL, CornerRadius);

	// Key Content
	if(!pLabel || pLabel[0] == '\0')
	{
		// Spacebar Horizontal Bar
		const float BarW = W * 0.48f;
		const float BarH = std::max(2.0f, H * 0.16f);
		const float BarX = X + (W - BarW) * 0.5f;
		const float BarY = Y + (H - BarH) * 0.5f;
		pGraphics->DrawRect(BarX, BarY, BarW, BarH, TextCol, IGraphics::CORNER_ALL, BarH * 0.5f);
		return;
	}

	if(pSubLabel && pSubLabel[0] != '\0')
	{
		// Two-line layout (e.g. LMB + "8 CPS")
		const float MainFont = H * 0.36f;
		const float SubFont = H * 0.26f;

		pTextRender->TextColor(TextCol);
		const float MainW = pTextRender->TextWidth(MainFont, pLabel, -1, -1.0f);
		pTextRender->Text(X + (W - MainW) * 0.5f, Y + H * 0.18f, MainFont, pLabel);

		ColorRGBA SubCol = TextCol;
		SubCol.a *= 0.85f;
		pTextRender->TextColor(SubCol);
		const float SubW = pTextRender->TextWidth(SubFont, pSubLabel, -1, -1.0f);
		pTextRender->Text(X + (W - SubW) * 0.5f, Y + H * 0.55f, SubFont, pSubLabel);
		pTextRender->TextColor(pTextRender->DefaultTextColor());
	}
	else
	{
		// Single centered label
		const float FontSize = H * (str_length(pLabel) > 2 ? 0.35f : 0.45f);
		pTextRender->TextColor(TextCol);
		const float TextW = pTextRender->TextWidth(FontSize, pLabel, -1, -1.0f);
		pTextRender->Text(X + (W - TextW) * 0.5f, Y + (H - FontSize) * 0.5f, FontSize, pLabel);
		pTextRender->TextColor(pTextRender->DefaultTextColor());
	}
}

void CWnklModKeystrokes::OnRender()
{
	if(!m_pClient || !g_Config.m_WnklModKeystrokes)
		return;

	if(m_pClient->Graphics()->ScreenWidth() <= 0 || m_pClient->Graphics()->ScreenHeight() <= 0 || m_pClient->Graphics()->ScreenAspect() <= 0.001f)
		return;

	IGraphics *pGraphics = m_pClient->Graphics();
	IInput *pInput = m_pClient->Input();

	float aScreenPrev[4];
	pGraphics->GetScreen(&aScreenPrev[0], &aScreenPrev[1], &aScreenPrev[2], &aScreenPrev[3]);
	const float ScreenH = 300.0f;
	const float ScreenW = ScreenH * pGraphics->ScreenAspect();
	pGraphics->MapScreen(0.0f, 0.0f, ScreenW, ScreenH);

	const int Dummy = g_Config.m_ClDummy;
	const auto *pControls = &m_pClient->m_Controls;

	// Spectator / Demo playback detection
	const bool Spectating = m_pClient->m_Snap.m_SpecInfo.m_Active &&
		!m_pClient->m_MultiViewActivated &&
		m_pClient->m_Snap.m_SpecInfo.m_SpectatorId != SPEC_FREEVIEW;
	const bool DemoPlayback = (m_pClient->Client()->State() == IClient::STATE_DEMOPLAYBACK);

	int SpecTargetId = -1;
	if(Spectating)
		SpecTargetId = m_pClient->m_Snap.m_SpecInfo.m_SpectatorId;
	else if(DemoPlayback)
		SpecTargetId = m_pClient->m_Snap.m_LocalClientId;

	bool LeftActive = false;
	bool RightActive = false;
	bool UpActive = false;
	bool DownActive = false;
	bool JumpActive = false;
	bool FireActive = false;
	bool HookActive = false;

	if(SpecTargetId >= 0 && SpecTargetId < MAX_CLIENTS && m_pClient->m_Snap.m_aCharacters[SpecTargetId].m_Active)
	{
		const auto &Char = m_pClient->m_Snap.m_aCharacters[SpecTargetId];
		LeftActive = (Char.m_Cur.m_Direction < 0);
		RightActive = (Char.m_Cur.m_Direction > 0);
		JumpActive = ((Char.m_Cur.m_Jumped & 1) != 0);
		HookActive = (Char.m_Cur.m_HookState > 0 || Char.m_Cur.m_HookTick > 0 || Char.m_Cur.m_HookedPlayer >= 0);
		FireActive = (Char.m_Cur.m_AttackTick > 0 && (m_pClient->Client()->GameTick(Dummy) - Char.m_Cur.m_AttackTick < 10));
	}
	else
	{
		// Active player input detection
		LeftActive = (pControls && (pControls->m_aInputData[Dummy].m_Direction < 0 || pControls->m_aInputDirectionLeft[Dummy])) ||
			pInput->KeyIsPressed(KEY_A) || pInput->KeyIsPressed(KEY_LEFT);
		RightActive = (pControls && (pControls->m_aInputData[Dummy].m_Direction > 0 || pControls->m_aInputDirectionRight[Dummy])) ||
			pInput->KeyIsPressed(KEY_D) || pInput->KeyIsPressed(KEY_RIGHT);
		UpActive = (pControls && pControls->m_aShowHookColl[Dummy]) ||
			pInput->KeyIsPressed(KEY_W) || pInput->KeyIsPressed(KEY_UP);
		DownActive = pInput->KeyIsPressed(KEY_S) || pInput->KeyIsPressed(KEY_DOWN);
		JumpActive = (pControls && pControls->m_aInputData[Dummy].m_Jump) ||
			pInput->KeyIsPressed(KEY_SPACE);
		FireActive = (pControls && ((pControls->m_aInputData[Dummy].m_Fire & 1) != 0)) ||
			pInput->KeyIsPressed(KEY_MOUSE_1);
		HookActive = (pControls && pControls->m_aInputData[Dummy].m_Hook != 0) ||
			pInput->KeyIsPressed(KEY_MOUSE_2);
	}

	// Delta time calculation for smooth release animations
	const int64_t NowNs = time_get_nanoseconds().count();
	float DeltaTime = 0.016f;
	if(m_LastAnimTime > 0)
	{
		DeltaTime = std::clamp((float)(NowNs - m_LastAnimTime) / 1'000'000'000.0f, 0.001f, 0.1f);
	}
	m_LastAnimTime = NowNs;

	// CPS tracking (Clicks Per Second for LMB and RMB)
	if(FireActive && !m_PrevFireActive)
		m_aLmbClicks.push_back(NowNs);
	m_PrevFireActive = FireActive;

	if(HookActive && !m_PrevHookActive)
		m_aRmbClicks.push_back(NowNs);
	m_PrevHookActive = HookActive;

	const int64_t OneSecAgo = NowNs - 1'000'000'000LL;
	while(!m_aLmbClicks.empty() && m_aLmbClicks.front() < OneSecAgo)
		m_aLmbClicks.pop_front();
	while(!m_aRmbClicks.empty() && m_aRmbClicks.front() < OneSecAgo)
		m_aRmbClicks.pop_front();

	const int LmbCps = (int)m_aLmbClicks.size();
	const int RmbCps = (int)m_aRmbClicks.size();

	// Smooth animations update (instant on press, fluid fade on release)
	auto UpdateSmooth = [DeltaTime](float &Val, bool Active) {
		if(Active)
			Val = 1.0f;
		else
			Val = std::max(0.0f, Val - DeltaTime * 9.0f);
	};

	UpdateSmooth(m_SmoothedLeft, LeftActive);
	UpdateSmooth(m_SmoothedRight, RightActive);
	UpdateSmooth(m_SmoothedUp, UpActive);
	UpdateSmooth(m_SmoothedDown, DownActive);
	UpdateSmooth(m_SmoothedJump, JumpActive);
	UpdateSmooth(m_SmoothedFire, FireActive);
	UpdateSmooth(m_SmoothedHook, HookActive);

	// Geometry and layout
	float BaseX = 0.0f, BaseY = 0.0f, TotalW = 0.0f, TotalH = 0.0f;
	GetBounds(BaseX, BaseY, TotalW, TotalH);

	const float Scale = std::clamp(g_Config.m_WnklModKeystrokesScale / 100.0f, 0.3f, 2.5f);
	const float KeySize = 22.0f * Scale;
	const float Gap = 3.0f * Scale;

	const bool ShowWS = (g_Config.m_WnklModKeystrokesShowWS != 0);
	const bool ShowMouse = (g_Config.m_WnklModKeystrokesShowMouse != 0);
	const bool ShowSpace = (g_Config.m_WnklModKeystrokesShowSpace != 0);
	const bool ShowCps = (g_Config.m_WnklModKeystrokesShowCps != 0);

	float CurY = BaseY;

	if(ShowWS)
	{
		// Row 1: [ W ]
		DrawKey(BaseX + KeySize + Gap, CurY, KeySize, KeySize, m_SmoothedUp, "W");
		CurY += KeySize + Gap;

		// Row 2: [ A ] [ S ] [ D ]
		DrawKey(BaseX, CurY, KeySize, KeySize, m_SmoothedLeft, "A");
		DrawKey(BaseX + KeySize + Gap, CurY, KeySize, KeySize, m_SmoothedDown, "S");
		DrawKey(BaseX + (KeySize + Gap) * 2.0f, CurY, KeySize, KeySize, m_SmoothedRight, "D");
		CurY += KeySize + Gap;
	}
	else
	{
		// Row 1: [ A ] [ D ] (Centered DDNet Movement Mode)
		const float MidGap = KeySize + Gap * 2.0f;
		DrawKey(BaseX, CurY, KeySize, KeySize, m_SmoothedLeft, "A");
		DrawKey(BaseX + KeySize + MidGap, CurY, KeySize, KeySize, m_SmoothedRight, "D");
		CurY += KeySize + Gap;
	}

	// Row 3: [ LMB ] [ RMB ]
	if(ShowMouse)
	{
		const float MouseBtnW = (TotalW - Gap) * 0.5f;
		const float MouseBtnH = ShowCps ? KeySize * 1.05f : KeySize * 0.85f;

		char aLmbSub[32] = {0};
		char aRmbSub[32] = {0};
		if(ShowCps)
		{
			str_format(aLmbSub, sizeof(aLmbSub), "%d CPS", LmbCps);
			str_format(aRmbSub, sizeof(aRmbSub), "%d CPS", RmbCps);
		}

		DrawKey(BaseX, CurY, MouseBtnW, MouseBtnH, m_SmoothedFire, "LMB", ShowCps ? aLmbSub : nullptr);
		DrawKey(BaseX + MouseBtnW + Gap, CurY, MouseBtnW, MouseBtnH, m_SmoothedHook, "RMB", ShowCps ? aRmbSub : nullptr);
		CurY += MouseBtnH + Gap;
	}

	// Row 4: [ SPACE ]
	if(ShowSpace)
	{
		const float SpaceH = KeySize * 0.65f;
		DrawKey(BaseX, CurY, TotalW, SpaceH, m_SmoothedJump, "");
	}

	pGraphics->MapScreen(aScreenPrev[0], aScreenPrev[1], aScreenPrev[2], aScreenPrev[3]);
}
