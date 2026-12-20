#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_3D_PARTICLES_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_3D_PARTICLES_H

#include <base/color.h>
#include <base/vmath.h>

#include <vector>

class CGameClient;

class CWnklMod3DParticles
{
public:
	enum EShape
	{
		SHAPE_CUBE = 1,
		SHAPE_HEART = 2,
		SHAPE_MIXED = 3,
	};

	void Init(CGameClient *pClient);
	void Reset();
	void OnRender();

private:
	struct SParticle
	{
		vec3 m_Pos;
		vec3 m_Vel;
		vec3 m_Rot;
		vec3 m_RotVel;
		ColorRGBA m_Color;
		float m_Size;
		int m_Type;
	};

	CGameClient *m_pClient = nullptr;
	std::vector<SParticle> m_vParticles;
	vec2 m_LastLocalPos = vec2(0.0f, 0.0f);
	bool m_HasLastLocalPos = false;
	bool m_HasConfigSnapshot = false;

	int m_LastType = 0;
	int m_LastSizeMax = 0;
	int m_LastDensity = 0;
	int m_LastColorMode = 0;
	unsigned m_LastColor = 0;
	int m_LastAutoCount = 0;

	void ResetParticles();
	void RenderParticles(float CullMinX, float CullMaxX, float CullMinY, float CullMaxY, float BaseAlpha);
	ColorRGBA MakeParticleColor();
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_3D_PARTICLES_H
