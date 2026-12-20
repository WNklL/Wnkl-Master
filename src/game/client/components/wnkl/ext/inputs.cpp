#include "inputs.h"
#include <base/math.h>
#include <engine/shared/config.h>
#include <algorithm>
#include <cmath>

namespace
{
	float FastModeOffsetTicks()
	{
		if(g_Config.m_WnklInputs != WNKL_INPUTS_FAST || g_Config.m_TcFastInputAmount <= 0)
			return 0.0f;
		return g_Config.m_TcFastInputAmount / 20.0f;
	}

	float BestModeOffsetTicks()
	{
		if(g_Config.m_WnklInputs != WNKL_INPUTS_BEST || g_Config.m_WnklProInputAmount <= 0)
			return 0.0f;

		float Offset = g_Config.m_WnklProInputAmount / 100.0f;
		if(g_Config.m_WnklProInputSmoothing > 0)
			Offset *= 1.0f - (g_Config.m_WnklProInputSmoothing / 200.0f);
		if(g_Config.m_WnklProInputLatencyComp > 0)
			Offset *= 1.0f + (g_Config.m_WnklProInputLatencyComp / 100.0f);

		return Offset;
	}

	float SaikoModeOffsetTicks()
	{
		if(g_Config.m_WnklInputs != WNKL_INPUTS_SAIKO || g_Config.m_WnklSaikoInputAmount <= 0)
			return 0.0f;
		return g_Config.m_WnklSaikoInputAmount / 100.0f;
	}

	float DeltaModeOffsetTicks()
	{
		if(g_Config.m_WnklInputs != WNKL_INPUTS_DELTA || g_Config.m_WnklDeltaInputAmount <= 0)
			return 0.0f;
		return g_Config.m_WnklDeltaInputAmount / 100.0f;
	}

	float FModeOffsetTicks()
	{
		if(g_Config.m_WnklInputs != WNKL_INPUTS_F || g_Config.m_WnklFInputAmount <= 0)
			return 0.0f;
		return g_Config.m_WnklFInputAmount / 1000.0f;
	}
}

float WnklInputs::EffectiveOffsetTicks()
{
	switch(g_Config.m_WnklInputs)
	{
	case WNKL_INPUTS_FAST: return FastModeOffsetTicks();
	case WNKL_INPUTS_BEST: return BestModeOffsetTicks();
	case WNKL_INPUTS_SAIKO: return SaikoModeOffsetTicks();
	case WNKL_INPUTS_DELTA: return DeltaModeOffsetTicks();
	case WNKL_INPUTS_F: return FModeOffsetTicks();
	default: return 0.0f;
	}
}

int WnklInputs::PredictionTicks(float OffsetTicks)
{
	if(OffsetTicks <= 0.0f)
		return 0;
	return (int)std::ceil(OffsetTicks);
}

int WnklInputs::PredictionTicksOthers(float OffsetTicks)
{
	return PredictionTicks(OffsetTicks);
}

void WnklInputs::ApplyOffset(float OffsetTicks, int &Tick, float &Intra)
{
	if(OffsetTicks <= 0.0f)
		return;

	const int WholeTicks = (int)OffsetTicks;
	const float OffsetIntra = OffsetTicks - WholeTicks;
	const float CombinedIntra = Intra + OffsetIntra;
	const int CarryOverTicks = (int)CombinedIntra;

	Tick += WholeTicks + CarryOverTicks;
	Intra = CombinedIntra - CarryOverTicks;
}

float WnklInputs::BestInterpolationAmount(float Fraction, float DeltaLength, bool Enable)
{
	if(!Enable)
		return Fraction;

	const float T = std::clamp(Fraction, 0.0f, 1.0f);
	const float T2 = T * T;
	const float CubicT = 3.0f * T2 - 2.0f * T2 * T;
	switch(std::clamp(g_Config.m_WnklProInputInterpolation, 1, 3))
	{
	case 2:
		return CubicT;
	case 3:
		return mix(T, CubicT, std::clamp(DeltaLength / 1000.0f, 0.0f, 1.0f));
	default:
		return T;
	}
}

vec2 WnklInputs::BestInterpolate(vec2 PrevPos, vec2 CurPos, float Fraction, bool Enable)
{
	return mix(PrevPos, CurPos, BestInterpolationAmount(Fraction, length(CurPos - PrevPos), Enable));
}

float WnklInputs::BestInterpolate(float PrevPos, float CurPos, float Fraction, bool Enable)
{
	return mix(PrevPos, CurPos, BestInterpolationAmount(Fraction, absolute(CurPos - PrevPos), Enable));
}

bool WnklInputs::FastOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_FAST && g_Config.m_TcFastInputOthers != 0; }
bool WnklInputs::BestOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_BEST && g_Config.m_WnklProInputOthers != 0; }
bool WnklInputs::SaikoOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_SAIKO && g_Config.m_WnklSaikoInputOthers != 0; }
bool WnklInputs::DeltaOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_DELTA && g_Config.m_WnklDeltaInputOthers != 0; }
bool WnklInputs::FOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_F && g_Config.m_WnklFInputOthers != 0; }
bool WnklInputs::CloudOthers() { return g_Config.m_WnklInputs == WNKL_INPUTS_CLOUD && g_Config.m_WnklCloudInputOthers != 0; }
bool WnklInputs::AnyOthers() { return FastOthers() || BestOthers() || SaikoOthers() || DeltaOthers() || FOthers() || CloudOthers(); }
bool WnklInputs::ImmediateOthers() { return BestOthers() || SaikoOthers() || DeltaOthers(); }
