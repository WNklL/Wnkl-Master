#ifndef GAME_CLIENT_COMPONENTS_WNKL_EXT_INPUTS_H
#define GAME_CLIENT_COMPONENTS_WNKL_EXT_INPUTS_H

#include <base/vmath.h>
#include <engine/shared/config.h>

namespace WnklInputs
{
	float EffectiveOffsetTicks();
	int PredictionTicks(float OffsetTicks);
	int PredictionTicksOthers(float OffsetTicks);
	void ApplyOffset(float OffsetTicks, int &Tick, float &Intra);

	float BestInterpolationAmount(float Fraction, float DeltaLength, bool Enable);
	vec2 BestInterpolate(vec2 PrevPos, vec2 CurPos, float Fraction, bool Enable);
	float BestInterpolate(float PrevPos, float CurPos, float Fraction, bool Enable);

	bool FastOthers();
	bool BestOthers();
	bool SaikoOthers();
	bool DeltaOthers();
	bool FOthers();
	bool CloudOthers();
	bool AnyOthers();
	bool ImmediateOthers();
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_EXT_INPUTS_H
