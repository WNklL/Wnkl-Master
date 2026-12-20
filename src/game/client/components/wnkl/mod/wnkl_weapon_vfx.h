#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_WEAPON_VFX_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_WEAPON_VFX_H

#include <base/color.h>
#include <base/vmath.h>

class CGameClient;

class CWnklModWeaponVfx
{
public:
	enum EGlowMode
	{
		MODE_CLASSIC = 0,
		MODE_PRISM = 1,
		MODE_PULSE = 2,
		MODE_CRYSTAL = 3,
		NUM_MODES
	};

	void Init(CGameClient *pClient);
	void Reset();

	bool RenderWeaponLaser(vec2 From, vec2 Pos, ColorRGBA OuterColor, ColorRGBA InnerColor, float TicksBody, float TicksHead, int Type) const;
	void RenderLaser(vec2 From, vec2 Pos, const ColorRGBA &OuterColor, const ColorRGBA &InnerColor, float WidthScale, float TicksHead, int Mode, float Power) const;
	void RenderImpactStar(vec2 Pos, const ColorRGBA &Color, float Scale, float TicksHead) const;
	void RenderLaserRings(vec2 Pos, const ColorRGBA &Color, float PowerScale, float TicksHead, int Mode) const;
	void RenderRocketTrail(vec2 StartPos, vec2 StartVel, float Curvature, float Speed, float Time, float Alpha) const;
	void RenderRocketTrajectory(const vec2 *pPoints, const float *pAlphas, int NumPoints, int Mode, float Power) const;

private:
	CGameClient *m_pClient = nullptr;
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_WEAPON_VFX_H
