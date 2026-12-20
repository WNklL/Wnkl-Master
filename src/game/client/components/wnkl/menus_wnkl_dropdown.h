#ifndef GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_DROPDOWN_H
#define GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_DROPDOWN_H

#include "menus_wnkl_common.h"

#include <base/math.h>
#include <base/system.h>

#include <engine/shared/localization.h>

#include <game/client/components/menus.h>
#include <game/localization.h>

struct SWnklMenuFlagOption
{
	const char *m_pLabel;
	int m_Flag;
};

struct SWnklMenuChoiceOption
{
	const char *m_pLabel;
	int m_Value;
};

struct CWnklMenuBitmaskButtonState
{
	static constexpr int MAX_OPTIONS = 8;
	CButtonContainer m_aButtons[MAX_OPTIONS];
};

struct CWnklMenuChoiceButtonState
{
	static constexpr int MAX_OPTIONS = 16;
	CButtonContainer m_aButtons[MAX_OPTIONS];
};

inline int WnklMenuGetBitmaskButtonRows(int NumOptions, int Columns)
{
	const int SafeColumns = minimum(2, maximum(1, Columns));
	return maximum(1, (NumOptions + SafeColumns - 1) / SafeColumns);
}

inline float WnklMenuGetBitmaskButtonHeight(int NumOptions, int Columns)
{
	const int Rows = WnklMenuGetBitmaskButtonRows(NumOptions, Columns);
	return Rows * WNKL_MENU_LINE_SIZE + maximum(0, Rows - 1) * WNKL_MENU_MARGIN_SMALL;
}

inline void WnklMenuDoBitmaskButtonGroup(CMenus *pMenus, CUIRect View, CWnklMenuBitmaskButtonState *pState, int *pFlags, const SWnklMenuFlagOption *pOptions, int NumOptions, int Columns)
{
	const int SafeColumns = minimum(2, maximum(1, Columns));
	int OptionIndex = 0;

	while(OptionIndex < NumOptions)
	{
		CUIRect Row;
		View.HSplitTop(WNKL_MENU_LINE_SIZE, &Row, &View);

		if(SafeColumns == 1 || OptionIndex == NumOptions - 1)
		{
			const bool Active = (*pFlags & pOptions[OptionIndex].m_Flag) != 0;
			if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), Active, &Row, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			{
				*pFlags ^= pOptions[OptionIndex].m_Flag;
			}
			++OptionIndex;
		}
		else
		{
			CUIRect LeftButton;
			CUIRect RightButton;
			Row.VSplitMid(&LeftButton, &RightButton, WNKL_MENU_MARGIN_SMALL);

			const bool LeftActive = (*pFlags & pOptions[OptionIndex].m_Flag) != 0;
			if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), LeftActive, &LeftButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			{
				*pFlags ^= pOptions[OptionIndex].m_Flag;
			}
			++OptionIndex;

			if(OptionIndex < NumOptions)
			{
				const bool RightActive = (*pFlags & pOptions[OptionIndex].m_Flag) != 0;
				if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), RightActive, &RightButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				{
					*pFlags ^= pOptions[OptionIndex].m_Flag;
				}
				++OptionIndex;
			}
		}

		if(OptionIndex < NumOptions)
		{
			View.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &View);
		}
	}
}

inline void WnklMenuDoChoiceButtonGroup(CMenus *pMenus, CUIRect View, CWnklMenuChoiceButtonState *pState, int *pValue, const SWnklMenuChoiceOption *pOptions, int NumOptions, int Columns)
{
	dbg_assert(NumOptions <= CWnklMenuChoiceButtonState::MAX_OPTIONS, "too many choice options");
	const int SafeColumns = minimum(2, maximum(1, Columns));
	int OptionIndex = 0;

	while(OptionIndex < NumOptions)
	{
		CUIRect Row;
		View.HSplitTop(WNKL_MENU_LINE_SIZE, &Row, &View);

		if(SafeColumns == 1 || OptionIndex == NumOptions - 1)
		{
			const bool Active = *pValue == pOptions[OptionIndex].m_Value;
			if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), Active, &Row, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			{
				*pValue = pOptions[OptionIndex].m_Value;
			}
			++OptionIndex;
		}
		else
		{
			CUIRect LeftButton;
			CUIRect RightButton;
			Row.VSplitMid(&LeftButton, &RightButton, WNKL_MENU_MARGIN_SMALL);

			const bool LeftActive = *pValue == pOptions[OptionIndex].m_Value;
			if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), LeftActive, &LeftButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
			{
				*pValue = pOptions[OptionIndex].m_Value;
			}
			++OptionIndex;

			if(OptionIndex < NumOptions)
			{
				const bool RightActive = *pValue == pOptions[OptionIndex].m_Value;
				if(pMenus->DoButton_Menu(&pState->m_aButtons[OptionIndex], WNKLLocalize(pOptions[OptionIndex].m_pLabel), RightActive, &RightButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.15f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
				{
					*pValue = pOptions[OptionIndex].m_Value;
				}
				++OptionIndex;
			}
		}

		if(OptionIndex < NumOptions)
		{
			View.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &View);
		}
	}
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MENUS_WNKL_DROPDOWN_H
