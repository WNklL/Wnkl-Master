#ifndef GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_BACKGROUND_H
#define GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_BACKGROUND_H

#include <engine/graphics.h>
#include <string>
#include <vector>

class CGameClient;
class CMenus;
struct CUIRect;

class CWnklBackground
{
public:
	CWnklBackground();
	~CWnklBackground();

	void Init(CGameClient *pClient);
	void Shutdown();

	std::string GetBackgroundDirectory() const;
	void EnsureDirectoryExists();
	void RefreshList();
	void AutoRefresh();
	const std::vector<std::string> &GetFiles() const { return m_vFiles; }

	bool LoadBackground(const char *pFilename);
	void Unload();

	bool Render(float ScreenWidth, float ScreenHeight);
	void OpenFolder();

	void CheckAndReloadConfig();

	IGraphics::CTextureHandle GetTexture() const { return m_Texture; }
	bool HasCustomBackground() const { return m_Texture.IsValid() && !m_Texture.IsNullTexture(); }
	const char *GetLastError() const { return m_aLastError; }

private:
	CGameClient *m_pClient = nullptr;
	IGraphics::CTextureHandle m_Texture;
	char m_aLoadedFilename[256];
	char m_aFailedFilename[256];
	char m_aLastError[256];
	std::vector<std::string> m_vFiles;
	int m_ImageWidth = 0;
	int m_ImageHeight = 0;
	bool m_ListInitialized = false;
	int64_t m_LastAutoRefreshTime = 0;
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_MOD_WNKL_BACKGROUND_H
