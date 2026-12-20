/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/sound.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/components/wnkl/menus_wnkl_common.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>
#include <game/version.h>

#if defined(CONF_PLATFORM_ANDROID)
#include <android/android_main.h>
#endif

namespace
{
#if defined(CONF_AUTOUPDATE)
void StartOrRetryWnklUpdate(CGameClient *pGameClient)
{
	pGameClient->Updater()->InitiateUpdate();
}

bool ShouldShowWnklUpdateButton(CGameClient *pGameClient)
{
	const IUpdater::EUpdaterState State = pGameClient->Updater()->GetCurrentState();
	return (State == IUpdater::CLEAN || State == IUpdater::FAIL) && pGameClient->m_TClient.NeedUpdate();
}

const char *GetWnklUpdateButtonText(CGameClient *pGameClient)
{
	return pGameClient->Updater()->GetCurrentState() == IUpdater::FAIL ? WNKLLocalize("Retry update") : WNKLLocalize("Update now");
}
#endif

const char *GetWnklUpdateBadgeText(CGameClient *pGameClient)
{
#if defined(CONF_AUTOUPDATE)
	switch(pGameClient->Updater()->GetCurrentState())
	{
	case IUpdater::GETTING_MANIFEST:
	case IUpdater::PARSING_UPDATE:
	case IUpdater::DOWNLOADING:
	case IUpdater::MOVE_FILES:
		return WNKLLocalize("(Updating)");
	case IUpdater::NEED_RESTART:
		return WNKLLocalize("(Restart required)");
	case IUpdater::FAIL:
		return WNKLLocalize("(Update failed)");
	default:
		break;
	}
#endif

	if(!pGameClient->m_TClient.m_FetchedTClientInfo)
	{
		return WNKLLocalize("(Checking for updates)");
	}
	if(pGameClient->m_TClient.NoPublishedRelease())
	{
		return WNKLLocalize("(No published release)");
	}
	if(pGameClient->m_TClient.NeedUpdate())
	{
		return WNKLLocalize("(Update available)");
	}
	if(pGameClient->m_TClient.UpdateCheckFailed())
	{
		return WNKLLocalize("(Update check unavailable)");
	}
	return WNKLLocalize("(Up to date)");
}

} // namespace

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);

	const float FrameTime = Client()->RenderFrameTime();
	const float GlobalTime = Client()->GlobalTime();
	const float CenterX = MainView.x + MainView.w / 2.0f;
	const float CenterY = MainView.y + MainView.h / 2.0f;
	const float BarH = 88.0f;
	const float BtnW = 136.0f;
	const float LogoRadius = 75.0f;
	vec2 LogoCenter(CenterX, CenterY);

	// -------------------------------------------------------------------------
	// 1. SES SEVİYESİ / AUDIO LEVEL TAKİBİ (Ses ne kadar yüksekse o kadar efekt patlasın)
	// -------------------------------------------------------------------------
	float RawAudio = Sound()->GetAudioLevel();
	static float s_AudioSmooth = 0.0f;
	s_AudioSmooth = std::lerp(s_AudioSmooth, RawAudio, minimum(1.0f, FrameTime * 18.0f));

	// If no sound is detected from audio device or playing music, synthesize ambient beat pulse
	float EffectiveAudio = s_AudioSmooth;
	if(EffectiveAudio < 0.015f && g_Config.m_SndEnable && g_Config.m_SndMusic)
	{
		float SynthBeat = std::pow(std::max(0.0f, std::sin(GlobalTime * 4.2f)), 9.0f) * 0.40f;
		EffectiveAudio = SynthBeat;
	}

	// -------------------------------------------------------------------------
	// 2. ARKA PLAN UZAY ATMOSFERİ (STARS & SHOOTING STAR)
	// -------------------------------------------------------------------------
	struct SStar
	{
		float m_X;
		float m_Y;
		float m_Size;
		float m_Phase;
	};
	static SStar s_aStars[45];
	static bool s_StarsInit = false;
	if(!s_StarsInit)
	{
		for(int i = 0; i < 45; ++i)
		{
			s_aStars[i].m_X = (float)(rand() % 1000) / 1000.0f;
			s_aStars[i].m_Y = (float)(rand() % 1000) / 1000.0f;
			s_aStars[i].m_Size = 1.0f + (float)(rand() % 25) / 10.0f;
			s_aStars[i].m_Phase = (float)(rand() % 100) / 10.0f;
		}
		s_StarsInit = true;
	}

	for(int i = 0; i < 45; ++i)
	{
		float StarX = MainView.x + s_aStars[i].m_X * MainView.w;
		float StarY = MainView.y + s_aStars[i].m_Y * MainView.h;
		float Twinkle = 0.35f + 0.35f * std::sin(GlobalTime * 2.5f + s_aStars[i].m_Phase);
		Twinkle = std::clamp(Twinkle + EffectiveAudio * 0.5f, 0.0f, 1.0f);
		CUIRect StarRect(StarX, StarY, s_aStars[i].m_Size, s_aStars[i].m_Size);
		ColorRGBA StarCol = (i % 3 == 0)
			? ColorRGBA(0.98f, 0.86f, 0.52f, Twinkle * 0.65f)
			: ColorRGBA(0.88f, 0.93f, 1.0f, Twinkle * 0.60f);
		StarRect.Draw(StarCol, IGraphics::CORNER_ALL, s_aStars[i].m_Size / 2.0f);
	}

	// Shooting star streak across sky (Falconia Celestial Comet)
	static float s_ShootingStarTimer = 0.0f;
	s_ShootingStarTimer += FrameTime;
	if(s_ShootingStarTimer > 4.5f)
	{
		float StreakProg = (s_ShootingStarTimer - 4.5f) / 0.6f;
		if(StreakProg <= 1.0f)
		{
			float StartSX = MainView.x + MainView.w * 0.30f;
			float StartSY = MainView.y + MainView.h * 0.28f;
			float CurSX = StartSX + StreakProg * 140.0f;
			float CurSY = StartSY + StreakProg * 65.0f;
			float StreakAlpha = (1.0f - StreakProg) * 0.72f;
			CUIRect StreakHead(CurSX, CurSY, 2.5f, 2.5f);
			StreakHead.Draw(ColorRGBA(1.0f, 0.94f, 0.74f, StreakAlpha), IGraphics::CORNER_ALL, 1.25f);
			CUIRect StreakTail(CurSX - 20.0f, CurSY - 9.0f, 22.0f, 1.5f);
			StreakTail.Draw(ColorRGBA(0.95f, 0.80f, 0.42f, StreakAlpha * 0.55f), IGraphics::CORNER_NONE, 0.0f);
		}
		else if(s_ShootingStarTimer > 8.0f)
		{
			s_ShootingStarTimer = 0.0f;
		}
	}

	// -------------------------------------------------------------------------
	// 3. EFEKTLER: FALCONIA ALTIN ŞOK DALGALARI & BEYAZ ŞAHİN IŞIK TÜYLERİ
	// -------------------------------------------------------------------------
	struct SShockwave
	{
		float m_Radius;
		float m_MaxRadius;
		float m_Life;
		float m_MaxLife;
		ColorRGBA m_Color;
	};
	static std::vector<SShockwave> s_vShockwaves;
	static float s_LastBeatTime = 0.0f;

	if(EffectiveAudio > 0.16f && (GlobalTime - s_LastBeatTime) > 0.20f)
	{
		s_LastBeatTime = GlobalTime;
		SShockwave Wave;
		Wave.m_Radius = LogoRadius * 0.9f;
		Wave.m_MaxRadius = LogoRadius + 80.0f + EffectiveAudio * 320.0f;
		Wave.m_Life = 0.45f + EffectiveAudio * 0.40f;
		Wave.m_MaxLife = Wave.m_Life;
		Wave.m_Color = (rand() % 2 == 0) ? ColorRGBA(0.95f, 0.80f, 0.42f, 0.85f) : ColorRGBA(0.84f, 0.90f, 1.0f, 0.85f);
		s_vShockwaves.push_back(Wave);
	}

	for(size_t w = 0; w < s_vShockwaves.size(); )
	{
		SShockwave &Wave = s_vShockwaves[w];
		Wave.m_Life -= FrameTime;
		if(Wave.m_Life <= 0.0f)
		{
			s_vShockwaves.erase(s_vShockwaves.begin() + w);
			continue;
		}
		float Prog = 1.0f - (Wave.m_Life / Wave.m_MaxLife);
		Wave.m_Radius = std::lerp(LogoRadius * 0.9f, Wave.m_MaxRadius, Prog);
		float WaveAlpha = (1.0f - Prog) * 0.45f;

		CUIRect WRect(LogoCenter.x - Wave.m_Radius, LogoCenter.y - Wave.m_Radius, Wave.m_Radius * 2.0f, Wave.m_Radius * 2.0f);
		ColorRGBA WCol = Wave.m_Color;
		WCol.a = WaveAlpha;
		WRect.Draw(WCol, IGraphics::CORNER_ALL, Wave.m_Radius);

		float InnerR = Wave.m_Radius - (2.5f + 2.5f * (1.0f - Prog));
		if(InnerR > 0.0f)
		{
			CUIRect WInner(LogoCenter.x - InnerR, LogoCenter.y - InnerR, InnerR * 2.0f, InnerR * 2.0f);
			WInner.Draw(ColorRGBA(0.045f, 0.055f, 0.095f, WaveAlpha * 0.95f), IGraphics::CORNER_ALL, InnerR);
		}
		++w;
	}

	// Particle Explosion System (Luminous Gold Embers & White Hawk Feathers)
	struct SMenuParticle
	{
		vec2 m_Pos;
		vec2 m_Vel;
		float m_Life;
		float m_MaxLife;
		float m_Size;
		ColorRGBA m_Color;
	};
	static std::vector<SMenuParticle> s_vParticles;

	if(EffectiveAudio > 0.05f)
	{
		int SpawnCount = (int)(EffectiveAudio * 15.0f);
		for(int sp = 0; sp < SpawnCount && s_vParticles.size() < 250; ++sp)
		{
			float Angle = ((float)(rand() % 1000) / 1000.0f) * 2.0f * 3.14159f;
			float Speed = (EffectiveAudio * 320.0f + 60.0f) * ((float)(rand() % 100 + 50) / 100.0f);
			SMenuParticle P;
			P.m_Pos = LogoCenter + vec2(std::cos(Angle), std::sin(Angle)) * (LogoRadius * 0.85f);
			P.m_Vel = vec2(std::cos(Angle), std::sin(Angle)) * Speed;
			P.m_Life = ((float)(rand() % 50) / 100.0f) + 0.35f + EffectiveAudio * 0.45f;
			P.m_MaxLife = P.m_Life;
			P.m_Size = 2.0f + (float)(rand() % 35) / 10.0f + EffectiveAudio * 3.0f;

			int CType = rand() % 4;
			if(CType == 0) P.m_Color = ColorRGBA(0.96f, 0.81f, 0.42f, 0.95f);
			else if(CType == 1) P.m_Color = ColorRGBA(0.82f, 0.65f, 0.28f, 0.95f);
			else if(CType == 2) P.m_Color = ColorRGBA(0.84f, 0.90f, 1.0f, 0.95f);
			else P.m_Color = ColorRGBA(1.0f, 0.98f, 0.94f, 0.95f);

			s_vParticles.push_back(P);
		}
	}

	for(size_t p = 0; p < s_vParticles.size(); )
	{
		SMenuParticle &Part = s_vParticles[p];
		Part.m_Life -= FrameTime;
		if(Part.m_Life <= 0.0f)
		{
			s_vParticles.erase(s_vParticles.begin() + p);
			continue;
		}
		Part.m_Pos += Part.m_Vel * FrameTime;
		Part.m_Vel *= std::pow(0.86f, FrameTime * 60.0f);

		float Alpha = (Part.m_Life / Part.m_MaxLife);
		CUIRect PRect(Part.m_Pos.x - Part.m_Size / 2.0f, Part.m_Pos.y - Part.m_Size / 2.0f, Part.m_Size, Part.m_Size);
		ColorRGBA Col = Part.m_Color;
		Col.a *= Alpha;
		PRect.Draw(Col, IGraphics::CORNER_ALL, Part.m_Size / 2.0f);
		++p;
	}

	// Radiating Celestial Audio Spectrum Rays behind Falconia Crest
	const int NumRays = 36;
	for(int r = 0; r < NumRays; ++r)
	{
		float Angle = r * (2.0f * 3.14159f / (float)NumRays);
		float RayWave = std::sin(Angle * 3.0f + GlobalTime * 6.0f);
		float RayLen = 4.0f + EffectiveAudio * 38.0f * (0.6f + 0.4f * RayWave);
		float InnerD = LogoRadius + 4.0f;
		float OuterD = InnerD + RayLen;
		vec2 P2 = LogoCenter + vec2(std::cos(Angle), std::sin(Angle)) * OuterD;

		float RayAlpha = std::clamp(EffectiveAudio * 1.6f, 0.18f, 0.95f);
		CUIRect RayDot(P2.x - 2.0f, P2.y - 2.0f, 4.0f, 4.0f);
		ColorRGBA RayCol = (r % 2 == 0) ? ColorRGBA(0.95f, 0.80f, 0.42f, RayAlpha) : ColorRGBA(0.88f, 0.93f, 1.0f, RayAlpha);
		RayDot.Draw(RayCol, IGraphics::CORNER_ALL, 2.0f);
	}

	// -------------------------------------------------------------------------
	// 4. FALCONIA ARMASINA TIKLAYINCA KANATLARIN AÇILIP KAPANMA SİSTEMİ
	// -------------------------------------------------------------------------
	static bool s_MenuExpanded = false;
	static float s_ExpandAnim = 0.0f;
	s_ExpandAnim = std::lerp(s_ExpandAnim, s_MenuExpanded ? 1.0f : 0.0f, minimum(1.0f, FrameTime * 10.0f));
	float EaseOut = 1.0f - std::pow(1.0f - s_ExpandAnim, 3.0f);

	if(s_MenuExpanded && Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
	{
		s_MenuExpanded = false;
	}

	bool MouseOverMenu = false;

	// -------------------------------------------------------------------------
	// 5. BÜYÜK MOR PARALELKENAR BUTONLAR: [ Play ] [ Ayarlar ] [ Local Server ] O [ Editör ] [ Demo ] [ Çıkış ]
	// -------------------------------------------------------------------------
	static float s_aBtnHoverAnim[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

	auto RenderParallelogramButton = [&](int BtnIdx, CButtonContainer *pBtn, const char *pIcon, const char *pText,
		float StartX, float Width, ColorRGBA BaseColor) -> bool
	{
		const float Skew = 19.0f;
		CUIRect HitRect(StartX, CenterY - BarH / 2.0f, Width + Skew, BarH);
		bool Hovered = !GameClient()->m_Menus.HasActivePopup() && Ui()->MouseInside(&HitRect);
		if(Hovered && EaseOut > 0.4f)
			MouseOverMenu = true;

		float TargetAnim = (Hovered && EaseOut > 0.4f) ? 1.0f : 0.0f;
		s_aBtnHoverAnim[BtnIdx] = std::lerp(s_aBtnHoverAnim[BtnIdx], TargetAnim, minimum(1.0f, FrameTime * 12.0f));
		float HVal = s_aBtnHoverAnim[BtnIdx];

		float TopY = (CenterY - BarH / 2.0f) - 5.0f * HVal;
		float BotY = (CenterY + BarH / 2.0f) + 5.0f * HVal;
		float ExpandW = 2.0f * HVal;

		ColorRGBA DrawCol(
			minimum(BaseColor.r * (1.0f + 0.20f * HVal), 1.0f),
			minimum(BaseColor.g * (1.0f + 0.20f * HVal), 1.0f),
			minimum(BaseColor.b * (1.0f + 0.20f * HVal), 1.0f),
			BaseColor.a * EaseOut
		);

		// Soft glowing golden-silver shadow behind hovered wing button
		if(HVal > 0.02f && EaseOut > 0.2f)
		{
			Graphics()->TextureClear();
			Graphics()->QuadsBegin();
			Graphics()->SetColor(ColorRGBA(0.95f, 0.80f, 0.42f, 0.36f * HVal * EaseOut));
			IGraphics::CFreeformItem GlowQuad(
				StartX + Skew - ExpandW - 3.0f * HVal, TopY - 3.0f * HVal,
				StartX + Width + Skew + ExpandW + 3.0f * HVal, TopY - 3.0f * HVal,
				StartX - ExpandW - 3.0f * HVal, BotY + 3.0f * HVal,
				StartX + Width + ExpandW + 3.0f * HVal, BotY + 3.0f * HVal
			);
			Graphics()->QuadsDrawFreeform(&GlowQuad, 1);
			Graphics()->QuadsEnd();
		}

		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(DrawCol);

		IGraphics::CFreeformItem Freeform(
			StartX + Skew - ExpandW, TopY,
			StartX + Width + Skew + ExpandW, TopY,
			StartX - ExpandW, BotY,
			StartX + Width + ExpandW, BotY
		);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);

		// Crisp Royal Gold top & bottom filigree edge along the wing blades
		Graphics()->SetColor(ColorRGBA(0.95f, 0.80f, 0.42f, (0.55f + 0.35f * HVal) * EaseOut));
		IGraphics::CFreeformItem TopEdge(
			StartX + Skew - ExpandW, TopY,
			StartX + Width + Skew + ExpandW, TopY,
			StartX + Skew - ExpandW - 0.5f, TopY + 1.8f,
			StartX + Width + Skew + ExpandW - 0.5f, TopY + 1.8f
		);
		Graphics()->QuadsDrawFreeform(&TopEdge, 1);
		IGraphics::CFreeformItem BotEdge(
			StartX - ExpandW + 0.5f, BotY - 1.8f,
			StartX + Width + ExpandW + 0.5f, BotY - 1.8f,
			StartX - ExpandW, BotY,
			StartX + Width + ExpandW, BotY
		);
		Graphics()->QuadsDrawFreeform(&BotEdge, 1);
		Graphics()->QuadsEnd();

		// Icon with thin luminous gold-ivory circular outline (upper part)
		float CenterBtnY = (TopY + BotY) / 2.0f;
		vec2 IconCenter(StartX + Width * 0.5f + Skew * 0.65f, CenterBtnY - 13.0f);
		const float CircleR = 18.0f + 3.0f * HVal;

		// Gold-ivory circle outline
		CUIRect CircleOuter(IconCenter.x - CircleR, IconCenter.y - CircleR, CircleR * 2.0f, CircleR * 2.0f);
		CircleOuter.Draw(ColorRGBA(0.98f, 0.90f, 0.66f, (0.85f + 0.15f * HVal) * EaseOut), IGraphics::CORNER_ALL, CircleR);

		const float InnerR = CircleR - 1.8f;
		CUIRect CircleInner(IconCenter.x - InnerR, IconCenter.y - InnerR, InnerR * 2.0f, InnerR * 2.0f);
		CircleInner.Draw(DrawCol, IGraphics::CORNER_ALL, InnerR);

		CUIRect IconRect(IconCenter.x - CircleR, IconCenter.y - CircleR, CircleR * 2.0f, CircleR * 2.0f);
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		TextRender()->TextColor(0.98f, 0.97f, 1.0f, EaseOut);
		Ui()->DoLabel(&IconRect, pIcon, 17.0f + 2.0f * HVal, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);

		// Text (lower part)
		CUIRect TextRect(StartX + Skew * 0.40f, CenterBtnY + 12.0f, Width, 18.0f);
		TextRender()->TextColor(0.96f, 0.96f, 1.0f, (0.88f + 0.12f * HVal) * EaseOut);
		Ui()->DoLabel(&TextRect, pText, 13.5f + 1.2f * HVal, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

		return !GameClient()->m_Menus.HasActivePopup() && (EaseOut > 0.5f) && (Ui()->DoButtonLogic(pBtn, 0, &HitRect, BUTTONFLAG_LEFT) & 1);
	};

	if(EaseOut > 0.005f)
	{
		const bool AllowInput = !GameClient()->m_Menus.HasActivePopup();

		// ---------------------------------------------------------------------
		// SOL KANAT: [ Oyna ] [ Ayarlar ] [ Sunucu ] (Falconia Altın -> Çelik -> Gece Zırhı)
		// ---------------------------------------------------------------------
		const float WingSpacing = 48.0f;
		float LeftFinalOrigin = CenterX - WingSpacing - BtnW * 3.0f;
		float CurLeft0 = (CenterX - WingSpacing) - ((CenterX - WingSpacing) - LeftFinalOrigin) * EaseOut;
		float CurLeft1 = CurLeft0 + BtnW;
		float CurLeft2 = CurLeft0 + BtnW * 2.0f;

		// 0: Play (Royal Falconia Gold)
		static CButtonContainer s_BtnMainPlay;
		if(RenderParallelogramButton(0, &s_BtnMainPlay, FontIcon::PLAY, "Oyna", CurLeft0, BtnW, ColorRGBA(0.72f, 0.56f, 0.22f, 0.95f)) || (AllowInput && (Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || CheckHotKey(KEY_P))))
		{
			GameClient()->m_Menus.SetShowStart(false);
			GameClient()->m_Menus.SetMenuPage(CMenus::PAGE_INTERNET);
		}

		// 1: Ayarlar (Silvered Royal Steel)
		static CButtonContainer s_BtnMainSettings;
		if(RenderParallelogramButton(1, &s_BtnMainSettings, FontIcon::GEAR, "Ayarlar", CurLeft1, BtnW, ColorRGBA(0.22f, 0.27f, 0.40f, 0.95f)) || (AllowInput && CheckHotKey(KEY_S)))
		{
			GameClient()->m_Menus.m_ShowSettingsDrawer = false;
			GameClient()->m_Menus.SetShowStart(false);
			GameClient()->m_Menus.SetMenuPage(CMenus::PAGE_SETTINGS);
		}

		// 2: Local Server (Midnight Knight Slate)
		static CButtonContainer s_BtnMainLocal;
		if(RenderParallelogramButton(2, &s_BtnMainLocal, FontIcon::NETWORK_WIRED, "Sunucu", CurLeft2, BtnW, ColorRGBA(0.13f, 0.16f, 0.26f, 0.95f)) || (AllowInput && CheckHotKey(KEY_L)))
		{
			if(!GameClient()->m_LocalServer.IsServerRunning())
			{
				GameClient()->m_LocalServer.RunServer({"sv_register 0"});
			}
			Client()->Connect("localhost");
		}

		// ---------------------------------------------------------------------
		// SAĞ KANAT: [ Editör ] [ Demo ] [ Çıkış ] (Gece Zırhı -> Çelik -> Kraliyet Altını)
		// ---------------------------------------------------------------------
		float RightFinalOrigin = CenterX + WingSpacing;
		float CurRight0 = (CenterX + WingSpacing) + (RightFinalOrigin - (CenterX + WingSpacing)) * EaseOut;
		float CurRight1 = CurRight0 + BtnW;
		float CurRight2 = CurRight0 + BtnW * 2.0f;

		// 3: Editör (Midnight Knight Slate)
		static CButtonContainer s_BtnMainEditor;
		if(RenderParallelogramButton(3, &s_BtnMainEditor, FontIcon::PEN_TO_SQUARE, "Editör", CurRight0, BtnW, ColorRGBA(0.13f, 0.16f, 0.26f, 0.95f)) || (AllowInput && CheckHotKey(KEY_E)))
		{
			g_Config.m_ClEditor = 1;
		}

		// 4: Demo (Silvered Royal Steel)
		static CButtonContainer s_BtnMainDemo;
		if(RenderParallelogramButton(4, &s_BtnMainDemo, FontIcon::CLAPPERBOARD, "Demo", CurRight1, BtnW, ColorRGBA(0.22f, 0.27f, 0.40f, 0.95f)) || (AllowInput && CheckHotKey(KEY_D)))
		{
			GameClient()->m_Menus.SetShowStart(false);
			GameClient()->m_Menus.SetMenuPage(CMenus::PAGE_DEMOS);
		}

		// 5: Çıkış (Royal Falconia Gold)
		static CButtonContainer s_BtnMainQuit;
		if(RenderParallelogramButton(5, &s_BtnMainQuit, FontIcon::POWER_OFF, "Çıkış", CurRight2, BtnW, ColorRGBA(0.72f, 0.56f, 0.22f, 0.95f)) || (AllowInput && CheckHotKey(KEY_Q)))
		{
			GameClient()->m_Menus.RequestQuit();
		}
	}

	// -------------------------------------------------------------------------
	// 6. MERKEZ FALCONIA ARMASI: BASS BOUNCE + HOVER SCALE + KANAT AÇ/KAPA
	// -------------------------------------------------------------------------
	CUIRect LogoHitRect(LogoCenter.x - LogoRadius, LogoCenter.y - LogoRadius, LogoRadius * 2.0f, LogoRadius * 2.0f);
	bool LogoHovered = !GameClient()->m_Menus.HasActivePopup() && (distance(vec2(Ui()->MouseX(), Ui()->MouseY()), LogoCenter) <= LogoRadius);
	if(LogoHovered)
		MouseOverMenu = true;

	static float s_LogoHoverAnim = 0.0f;
	s_LogoHoverAnim = std::lerp(s_LogoHoverAnim, LogoHovered ? 1.0f : 0.0f, minimum(1.0f, FrameTime * 12.0f));

	// Bass bounce pulse based on audio level
	float AudioBounce = EffectiveAudio * 12.0f;
	float RenderRadius = (LogoRadius + AudioBounce) * (1.0f + 0.07f * s_LogoHoverAnim);

	// Multi-pass radiant glowing halo (pulses intensely with music) - Falconia Celestial Gold & Silver Halo
	for(int g = 4; g >= 1; --g)
	{
		float GlowSpread = g * (4.5f + EffectiveAudio * 9.0f + 1.5f * s_LogoHoverAnim);
		CUIRect GlowRect(LogoCenter.x - RenderRadius - GlowSpread, LogoCenter.y - RenderRadius - GlowSpread,
			(RenderRadius + GlowSpread) * 2.0f, (RenderRadius + GlowSpread) * 2.0f);
		float GlowAlpha = (0.09f + EffectiveAudio * 0.20f + 0.08f * s_LogoHoverAnim) * (1.0f - (g - 1) * 0.22f);
		ColorRGBA HaloCol = (g <= 2) ? ColorRGBA(0.95f, 0.80f, 0.42f, GlowAlpha) : ColorRGBA(0.84f, 0.90f, 1.0f, GlowAlpha * 0.85f);
		GlowRect.Draw(HaloCol, IGraphics::CORNER_ALL, GlowRect.w / 2.0f);
	}

	// Outer Royal Falconia Gold Border Ring
	CUIRect WhiteBorderRect(LogoCenter.x - RenderRadius, LogoCenter.y - RenderRadius, RenderRadius * 2.0f, RenderRadius * 2.0f);
	ColorRGBA RingColor = (s_MenuExpanded || LogoHovered) ? ColorRGBA(0.98f, 0.84f, 0.46f, 1.0f) : ColorRGBA(0.84f, 0.68f, 0.34f, 0.95f);
	WhiteBorderRect.Draw(RingColor, IGraphics::CORNER_ALL, RenderRadius);

	// Inner Disc - Midnight Sapphire Armor
	CUIRect InnerCircle;
	const float InnerRad = RenderRadius - 4.5f;
	InnerCircle.x = LogoCenter.x - InnerRad;
	InnerCircle.y = LogoCenter.y - InnerRad;
	InnerCircle.w = InnerRad * 2.0f;
	InnerCircle.h = InnerRad * 2.0f;
	ColorRGBA InnerDiscCol = s_MenuExpanded ? ColorRGBA(0.10f, 0.13f, 0.21f, 1.0f) : ColorRGBA(0.055f, 0.068f, 0.115f, 1.0f);
	InnerCircle.Draw(InnerDiscCol, IGraphics::CORNER_ALL, InnerRad);

	// Falconia White Hawk Shield Crest (auto-forged silver/gold from gui/logo.png)
	if(!m_LogoTexture.IsValid() || m_LogoTexture.IsNullTexture())
	{
		m_LogoTexture = FalconiaLoadCrestTexture(Graphics());
	}

	if(m_LogoTexture.IsValid() && !m_LogoTexture.IsNullTexture())
	{
		Graphics()->TextureSet(m_LogoTexture);
		Graphics()->BlendNormal();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1, 1, 1, 1);
		const float ImgSize = InnerRad * 1.44f;
		IGraphics::CQuadItem Quad(LogoCenter.x - ImgSize / 2.0f, LogoCenter.y - ImgSize / 2.0f, ImgSize, ImgSize);
		Graphics()->QuadsDrawTL(&Quad, 1);
		Graphics()->QuadsEnd();
	}

	// Subtle Falconia Royal Inscription beneath the crest
	{
		// Koyu radyal scrim — yazıyı arka plan çiziminden ayırır
		CUIRect ScrimRect(CenterX - 190.0f, LogoCenter.y + RenderRadius + 8.0f, 380.0f, 36.0f);
		ScrimRect.Draw(ColorRGBA(0.04f, 0.06f, 0.10f, 0.55f), IGraphics::CORNER_ALL, 10.0f);
		CUIRect BrandRect(CenterX - 180.0f, LogoCenter.y + RenderRadius + 14.0f, 360.0f, 22.0f);
		CUIRect VerRect(CenterX - 180.0f, BrandRect.y + 18.0f, 360.0f, 14.0f);
		TextRender()->TextColor(0.96f, 0.94f, 0.88f, 0.92f);
		Ui()->DoLabel(&BrandRect, "F A L C O N I A", 15.0f, TEXTALIGN_MC);
		TextRender()->TextColor(0.92f, 0.78f, 0.44f, 0.82f);
		Ui()->DoLabel(&VerRect, "v" CLIENT_RELEASE_VERSION "  •  WHITE HAWK EDITION", 9.5f, TEXTALIGN_MC);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}

	// Click Logo to toggle Open/Closed!
	static CButtonContainer s_BtnLogoClick;
	if(!GameClient()->m_Menus.HasActivePopup() && (Ui()->DoButtonLogic(&s_BtnLogoClick, 0, &LogoHitRect, BUTTONFLAG_LEFT) & 1))
	{
		s_MenuExpanded = !s_MenuExpanded;
	}

	// Click outside on background to collapse
	if(!GameClient()->m_Menus.HasActivePopup() && s_MenuExpanded && Ui()->MouseButtonClicked(0) && !MouseOverMenu)
	{
		s_MenuExpanded = false;
	}
}



bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() && // no modifier
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
