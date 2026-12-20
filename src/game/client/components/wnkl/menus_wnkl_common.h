#ifndef GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_COMMON_H
#define GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_COMMON_H

#include <base/color.h>
#include <base/math.h>
#include <engine/graphics.h>
#include <engine/image.h>
#include <engine/storage.h>
#include <game/client/ui_rect.h>
#include <algorithm>
#include <cmath>

constexpr float WNKL_MENU_FONT_SIZE = 14.0f;
constexpr float WNKL_MENU_SMALL_FONT_SIZE = 13.0f;
constexpr float WNKL_MENU_LINE_SIZE = 20.0f;
constexpr float WNKL_MENU_HEADLINE_FONT_SIZE = 20.0f;
constexpr float WNKL_MENU_HEADLINE_HEIGHT = WNKL_MENU_HEADLINE_FONT_SIZE;
constexpr float WNKL_MENU_MARGIN = 10.0f;
constexpr float WNKL_MENU_MARGIN_SMALL = 5.0f;
constexpr float WNKL_MENU_MARGIN_BETWEEN_VIEWS = 20.0f;
constexpr float WNKL_MENU_SECTION_PADDING = 12.0f;
constexpr float WNKL_MENU_SECTION_ROUNDING = 10.0f;
constexpr float WNKL_MENU_SECTION_SPACING = 14.0f;
constexpr float WNKL_MENU_TAB_WIDTH = 96.0f;
constexpr float WNKL_MENU_CONTENT_WIDTH_NARROW = 460.0f;
constexpr float WNKL_MENU_CONTENT_WIDTH_WIDE = 560.0f;
constexpr float WNKL_MENU_DEVELOPER_TEE_SIZE = 50.0f;
constexpr float WNKL_MENU_DEVELOPER_CARD_SIZE = WNKL_MENU_DEVELOPER_TEE_SIZE + WNKL_MENU_MARGIN_SMALL;

inline void WnklMenuConstrainWidth(const CUIRect &View, CUIRect &Result, float MaxWidth)
{
	Result = View;
	if(Result.w > MaxWidth)
	{
		Result.VMargin((Result.w - MaxWidth) / 2.0f, &Result);
	}
}

// =============================================================================
// Falconia (White Hawk / Kingdom of Light) Crest Loader
// Automatically re-forges legacy crimson Hawk-crest PNGs into luminous White
// Hawk Silver-Ivory & Royal Falconia Gold while preserving custom non-crimson logos.
// =============================================================================
inline IGraphics::CTextureHandle FalconiaLoadCrestTexture(IGraphics *pGraphics, const char *pPreferredPath = nullptr)
{
	if(!pGraphics)
		return IGraphics::CTextureHandle();

	const char *apPaths[4] = {
		pPreferredPath,
		"gui/logo.png",
		"wnkl/logo_icon.png",
		"wnkl/wnkl_logo.png",
	};

	for(const char *pPath : apPaths)
	{
		if(!pPath || pPath[0] == '\0')
			continue;

		CImageInfo Img;
		if(pGraphics->LoadPng(Img, pPath, IStorage::TYPE_ALL))
		{
			if(Img.m_Format == CImageInfo::FORMAT_RGBA && Img.m_pData != nullptr && Img.m_Width > 0 && Img.m_Height > 0)
			{
				const size_t TotalPixels = Img.m_Width * Img.m_Height;
				size_t VisiblePixels = 0;
				size_t CrimsonPixels = 0;
				for(size_t i = 0; i < TotalPixels; ++i)
				{
					const uint8_t *pPx = Img.m_pData + i * 4;
					if(pPx[3] > 24)
					{
						++VisiblePixels;
						if(pPx[0] > 70 && pPx[0] > (uint16_t)pPx[1] * 2 && pPx[0] > (uint16_t)pPx[2] * 2)
							++CrimsonPixels;
					}
				}

				if(VisiblePixels > 0 && CrimsonPixels * 4 > VisiblePixels)
				{
					const float InvH = Img.m_Height > 1 ? 1.0f / (float)(Img.m_Height - 1) : 0.0f;
					for(size_t y = 0; y < Img.m_Height; ++y)
					{
						const float Vy = (float)y * InvH;
						for(size_t x = 0; x < Img.m_Width; ++x)
						{
							uint8_t *pPx = Img.m_pData + (y * Img.m_Width + x) * 4;
							if(pPx[3] == 0)
								continue;

							const float RedSignal = std::clamp((float)pPx[0] / 172.0f, 0.0f, 1.0f);
							// Base blend: Deep Midnight Armor (sword/wings silhouette) -> White Hawk Platinum-Ivory (shield/feathers)
							const float IvoryR = 250.0f - 18.0f * Vy;
							const float IvoryG = 248.0f - 14.0f * Vy;
							const float IvoryB = 255.0f - 10.0f * Vy;
							float OutR = std::lerp(15.0f, IvoryR, RedSignal);
							float OutG = std::lerp(20.0f, IvoryG, RedSignal);
							float OutB = std::lerp(36.0f, IvoryB, RedSignal);

							// Burnished Royal Falconia Gold bevel along the sword & feather edges
							if(RedSignal > 0.10f && RedSignal < 0.78f)
							{
								const float EdgeT = (RedSignal - 0.10f) / 0.68f;
								const float GoldWeight = std::sin(EdgeT * pi) * 0.82f;
								OutR = std::lerp(OutR, 238.0f, GoldWeight);
								OutG = std::lerp(OutG, 196.0f, GoldWeight);
								OutB = std::lerp(OutB, 98.0f, GoldWeight);
							}

							pPx[0] = (uint8_t)std::clamp(OutR, 0.0f, 255.0f);
							pPx[1] = (uint8_t)std::clamp(OutG, 0.0f, 255.0f);
							pPx[2] = (uint8_t)std::clamp(OutB, 0.0f, 255.0f);
						}
					}
				}

				IGraphics::CTextureHandle Tex = pGraphics->LoadTextureRawMove(Img, 0, pPath);
				if(Tex.IsValid() && !Tex.IsNullTexture())
					return Tex;
			}
			else
			{
				Img.Free();
			}
		}

		IGraphics::CTextureHandle FallbackTex = pGraphics->LoadTexture(pPath, IStorage::TYPE_ALL);
		if(FallbackTex.IsValid() && !FallbackTex.IsNullTexture())
			return FallbackTex;
	}

	return IGraphics::CTextureHandle();
}

inline void WnklMenuBeginSection(CUIRect &View, CUIRect &Section, CUIRect &Content, float Height)
{
	View.HSplitTop(Height, &Section, &View);
	// Falconia Celestial Midnight Card Background with Burnished Royal Gold Outline
	Section.Draw(ColorRGBA(0.055f, 0.068f, 0.115f, 0.92f), IGraphics::CORNER_ALL, 8.0f);
	Section.DrawOutline(ColorRGBA(0.82f, 0.66f, 0.30f, 0.45f));
	Section.Margin(WNKL_MENU_SECTION_PADDING, &Content);
}

// =============================================================================
// Falconia — White Hawk & Celestial Citadel Visual Art Elements
// =============================================================================

inline void WnklDrawGothicSpiderweb(IGraphics *pGraphics, const CUIRect &Container)
{
	if(!pGraphics)
		return;

	// Falconia Top-Right White Hawk Wing Filigree & Celestial Arc
	const vec2 Origin(Container.x + Container.w - 4.0f, Container.y + 4.0f);
	const float MaxRadius = 118.0f;
	const int NumFeathers = 9;
	const float AngleStart = pi * 0.54f; // Sweeping downward-left
	const float AngleEnd = pi * 0.98f;   // Sweeping leftward along top edge

	pGraphics->TextureClear();
	pGraphics->LinesBegin();

	vec2 aFeatherDirs[NumFeathers];
	float aFeatherLens[NumFeathers];
	for(int i = 0; i < NumFeathers; ++i)
	{
		const float Frac = (float)i / (float)(NumFeathers - 1);
		const float Angle = AngleStart + Frac * (AngleEnd - AngleStart);
		aFeatherDirs[i] = vec2(std::cos(Angle), std::sin(Angle));
		// Graceful wing taper: longest sweep in the middle-upper feathers
		const float WingCurve = 0.62f + 0.38f * std::sin(Frac * pi * 0.85f + 0.25f);
		aFeatherLens[i] = MaxRadius * WingCurve;

		const vec2 Tip = Origin + aFeatherDirs[i] * aFeatherLens[i];
		const vec2 Mid = Origin + aFeatherDirs[i] * (aFeatherLens[i] * 0.52f) + vec2(-aFeatherDirs[i].y, aFeatherDirs[i].x) * (4.5f * (1.0f - Frac * 0.4f));

		// Alternating luminous White Hawk Ivory & Royal Falconia Gold feather shafts
		const ColorRGBA ShaftCol = (i % 2 == 0)
			? ColorRGBA(0.95f, 0.82f, 0.48f, 0.42f)
			: ColorRGBA(0.88f, 0.92f, 1.0f, 0.36f);
		pGraphics->SetColor(ShaftCol);

		IGraphics::CLineItem Seg1(Origin.x, Origin.y, Mid.x, Mid.y);
		IGraphics::CLineItem Seg2(Mid.x, Mid.y, Tip.x, Tip.y);
		pGraphics->LinesDraw(&Seg1, 1);
		pGraphics->LinesDraw(&Seg2, 1);

		// Subtle feather barb accent near tip
		const vec2 BarbBase = Origin + aFeatherDirs[i] * (aFeatherLens[i] * 0.76f);
		const vec2 Perp(-aFeatherDirs[i].y, aFeatherDirs[i].x);
		const vec2 BarbTip = Tip + Perp * 4.0f;
		pGraphics->SetColor(ColorRGBA(0.96f, 0.94f, 0.88f, 0.24f));
		IGraphics::CLineItem Barb(BarbBase.x, BarbBase.y, BarbTip.x, BarbTip.y);
		pGraphics->LinesDraw(&Barb, 1);
	}

	// Celestial Golden Halo Arcs framing the Hawk wing
	const float aHaloRadii[] = {28.0f, 54.0f, 82.0f};
	for(size_t rIdx = 0; rIdx < 3; ++rIdx)
	{
		const float R = aHaloRadii[rIdx];
		const float Alpha = (rIdx == 1) ? 0.38f : 0.24f;
		pGraphics->SetColor(rIdx == 1 ? ColorRGBA(0.95f, 0.80f, 0.42f, Alpha) : ColorRGBA(0.82f, 0.88f, 1.0f, Alpha));
		for(int i = 0; i < NumFeathers - 1; ++i)
		{
			const vec2 P1 = Origin + aFeatherDirs[i] * R;
			const vec2 P2 = Origin + aFeatherDirs[i + 1] * R;
			IGraphics::CLineItem Arc(P1.x, P1.y, P2.x, P2.y);
			pGraphics->LinesDraw(&Arc, 1);
		}
	}

	pGraphics->LinesEnd();

	// Radiant Celestial Starlight Motes along the wing crest
	const vec2 aStarPoints[] = {
		Origin + aFeatherDirs[1] * 54.0f,
		Origin + aFeatherDirs[3] * 82.0f,
		Origin + aFeatherDirs[5] * 54.0f,
		Origin + aFeatherDirs[7] * 82.0f,
		Origin + aFeatherDirs[4] * 28.0f,
	};
	for(size_t s = 0; s < 5; ++s)
	{
		const vec2 &Pt = aStarPoints[s];
		const bool IsGold = (s % 2 == 0);
		CUIRect Halo(Pt.x - 2.6f, Pt.y - 2.6f, 5.2f, 5.2f);
		Halo.Draw(IsGold ? ColorRGBA(0.95f, 0.80f, 0.42f, 0.22f) : ColorRGBA(0.85f, 0.92f, 1.0f, 0.20f), IGraphics::CORNER_ALL, 2.6f);
		CUIRect Core(Pt.x - 1.2f, Pt.y - 1.2f, 2.4f, 2.4f);
		Core.Draw(IsGold ? ColorRGBA(1.0f, 0.88f, 0.56f, 0.88f) : ColorRGBA(0.96f, 0.98f, 1.0f, 0.85f), IGraphics::CORNER_ALL, 1.2f);
	}
}

inline void WnklDrawGothicBloodDrips(const CUIRect &Container)
{
	// Falconia Royal Gold Crown Trim & Celestial Feather Motes along top edge
	const float TrimWidth = std::max(0.0f, Container.w - 140.0f);
	if(TrimWidth > 24.0f)
	{
		CUIRect TopGoldBar(Container.x + 12.0f, Container.y + 1.0f, TrimWidth, 1.5f);
		TopGoldBar.Draw(ColorRGBA(0.92f, 0.76f, 0.38f, 0.55f), IGraphics::CORNER_ALL, 0.75f);
	}

	struct SLightPendant
	{
		float m_RelX;
		float m_Len;
		bool m_Gold;
	};
	const SLightPendant aPendants[] = {
		{90.0f, 10.0f, true},
		{185.0f, 6.0f, false},
		{290.0f, 12.0f, true},
		{410.0f, 7.0f, false},
		{530.0f, 11.0f, true},
		{650.0f, 6.5f, false},
		{760.0f, 9.5f, true},
	};

	for(const auto &P : aPendants)
	{
		const float Px = Container.x + P.m_RelX;
		if(Px > Container.x + Container.w - 135.0f)
			continue;

		// Fine gilded filigree drop line
		CUIRect Stem(Px, Container.y + 2.0f, 1.2f, P.m_Len);
		Stem.Draw(P.m_Gold ? ColorRGBA(0.92f, 0.76f, 0.38f, 0.45f) : ColorRGBA(0.84f, 0.90f, 1.0f, 0.35f), IGraphics::CORNER_B, 0.6f);

		// Starlight bead at tip
		CUIRect Bead(Px - 1.4f, Container.y + 2.0f + P.m_Len - 1.4f, 4.0f, 4.0f);
		Bead.Draw(P.m_Gold ? ColorRGBA(0.98f, 0.85f, 0.48f, 0.78f) : ColorRGBA(0.94f, 0.97f, 1.0f, 0.72f), IGraphics::CORNER_ALL, 2.0f);
	}
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_COMMON_H
