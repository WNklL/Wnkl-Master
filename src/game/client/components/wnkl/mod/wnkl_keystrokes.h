#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_KEYSTROKES_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_KEYSTROKES_H

#include <cstdint>
#include <deque>

class CGameClient;

class CWnklModKeystrokes
{
public:
	void Init(CGameClient *pGameClient);
	void Reset();
	void OnRender();

	void GetBounds(float &OutX, float &OutY, float &OutW, float &OutH) const;

private:
	CGameClient *m_pClient = nullptr;

	void DrawKey(float X, float Y, float W, float H, float ActiveVal, const char *pLabel, const char *pSubLabel = nullptr);

	// Smoothed key press animations
	float m_SmoothedLeft = 0.0f;
	float m_SmoothedRight = 0.0f;
	float m_SmoothedUp = 0.0f;
	float m_SmoothedDown = 0.0f;
	float m_SmoothedJump = 0.0f;
	float m_SmoothedFire = 0.0f;
	float m_SmoothedHook = 0.0f;

	int64_t m_LastAnimTime = 0;

	// CPS tracking (Clicks Per Second)
	std::deque<int64_t> m_aLmbClicks;
	std::deque<int64_t> m_aRmbClicks;
	bool m_PrevFireActive = false;
	bool m_PrevHookActive = false;
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_KEYSTROKES_H
