#ifndef GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_MATH_H
#define GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_MATH_H

#include <base/vmath.h>

#include <algorithm>
#include <cmath>

namespace TouchControlsMath
{
inline constexpr int BUTTON_SIZE_SCALE = 1000000;
inline constexpr int BUTTON_SIZE_MINIMUM = 40000;
inline constexpr int BUTTON_SIZE_MAXIMUM = 500000;
inline constexpr float REFERENCE_ASPECT = 16.0f / 9.0f;

enum class EButtonShape
{
	RECT,
	CIRCLE,
	ROUNDED_RECT,
	PILL,
	BORDERLESS,
	NUM_SHAPES
};

enum class EHorizontalAnchor
{
	LEFT,
	CENTER,
	RIGHT,
	NUM_ANCHORS
};

enum class EVerticalAnchor
{
	TOP,
	CENTER,
	BOTTOM,
	NUM_ANCHORS
};

enum class ETriggerMode
{
	HOLD,
	TAP,
	TOGGLE,
	SLIDE_OVER,
	NUM_TRIGGER_MODES
};

struct SScreenRect
{
	float x = 0.0f;
	float y = 0.0f;
	float w = 0.0f;
	float h = 0.0f;
};

struct SUnitRect
{
	int m_X = 0;
	int m_Y = 0;
	int m_W = BUTTON_SIZE_MINIMUM;
	int m_H = BUTTON_SIZE_MINIMUM;
};

inline SScreenRect ComputeSafeScreenRect(vec2 ScreenSize, int NativeScreenW, int NativeScreenH, int InsetLeftPx, int InsetTopPx, int InsetRightPx, int InsetBottomPx, bool SafeAreaEnabled)
{
	if(!SafeAreaEnabled || NativeScreenW <= 0 || NativeScreenH <= 0)
	{
		return {0.0f, 0.0f, ScreenSize.x, ScreenSize.y};
	}

	const float ScaleX = ScreenSize.x / static_cast<float>(NativeScreenW);
	const float ScaleY = ScreenSize.y / static_cast<float>(NativeScreenH);
	const float Left = std::clamp(InsetLeftPx * ScaleX, 0.0f, ScreenSize.x * 0.25f);
	const float Top = std::clamp(InsetTopPx * ScaleY, 0.0f, ScreenSize.y * 0.25f);
	const float Right = std::clamp(InsetRightPx * ScaleX, 0.0f, ScreenSize.x * 0.25f);
	const float Bottom = std::clamp(InsetBottomPx * ScaleY, 0.0f, ScreenSize.y * 0.25f);

	return {
		Left,
		Top,
		std::max(1.0f, ScreenSize.x - Left - Right),
		std::max(1.0f, ScreenSize.y - Top - Bottom),
	};
}

inline SScreenRect CalculateButtonScreenRect(
	const SUnitRect &Unit,
	EButtonShape Shape,
	EHorizontalAnchor AnchorH,
	EVerticalAnchor AnchorV,
	float Scale,
	bool UseExplicitAnchor,
	const SScreenRect &SafeArea)
{
	const float ClampedScale = std::clamp(Scale, 0.5f, 2.5f);
	const float UnitXNorm = static_cast<float>(Unit.m_X) / BUTTON_SIZE_SCALE;
	const float UnitYNorm = static_cast<float>(Unit.m_Y) / BUTTON_SIZE_SCALE;
	const float UnitWNorm = static_cast<float>(Unit.m_W) / BUTTON_SIZE_SCALE;
	const float UnitHNorm = static_cast<float>(Unit.m_H) / BUTTON_SIZE_SCALE;

	float Px = SafeArea.x;
	float Py = SafeArea.y;
	float BtnW = 1.0f;
	float BtnH = 1.0f;

	if(!UseExplicitAnchor)
	{
		const float BaseW = UnitWNorm * SafeArea.w;
		const float BaseH = UnitHNorm * SafeArea.h;
		BtnW = std::min(SafeArea.w, BaseW * ClampedScale);
		BtnH = std::min(SafeArea.h, BaseH * ClampedScale);
		Px = SafeArea.x + UnitXNorm * SafeArea.w - (BtnW - BaseW) * 0.5f;
		Py = SafeArea.y + UnitYNorm * SafeArea.h - (BtnH - BaseH) * 0.5f;
	}
	else
	{
		const float RefW = SafeArea.h * REFERENCE_ASPECT;
		BtnW = std::min(SafeArea.w, UnitWNorm * RefW * ClampedScale);
		BtnH = std::min(SafeArea.h, UnitHNorm * SafeArea.h * ClampedScale);

		switch(AnchorH)
		{
		case EHorizontalAnchor::LEFT:
			Px = SafeArea.x + UnitXNorm * RefW;
			break;
		case EHorizontalAnchor::CENTER:
		{
			const float CenterNorm = UnitXNorm + UnitWNorm * 0.5f - 0.5f;
			Px = SafeArea.x + SafeArea.w * 0.5f + CenterNorm * RefW - BtnW * 0.5f;
			break;
		}
		case EHorizontalAnchor::RIGHT:
		{
			const float MarginRight = (1.0f - (UnitXNorm + UnitWNorm)) * RefW;
			Px = SafeArea.x + SafeArea.w - MarginRight - BtnW;
			break;
		}
		default:
			Px = SafeArea.x + UnitXNorm * SafeArea.w;
			break;
		}

		switch(AnchorV)
		{
		case EVerticalAnchor::TOP:
			Py = SafeArea.y + UnitYNorm * SafeArea.h;
			break;
		case EVerticalAnchor::CENTER:
		{
			const float CenterNorm = UnitYNorm + UnitHNorm * 0.5f - 0.5f;
			Py = SafeArea.y + SafeArea.h * 0.5f + CenterNorm * SafeArea.h - BtnH * 0.5f;
			break;
		}
		case EVerticalAnchor::BOTTOM:
		{
			const float MarginBottom = (1.0f - (UnitYNorm + UnitHNorm)) * SafeArea.h;
			Py = SafeArea.y + SafeArea.h - MarginBottom - BtnH;
			break;
		}
		default:
			Py = SafeArea.y + UnitYNorm * SafeArea.h;
			break;
		}
	}

	if(Shape == EButtonShape::CIRCLE)
	{
		const float MinSide = std::min(BtnW, BtnH);
		if(UseExplicitAnchor)
		{
			if(AnchorH == EHorizontalAnchor::RIGHT)
				Px += BtnW - MinSide;
			else if(AnchorH == EHorizontalAnchor::CENTER || !UseExplicitAnchor)
				Px += (BtnW - MinSide) * 0.5f;
			if(AnchorV == EVerticalAnchor::BOTTOM)
				Py += BtnH - MinSide;
			else if(AnchorV == EVerticalAnchor::CENTER)
				Py += (BtnH - MinSide) * 0.5f;
		}
		else
		{
			Px += (BtnW - MinSide) * 0.5f;
			Py += (BtnH - MinSide) * 0.5f;
		}
		BtnW = MinSide;
		BtnH = MinSide;
	}

	Px = std::clamp(Px, SafeArea.x, SafeArea.x + std::max(0.0f, SafeArea.w - BtnW));
	Py = std::clamp(Py, SafeArea.y, SafeArea.y + std::max(0.0f, SafeArea.h - BtnH));
	return {Px, Py, BtnW, BtnH};
}

inline ivec2 ComputeUnitPosFromScreenTopLeft(
	float ScreenX,
	float ScreenY,
	int UnitW,
	int UnitH,
	EButtonShape Shape,
	EHorizontalAnchor AnchorH,
	EVerticalAnchor AnchorV,
	float Scale,
	bool UseExplicitAnchor,
	const SScreenRect &SafeArea)
{
	const float ClampedScale = std::clamp(Scale, 0.5f, 2.5f);
	const float UnitWNorm = static_cast<float>(UnitW) / BUTTON_SIZE_SCALE;
	const float UnitHNorm = static_cast<float>(UnitH) / BUTTON_SIZE_SCALE;
	const float SafeW = std::max(1.0f, SafeArea.w);
	const float SafeH = std::max(1.0f, SafeArea.h);

	if(!UseExplicitAnchor)
	{
		const float BaseW = UnitWNorm * SafeW;
		const float BaseH = UnitHNorm * SafeH;
		float BtnW = std::min(SafeW, BaseW * ClampedScale);
		float BtnH = std::min(SafeH, BaseH * ClampedScale);
		if(Shape == EButtonShape::CIRCLE)
		{
			const float MinSide = std::min(BtnW, BtnH);
			ScreenX -= (BtnW - MinSide) * 0.5f;
			ScreenY -= (BtnH - MinSide) * 0.5f;
		}
		const float UnscaledLeft = ScreenX + (BtnW - BaseW) * 0.5f;
		const float UnscaledTop = ScreenY + (BtnH - BaseH) * 0.5f;
		const int X = std::clamp(static_cast<int>(std::lround(((UnscaledLeft - SafeArea.x) / SafeW) * BUTTON_SIZE_SCALE)), 0, BUTTON_SIZE_SCALE - UnitW);
		const int Y = std::clamp(static_cast<int>(std::lround(((UnscaledTop - SafeArea.y) / SafeH) * BUTTON_SIZE_SCALE)), 0, BUTTON_SIZE_SCALE - UnitH);
		return {X, Y};
	}

	const float RefW = SafeH * REFERENCE_ASPECT;
	const float BoxW = std::min(SafeW, UnitWNorm * RefW * ClampedScale);
	const float BoxH = std::min(SafeH, UnitHNorm * SafeH * ClampedScale);
	float EffW = BoxW;
	float EffH = BoxH;
	if(Shape == EButtonShape::CIRCLE)
	{
		EffW = EffH = std::min(BoxW, BoxH);
	}

	float UnitXNorm = 0.0f;
	switch(AnchorH)
	{
	case EHorizontalAnchor::LEFT:
		UnitXNorm = (ScreenX - SafeArea.x) / RefW;
		break;
	case EHorizontalAnchor::CENTER:
	{
		const float CenterX = ScreenX + EffW * 0.5f;
		UnitXNorm = 0.5f + (CenterX - (SafeArea.x + SafeW * 0.5f)) / RefW - UnitWNorm * 0.5f;
		break;
	}
	case EHorizontalAnchor::RIGHT:
	{
		const float MarginRight = (SafeArea.x + SafeW) - (ScreenX + EffW);
		UnitXNorm = 1.0f - MarginRight / RefW - UnitWNorm;
		break;
	}
	default:
		break;
	}

	float UnitYNorm = 0.0f;
	switch(AnchorV)
	{
	case EVerticalAnchor::TOP:
		UnitYNorm = (ScreenY - SafeArea.y) / SafeH;
		break;
	case EVerticalAnchor::CENTER:
	{
		const float CenterY = ScreenY + EffH * 0.5f;
		UnitYNorm = 0.5f + (CenterY - (SafeArea.y + SafeH * 0.5f)) / SafeH - UnitHNorm * 0.5f;
		break;
	}
	case EVerticalAnchor::BOTTOM:
	{
		const float MarginBottom = (SafeArea.y + SafeH) - (ScreenY + EffH);
		UnitYNorm = 1.0f - MarginBottom / SafeH - UnitHNorm;
		break;
	}
	default:
		break;
	}

	const int X = std::clamp(static_cast<int>(std::lround(UnitXNorm * BUTTON_SIZE_SCALE)), 0, BUTTON_SIZE_SCALE - UnitW);
	const int Y = std::clamp(static_cast<int>(std::lround(UnitYNorm * BUTTON_SIZE_SCALE)), 0, BUTTON_SIZE_SCALE - UnitH);
	return {X, Y};
}

inline bool ComputeJoystickAimVector(vec2 NormalizedActivePos, int DeadzonePercent, int SensitivityPercent, vec2 &OutDir, float &OutMagnitude)
{
	const vec2 RawVec = (NormalizedActivePos - vec2(0.5f, 0.5f)) * 2.0f;
	const float Len = length(RawVec);
	const float Deadzone = std::clamp(DeadzonePercent / 100.0f, 0.0f, 0.50f);
	if(Len <= Deadzone || Len < 0.0001f)
	{
		OutDir = vec2(0.0f, 0.0f);
		OutMagnitude = 0.0f;
		return false;
	}

	const float Sens = std::clamp(SensitivityPercent / 100.0f, 0.25f, 3.00f);
	const float Rescaled = std::clamp(((Len - Deadzone) / std::max(0.001f, 1.0f - Deadzone)) * Sens, 0.0f, 1.0f);
	OutDir = RawVec / Len;
	OutMagnitude = Rescaled;
	return true;
}

inline vec2 ComputeDirectTouchAimOffset(vec2 FingerPos, vec2 StartPos, int DeadzoneThousandths, int SensPercent, bool &InOutOutsideDeadzone)
{
	const float Deadzone = std::clamp(DeadzoneThousandths / 1000.0f, 0.0f, 0.05f);
	if(!InOutOutsideDeadzone)
	{
		if(distance(FingerPos, StartPos) <= Deadzone)
		{
			FingerPos = StartPos;
		}
		else
		{
			InOutOutsideDeadzone = true;
		}
	}
	const float Sens = std::clamp(SensPercent / 100.0f, 0.25f, 3.00f);
	return (FingerPos - vec2(0.5f, 0.5f)) * Sens;
}

inline int SnapUnitCoord(int Value, int GridStep, bool Enabled)
{
	if(!Enabled || GridStep <= 1)
		return Value;
	return static_cast<int>(std::lround(static_cast<double>(Value) / GridStep)) * GridStep;
}
} // namespace TouchControlsMath

#endif // GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_MATH_H
