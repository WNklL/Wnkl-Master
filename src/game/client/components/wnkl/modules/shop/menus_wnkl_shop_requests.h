#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_REQUESTS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_REQUESTS_H

static void WnklShopStartFetch(CMenus *pMenus)
{
	const int Page = gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab];
	char aUrl[512];
	if(gs_WnklShopState.m_aSearch[0] != '\0')
	{
		char aEscapedSearch[256];
		EscapeUrl(aEscapedSearch, gs_WnklShopState.m_aSearch);
		str_format(aUrl, sizeof(aUrl), WNKL_SHOP_API_SEARCH_URL, Page, WnklShopCurrentTypeInfo().m_pApiType, aEscapedSearch);
	}
	else
	{
		str_format(aUrl, sizeof(aUrl), WNKL_SHOP_API_URL, Page, WnklShopCurrentTypeInfo().m_pApiType);
	}

	gs_WnklShopState.m_pFetchTask = HttpGet(aUrl);
	gs_WnklShopState.m_pFetchTask->Timeout(WNKL_SHOP_TIMEOUT);
	gs_WnklShopState.m_pFetchTask->IpResolve(IPRESOLVE::V4);
	gs_WnklShopState.m_pFetchTask->MaxResponseSize(WNKL_SHOP_PAGE_MAX_RESPONSE_SIZE);
	gs_WnklShopState.m_pFetchTask->LogProgress(HTTPLOG::NONE);
	gs_WnklShopState.m_pFetchTask->FailOnErrorStatus(false);
	gs_WnklShopState.m_FetchTab = gs_WnklShopState.m_Tab;
	gs_WnklShopState.m_FetchPage = Page;
	str_copy(gs_WnklShopState.m_aFetchSearch, gs_WnklShopState.m_aSearch, sizeof(gs_WnklShopState.m_aFetchSearch));
	WnklShopSetStatus(WNKLLocalize("Loading shop..."));
	pMenus->MenuHttp()->Run(gs_WnklShopState.m_pFetchTask);
}

static void WnklShopEnsureFetch(CMenus *pMenus)
{
	if(gs_WnklShopState.m_pFetchTask)
	{
		return;
	}

	const int Page = gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab];
	if(gs_WnklShopState.m_LoadedTab != gs_WnklShopState.m_Tab ||
		gs_WnklShopState.m_LoadedPage != Page ||
		str_comp(gs_WnklShopState.m_aLoadedSearch, gs_WnklShopState.m_aSearch) != 0)
	{
		WnklShopStartFetch(pMenus);
	}
}

static void WnklShopStartPreviewFetch(CMenus *pMenus)
{
	if(gs_WnklShopState.m_pPreviewTask != nullptr)
	{
		return;
	}

	for(SWnklShopItem &Item : gs_WnklShopState.m_vItems)
	{
		if(Item.m_PreviewFailed || Item.m_aImageUrl[0] == '\0')
		{
			continue;
		}

		if(WnklShopLoadPreviewTexture(pMenus, Item, gs_WnklShopState.m_Tab))
		{
			continue;
		}

		char aPreviewUrl[256];
		WnklShopResolveUrl(Item.m_aImageUrl, aPreviewUrl, sizeof(aPreviewUrl));
		if(aPreviewUrl[0] == '\0')
		{
			Item.m_PreviewFailed = true;
			continue;
		}

		WnklShopBuildPreviewPath(gs_WnklShopState.m_Tab, Item.m_aId, gs_WnklShopState.m_aPreviewPath, sizeof(gs_WnklShopState.m_aPreviewPath));
		str_copy(gs_WnklShopState.m_aPreviewItemId, Item.m_aId, sizeof(gs_WnklShopState.m_aPreviewItemId));
		gs_WnklShopState.m_PreviewTab = gs_WnklShopState.m_Tab;
		gs_WnklShopState.m_PreviewPage = gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab];

		gs_WnklShopState.m_pPreviewTask = HttpGet(aPreviewUrl);
		gs_WnklShopState.m_pPreviewTask->Timeout(WNKL_SHOP_TIMEOUT);
		gs_WnklShopState.m_pPreviewTask->IpResolve(IPRESOLVE::V4);
		gs_WnklShopState.m_pPreviewTask->MaxResponseSize(WNKL_SHOP_IMAGE_MAX_RESPONSE_SIZE);
		gs_WnklShopState.m_pPreviewTask->LogProgress(HTTPLOG::NONE);
		gs_WnklShopState.m_pPreviewTask->FailOnErrorStatus(false);
		pMenus->MenuHttp()->Run(gs_WnklShopState.m_pPreviewTask);
		return;
	}
}

static void WnklShopFinishPreviewFetch(CMenus *pMenus)
{
	if(!gs_WnklShopState.m_pPreviewTask || gs_WnklShopState.m_pPreviewTask->State() != EHttpState::DONE)
	{
		return;
	}

	SWnklShopItem *pItem = WnklShopFindItem(gs_WnklShopState.m_aPreviewItemId);
	const bool SamePage = gs_WnklShopState.m_PreviewTab == gs_WnklShopState.m_Tab &&
		gs_WnklShopState.m_PreviewPage == gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab];

	if(pItem != nullptr)
	{
		if(!SamePage || gs_WnklShopState.m_pPreviewTask->StatusCode() >= 400)
		{
			pItem->m_PreviewFailed = true;
		}
		else
		{
			unsigned char *pResult = nullptr;
			size_t ResultLength = 0;
			gs_WnklShopState.m_pPreviewTask->Result(&pResult, &ResultLength);
			if(pResult != nullptr && ResultLength > 0 && WnklShopIsPngBuffer(pResult, ResultLength) &&
				WnklShopWriteFile(pMenus, gs_WnklShopState.m_aPreviewPath, pResult, ResultLength) &&
				WnklShopLoadPreviewTexture(pMenus, *pItem, gs_WnklShopState.m_Tab))
			{
				pItem->m_PreviewFailed = false;
			}
			else
			{
				pItem->m_PreviewFailed = true;
			}
		}
	}

	WnklShopAbortPreviewTask();
}

static void WnklShopFinishFetch(CMenus *pMenus)
{
	if(!gs_WnklShopState.m_pFetchTask || gs_WnklShopState.m_pFetchTask->State() != EHttpState::DONE)
	{
		return;
	}

	gs_WnklShopState.m_LoadedTab = gs_WnklShopState.m_FetchTab;
	gs_WnklShopState.m_LoadedPage = gs_WnklShopState.m_FetchPage;
	str_copy(gs_WnklShopState.m_aLoadedSearch, gs_WnklShopState.m_aFetchSearch, sizeof(gs_WnklShopState.m_aLoadedSearch));

	if(gs_WnklShopState.m_pFetchTask->StatusCode() >= 400)
	{
		str_format(gs_WnklShopState.m_aStatus, sizeof(gs_WnklShopState.m_aStatus), "%s (%d)", WNKLLocalize("Shop request failed"), gs_WnklShopState.m_pFetchTask->StatusCode());
		return;
	}

	json_value *pJson = gs_WnklShopState.m_pFetchTask->ResultJson();
	if(pJson == nullptr || pJson->type != json_object)
	{
		if(pJson != nullptr)
		{
			json_value_free(pJson);
		}
		WnklShopSetStatus(WNKLLocalize("Shop response is invalid"));
		return;
	}

	std::vector<SWnklShopItem> vItems;
	const json_value *pSkins = json_object_get(pJson, "skins");
	if(pSkins != &json_value_none && pSkins->type == json_array)
	{
		for(int Index = 0; Index < json_array_length(pSkins); ++Index)
		{
			const json_value *pSkin = json_array_get(pSkins, Index);
			if(pSkin == &json_value_none || pSkin->type != json_object)
			{
				continue;
			}

			const char *pStatus = json_string_get(json_object_get(pSkin, "status"));
			if(pStatus != nullptr && pStatus[0] != '\0' && str_comp(pStatus, "approved") != 0)
			{
				continue;
			}

			SWnklShopItem Item;
			if(const char *pId = json_string_get(json_object_get(pSkin, "id")); pId != nullptr)
			{
				str_copy(Item.m_aId, pId, sizeof(Item.m_aId));
			}
			if(const char *pName = json_string_get(json_object_get(pSkin, "name")); pName != nullptr)
			{
				str_copy(Item.m_aName, pName, sizeof(Item.m_aName));
			}
			if(const char *pFilename = json_string_get(json_object_get(pSkin, "filename")); pFilename != nullptr)
			{
				str_copy(Item.m_aFilename, pFilename, sizeof(Item.m_aFilename));
			}
			if(const char *pUsername = json_string_get(json_object_get(pSkin, "username")); pUsername != nullptr)
			{
				str_copy(Item.m_aUsername, pUsername, sizeof(Item.m_aUsername));
			}
			if(const char *pImageUrl = json_string_get(json_object_get(pSkin, "imageUrl")); pImageUrl != nullptr)
			{
				str_copy(Item.m_aImageUrl, pImageUrl, sizeof(Item.m_aImageUrl));
			}
			if(Item.m_aId[0] == '\0')
			{
				continue;
			}

			if(Item.m_aName[0] == '\0')
			{
				str_copy(Item.m_aName, Item.m_aFilename, sizeof(Item.m_aName));
			}

			vItems.push_back(Item);
		}
	}

	int TotalPages = 1;
	const json_value *pTotalPages = json_object_get(pJson, "totalPages");
	if(pTotalPages != &json_value_none && pTotalPages->type == json_integer)
	{
		TotalPages = maximum(1, json_int_get(pTotalPages));
	}

	int TotalItems = (int)vItems.size();
	const json_value *pTotal = json_object_get(pJson, "total");
	if(pTotal != &json_value_none && pTotal->type == json_integer)
	{
		TotalItems = maximum(0, json_int_get(pTotal));
	}

	WnklShopClearItems(pMenus);
	gs_WnklShopState.m_vItems = std::move(vItems);
	gs_WnklShopState.m_SelectedIndex = gs_WnklShopState.m_vItems.empty() ? -1 : 0;
	gs_WnklShopState.m_TotalPages = TotalPages;
	gs_WnklShopState.m_TotalItems = TotalItems;
	for(SWnklShopItem &Item : gs_WnklShopState.m_vItems)
	{
		WnklShopLoadPreviewTexture(pMenus, Item, gs_WnklShopState.m_Tab);
	}

	if(gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab] > gs_WnklShopState.m_TotalPages)
	{
		gs_WnklShopState.m_aPages[gs_WnklShopState.m_Tab] = gs_WnklShopState.m_TotalPages;
	}

	if(gs_WnklShopState.m_vItems.empty())
	{
		WnklShopSetStatus(WNKLLocalize("No assets found on this page"));
	}
	else
	{
		gs_WnklShopState.m_aStatus[0] = '\0';
	}

	json_value_free(pJson);
}

static bool WnklShopInstallDownloadedData(CMenus *pMenus, const unsigned char *pData, size_t DataSize)
{
	if(gs_WnklShopState.m_InstallTab < 0 || gs_WnklShopState.m_InstallTab >= NUM_WNKL_SHOP_TABS)
	{
		return false;
	}

	if(!WnklShopIsPngBuffer(pData, DataSize))
	{
		return false;
	}

	char aAssetPath[IO_MAX_PATH_LENGTH];
	WnklShopBuildAssetPath(gs_WnklShopState.m_InstallTab, gs_WnklShopState.m_aInstallAssetName, aAssetPath, sizeof(aAssetPath));
	return WnklShopWriteFile(pMenus, aAssetPath, pData, DataSize);
}

static void WnklShopStartInstallRequest(CMenus *pMenus)
{
	if(gs_WnklShopState.m_InstallUrlIndex < 0 || gs_WnklShopState.m_InstallUrlIndex >= (int)gs_WnklShopState.m_vInstallUrls.size())
	{
		WnklShopSetStatus(WNKLLocalize("Failed to build a download URL"));
		return;
	}

	const std::string &Url = gs_WnklShopState.m_vInstallUrls[gs_WnklShopState.m_InstallUrlIndex];
	gs_WnklShopState.m_pInstallTask = HttpGet(Url.c_str());
	gs_WnklShopState.m_pInstallTask->Timeout(WNKL_SHOP_TIMEOUT);
	gs_WnklShopState.m_pInstallTask->IpResolve(IPRESOLVE::V4);
	gs_WnklShopState.m_pInstallTask->MaxResponseSize(WNKL_SHOP_IMAGE_MAX_RESPONSE_SIZE);
	gs_WnklShopState.m_pInstallTask->LogProgress(HTTPLOG::NONE);
	gs_WnklShopState.m_pInstallTask->FailOnErrorStatus(false);

	char aMessage[256];
	str_format(aMessage, sizeof(aMessage), "%s: %s", WNKLLocalize("Installing"), gs_WnklShopState.m_aInstallAssetName);
	WnklShopSetStatus(aMessage);
	pMenus->MenuHttp()->Run(gs_WnklShopState.m_pInstallTask);
}

static void WnklShopStartInstall(CMenus *pMenus, int Tab, const SWnklShopItem &Item)
{
	WnklShopAbortTask(gs_WnklShopState.m_pInstallTask);
	gs_WnklShopState.m_vInstallUrls.clear();
	gs_WnklShopState.m_InstallUrlIndex = 0;
	gs_WnklShopState.m_InstallTab = Tab;
	str_copy(gs_WnklShopState.m_aInstallItemId, Item.m_aId, sizeof(gs_WnklShopState.m_aInstallItemId));
	WnklShopNormalizeAssetName(Item.m_aName, Item.m_aFilename, gs_WnklShopState.m_aInstallAssetName, sizeof(gs_WnklShopState.m_aInstallAssetName));
	WnklShopBuildInstallUrls(Item, Tab, gs_WnklShopState.m_vInstallUrls);
	WnklShopStartInstallRequest(pMenus);
}

static void WnklShopRetryInstall(CMenus *pMenus)
{
	WnklShopAbortTask(gs_WnklShopState.m_pInstallTask);
	++gs_WnklShopState.m_InstallUrlIndex;
	if(gs_WnklShopState.m_InstallUrlIndex >= (int)gs_WnklShopState.m_vInstallUrls.size())
	{
		char aMessage[256];
		str_format(aMessage, sizeof(aMessage), "%s: %s", WNKLLocalize("Unable to install asset"), gs_WnklShopState.m_aInstallAssetName);
		WnklShopSetStatus(aMessage);
		return;
	}

	WnklShopStartInstallRequest(pMenus);
}

static void WnklShopFinishInstall(CMenus *pMenus)
{
	if(!gs_WnklShopState.m_pInstallTask || gs_WnklShopState.m_pInstallTask->State() != EHttpState::DONE)
	{
		return;
	}

	if(gs_WnklShopState.m_pInstallTask->StatusCode() >= 400)
	{
		WnklShopRetryInstall(pMenus);
		return;
	}

	unsigned char *pResult = nullptr;
	size_t ResultLength = 0;
	gs_WnklShopState.m_pInstallTask->Result(&pResult, &ResultLength);
	if(pResult == nullptr || ResultLength == 0 || !WnklShopInstallDownloadedData(pMenus, pResult, ResultLength))
	{
		WnklShopRetryInstall(pMenus);
		return;
	}

	char aMessage[256];
	if(g_Config.m_WnklShopAutoSet)
	{
		WnklShopApplyAsset(pMenus, gs_WnklShopState.m_InstallTab, gs_WnklShopState.m_aInstallAssetName, true);
		str_format(aMessage, sizeof(aMessage), "%s: %s", WNKLLocalize("Installed"), gs_WnklShopState.m_aInstallAssetName);
	}
	else
	{
		str_format(aMessage, sizeof(aMessage), "%s: %s", WNKLLocalize("Downloaded"), gs_WnklShopState.m_aInstallAssetName);
	}
	WnklShopSetStatus(aMessage);

	WnklShopAbortTask(gs_WnklShopState.m_pInstallTask);
	gs_WnklShopState.m_vInstallUrls.clear();
	gs_WnklShopState.m_InstallUrlIndex = 0;
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_REQUESTS_H
