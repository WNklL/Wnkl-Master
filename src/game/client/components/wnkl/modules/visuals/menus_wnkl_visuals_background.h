#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_BACKGROUND_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_BACKGROUND_H

static bool IsSupportedBackgroundImage(const char *pName)
{
	return str_endswith_nocase(pName, ".png") != nullptr || str_endswith_nocase(pName, ".jpg") != nullptr || str_endswith_nocase(pName, ".jpeg") != nullptr
#if defined(CONF_VIDEORECORDER)
		|| str_endswith_nocase(pName, ".gif") != nullptr
#endif
		;
}

static int CollectCustomBackgroundImage(const CFsFileInfo *pInfo, int IsDir, int StorageType, void *pUser)
{
	if(IsDir || !IsSupportedBackgroundImage(pInfo->m_pName))
	{
		return 0;
	}

	auto *pEntries = static_cast<std::vector<std::string> *>(pUser);
	pEntries->emplace_back(pInfo->m_pName);
	return 0;
}

static std::vector<std::string> GetCustomBackgroundImages(CMenus *pMenus)
{
	pMenus->MenuStorage()->CreateFolder("wnkl", IStorage::TYPE_SAVE);
	pMenus->MenuStorage()->CreateFolder("wnkl/backgrounds", IStorage::TYPE_SAVE);

	std::vector<std::string> vEntries;
	pMenus->MenuStorage()->ListDirectoryInfo(IStorage::TYPE_SAVE, "wnkl/backgrounds", CollectCustomBackgroundImage, &vEntries);
	std::sort(vEntries.begin(), vEntries.end(), [](const std::string &Left, const std::string &Right) {
		return str_comp_nocase(Left.c_str(), Right.c_str()) < 0;
	});
	return vEntries;
}

static void RenderCustomBackgroundSection(CMenus *pMenus, CUi *pUi, CUIRect &View)
{
	static CUi::SDropDownState s_BackgroundDropDownState;
	static CScrollRegion s_BackgroundDropDownScrollRegion;
	static CButtonContainer s_OpenFolderButton;
	static CButtonContainer s_RefreshButton;
	s_BackgroundDropDownState.m_SelectionPopupContext.m_pScrollRegion = &s_BackgroundDropDownScrollRegion;

	CUIRect Section, Content, Label, Button, DropDownRect, Buttons, FolderButton, RefreshButton, Hint;
	WnklMenuBeginSection(View, Section, Content, 142.0f);
	Content.HSplitTop(WNKL_MENU_HEADLINE_HEIGHT, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Custom Background"), WNKL_MENU_HEADLINE_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklCustomBackgroundMainMenu, WNKLLocalize("Main Menu"), &g_Config.m_WnklCustomBackgroundMainMenu, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);
	pMenus->DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_WnklCustomBackgroundGame, WNKLLocalize("Game BG"), &g_Config.m_WnklCustomBackgroundGame, &Content, WNKL_MENU_LINE_SIZE);
	Content.HSplitTop(WNKL_MENU_MARGIN, nullptr, &Content);

	Content.HSplitTop(WNKL_MENU_SMALL_FONT_SIZE, &Label, &Content);
	pUi->DoLabel(&Label, WNKLLocalize("Image"), WNKL_MENU_SMALL_FONT_SIZE, TEXTALIGN_ML);
	Content.HSplitTop(WNKL_MENU_MARGIN_SMALL, nullptr, &Content);

	const std::vector<std::string> vEntries = GetCustomBackgroundImages(pMenus);
	if(!vEntries.empty())
	{
		std::vector<const char *> vNames;
		vNames.reserve(vEntries.size());
		int SelectedOld = -1;
		for(size_t i = 0; i < vEntries.size(); ++i)
		{
			vNames.push_back(vEntries[i].c_str());
			if(str_comp(g_Config.m_WnklCustomBackgroundImage, vEntries[i].c_str()) == 0)
			{
				SelectedOld = (int)i;
			}
		}

		if(SelectedOld == -1)
		{
			SelectedOld = 0;
			str_copy(g_Config.m_WnklCustomBackgroundImage, vEntries[0].c_str(), sizeof(g_Config.m_WnklCustomBackgroundImage));
			pMenus->MenuGameClient()->m_WnklClient.ReloadCustomBackground();
		}

		Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
		Button.VSplitRight(WNKL_MENU_LINE_SIZE * 2.0f + WNKL_MENU_MARGIN_SMALL, &DropDownRect, &Buttons);
		Buttons.VSplitMid(&FolderButton, &RefreshButton, WNKL_MENU_MARGIN_SMALL);

		const int SelectedNew = pUi->DoDropDown(&DropDownRect, SelectedOld, vNames.data(), vNames.size(), s_BackgroundDropDownState);
		if(SelectedNew >= 0 && SelectedNew != SelectedOld)
		{
			str_copy(g_Config.m_WnklCustomBackgroundImage, vEntries[SelectedNew].c_str(), sizeof(g_Config.m_WnklCustomBackgroundImage));
			pMenus->MenuGameClient()->m_WnklClient.ReloadCustomBackground();
		}
		if(pUi->DoButton_FontIcon(&s_OpenFolderButton, FontIcon::FOLDER, 0, &FolderButton, IGraphics::CORNER_ALL))
		{
			char aPath[IO_MAX_PATH_LENGTH];
			pMenus->MenuStorage()->CreateFolder("wnkl", IStorage::TYPE_SAVE);
			pMenus->MenuStorage()->CreateFolder("wnkl/backgrounds", IStorage::TYPE_SAVE);
			pMenus->MenuStorage()->GetCompletePath(IStorage::TYPE_SAVE, "wnkl/backgrounds", aPath, sizeof(aPath));
			pMenus->MenuClient()->ViewFile(aPath);
		}
		if(pUi->DoButton_FontIcon(&s_RefreshButton, FontIcon::ARROW_ROTATE_RIGHT, 0, &RefreshButton, IGraphics::CORNER_ALL))
		{
			pMenus->MenuGameClient()->m_WnklClient.ReloadCustomBackground();
		}
	}
	else
	{
		Content.HSplitTop(WNKL_MENU_LINE_SIZE, &Button, &Content);
		Button.VSplitRight(WNKL_MENU_LINE_SIZE * 2.0f + WNKL_MENU_MARGIN_SMALL, &Label, &Buttons);
		pUi->DoLabel(&Label,
			pMenus->MenuGameClient()->m_WnklClient.IsDefaultBackgroundDownloading() ? WNKLLocalize("Downloading default background…") : WNKLLocalize("No background images found"),
			WNKL_MENU_FONT_SIZE, TEXTALIGN_ML);
		Buttons.VSplitMid(&FolderButton, &RefreshButton, WNKL_MENU_MARGIN_SMALL);
		if(pUi->DoButton_FontIcon(&s_OpenFolderButton, FontIcon::FOLDER, 0, &FolderButton, IGraphics::CORNER_ALL))
		{
			char aPath[IO_MAX_PATH_LENGTH];
			pMenus->MenuStorage()->CreateFolder("wnkl", IStorage::TYPE_SAVE);
			pMenus->MenuStorage()->CreateFolder("wnkl/backgrounds", IStorage::TYPE_SAVE);
			pMenus->MenuStorage()->GetCompletePath(IStorage::TYPE_SAVE, "wnkl/backgrounds", aPath, sizeof(aPath));
			pMenus->MenuClient()->ViewFile(aPath);
		}
		if(pUi->DoButton_FontIcon(&s_RefreshButton, FontIcon::ARROW_ROTATE_RIGHT, 0, &RefreshButton, IGraphics::CORNER_ALL))
		{
			pMenus->MenuGameClient()->m_WnklClient.ReloadCustomBackground();
		}
	}

	Content.HSplitTop(WNKL_MENU_MARGIN, nullptr, &Content);
	Content.HSplitTop(WNKL_MENU_LINE_SIZE * 2.0f, &Hint, &Content);
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_VISUALS_MENUS_WNKL_VISUALS_BACKGROUND_H
