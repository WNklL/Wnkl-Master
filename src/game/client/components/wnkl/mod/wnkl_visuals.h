#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_VISUALS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_VISUALS_H

#include <base/color.h>
#include <base/vmath.h>
#include <engine/input.h>

class CGameClient;

class CWnklModVisuals
{
public:
	CWnklModVisuals();

	void Init(CGameClient *pClient);
	void Reset();
	void OnRender();

	bool IsHudEditorActive() const { return m_HudEditorActive; }
	void ActivateHudEditor();
	void DeactivateHudEditor();
	void ToggleHudEditor();
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType);
	bool OnInput(const IInput::CEvent &Event);

	enum EHudEditorElement
	{
		HUD_ELEM_KEYSTROKES = 0,
	};

	void SetSelectedHudElement(int Elem) { m_SelectedHudElement = Elem; }
	int GetSelectedHudElement() const { return m_SelectedHudElement; }

private:
	CGameClient *m_pClient = nullptr;

	// Keystrokes HUD Editor state (invoked from Falconia VFX menu)
	int m_SelectedHudElement = HUD_ELEM_KEYSTROKES;
	bool m_HudEditorActive = false;
	bool m_CardDragging = false;
	vec2 m_CardDragOffset = vec2(0.0f, 0.0f);
	int m_ResizeCorner = -1; // -1 = none, 0 = TL, 1 = TR, 2 = BL, 3 = BR
	vec2 m_ResizeStartCenter = vec2(0.0f, 0.0f);
	float m_ResizeStartDist = 1.0f;
	int m_ResizeStartScale = 100;
	bool m_MouseDownLast = false;

	void RenderHudEditorOverlay(float ScreenW, float ScreenH, vec2 MousePos);
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_VISUALS_H
