#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_ASSETS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_ASSETS_H

static void WnklShopBuildAssetPath(int Tab, const char *pAssetName, char *pOutput, size_t OutputSize)
{
	str_format(pOutput, OutputSize, "%s/%s.png", gs_aWnklShopTypeInfos[Tab].m_pAssetDirectory, pAssetName);
}

static bool WnklShopAssetExists(CMenus *pMenus, int Tab, const char *pAssetName)
{
	char aPath[IO_MAX_PATH_LENGTH];
	WnklShopBuildAssetPath(Tab, pAssetName, aPath, sizeof(aPath));
	return pMenus->MenuStorage()->FileExists(aPath, IStorage::TYPE_ALL);
}

static bool WnklShopAssetSelected(int Tab, const char *pAssetName)
{
	switch(Tab)
	{
	case WNKL_SHOP_ENTITIES:
		return str_comp(g_Config.m_ClAssetsEntities, pAssetName) == 0;
	case WNKL_SHOP_GAME:
		return str_comp(g_Config.m_ClAssetGame, pAssetName) == 0;
	case WNKL_SHOP_EMOTICONS:
		return str_comp(g_Config.m_ClAssetEmoticons, pAssetName) == 0;
	case WNKL_SHOP_PARTICLES:
		return str_comp(g_Config.m_ClAssetParticles, pAssetName) == 0;
	case WNKL_SHOP_HUD:
		return str_comp(g_Config.m_ClAssetHud, pAssetName) == 0;
	case WNKL_SHOP_ARROWS:
		return str_comp(g_Config.m_ClAssetArrows, pAssetName) == 0;
	case WNKL_SHOP_CURSORS:
		return str_comp(g_Config.m_ClAssetCursor, pAssetName) == 0;
	default:
		return false;
	}
}

static void WnklShopApplyAsset(CMenus *pMenus, int Tab, const char *pAssetName, bool RefreshAssetsList)
{
	switch(Tab)
	{
	case WNKL_SHOP_ENTITIES:
		str_copy(g_Config.m_ClAssetsEntities, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_ENTITIES);
		}
		else
		{
			pMenus->MenuGameClient()->m_MapImages.ChangeEntitiesPath(g_Config.m_ClAssetsEntities);
		}
		break;
	case WNKL_SHOP_GAME:
		str_copy(g_Config.m_ClAssetGame, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_GAME);
		}
		else
		{
			pMenus->MenuGameClient()->LoadGameSkin(g_Config.m_ClAssetGame);
		}
		break;
	case WNKL_SHOP_EMOTICONS:
		str_copy(g_Config.m_ClAssetEmoticons, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_EMOTICONS);
		}
		else
		{
			pMenus->MenuGameClient()->LoadEmoticonsSkin(g_Config.m_ClAssetEmoticons);
		}
		break;
	case WNKL_SHOP_PARTICLES:
		str_copy(g_Config.m_ClAssetParticles, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_PARTICLES);
		}
		else
		{
			pMenus->MenuGameClient()->LoadParticlesSkin(g_Config.m_ClAssetParticles);
		}
		break;
	case WNKL_SHOP_HUD:
		str_copy(g_Config.m_ClAssetHud, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_HUD);
		}
		else
		{
			pMenus->MenuGameClient()->LoadHudSkin(g_Config.m_ClAssetHud);
		}
		break;
	case WNKL_SHOP_ARROWS:
		str_copy(g_Config.m_ClAssetArrows, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_ARROWS);
		}
		else
		{
			pMenus->MenuGameClient()->m_WnklClient.LoadArrowAsset(g_Config.m_ClAssetArrows);
		}
		break;
	case WNKL_SHOP_CURSORS:
		str_copy(g_Config.m_ClAssetCursor, pAssetName);
		if(RefreshAssetsList)
		{
			pMenus->RefreshCustomAssetsTab(CMenus::ASSETS_TAB_CURSORS);
		}
		else
		{
			pMenus->MenuGameClient()->m_WnklClient.LoadCursorAsset(g_Config.m_ClAssetCursor);
		}
		break;
	}
}

static void WnklShopOpenAssetDirectory(CMenus *pMenus, int Tab)
{
	char aRelativePath[IO_MAX_PATH_LENGTH];
	str_copy(aRelativePath, gs_aWnklShopTypeInfos[Tab].m_pAssetDirectory, sizeof(aRelativePath));

	pMenus->MenuStorage()->CreateFolder("assets", IStorage::TYPE_SAVE);
	pMenus->MenuStorage()->CreateFolder(aRelativePath, IStorage::TYPE_SAVE);

	char aAbsolutePath[IO_MAX_PATH_LENGTH];
	pMenus->MenuStorage()->GetCompletePath(IStorage::TYPE_SAVE, aRelativePath, aAbsolutePath, sizeof(aAbsolutePath));
	pMenus->MenuClient()->ViewFile(aAbsolutePath);
}

static bool WnklShopWriteFile(CMenus *pMenus, const char *pRelativePath, const void *pData, size_t DataSize)
{
	char aAbsolutePath[IO_MAX_PATH_LENGTH];
	pMenus->MenuStorage()->GetCompletePath(IStorage::TYPE_SAVE, pRelativePath, aAbsolutePath, sizeof(aAbsolutePath));
	if(fs_makedir_rec_for(aAbsolutePath) != 0)
	{
		return false;
	}

	IOHANDLE File = pMenus->MenuStorage()->OpenFile(pRelativePath, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(File == nullptr)
	{
		return false;
	}

	const bool Success = io_write(File, pData, DataSize) == DataSize && io_error(File) == 0 && io_close(File) == 0;
	return Success;
}

static bool WnklShopIsPngBuffer(const unsigned char *pData, size_t DataSize)
{
	static const unsigned char s_aSignature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
	return DataSize >= sizeof(s_aSignature) && mem_comp(pData, s_aSignature, sizeof(s_aSignature)) == 0;
}

static void WnklShopBuildInstallUrls(const SWnklShopItem &Item, int Tab, std::vector<std::string> &vUrls)
{
	(void)Tab;
	vUrls.clear();

	auto AddUrl = [&vUrls](const char *pUrl) {
		if(pUrl == nullptr || pUrl[0] == '\0')
		{
			return;
		}

		char aResolvedUrl[256];
		WnklShopResolveUrl(pUrl, aResolvedUrl, sizeof(aResolvedUrl));
		if(aResolvedUrl[0] == '\0')
		{
			return;
		}

		const std::string Url = aResolvedUrl;
		if(std::find(vUrls.begin(), vUrls.end(), Url) == vUrls.end())
		{
			vUrls.push_back(Url);
		}
	};

	AddUrl(Item.m_aImageUrl);
	if(vUrls.empty())
	{
		char aUrl[256];
		str_format(aUrl, sizeof(aUrl), "%s/api/skins/%s?image=true", WNKL_SHOP_HOST, Item.m_aId);
		AddUrl(aUrl);
	}
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_SHOP_MENUS_WNKL_SHOP_ASSETS_H
