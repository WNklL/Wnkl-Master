#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_NAMETAGS_WNKL_NAMETAGS_ICON_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_NAMETAGS_WNKL_NAMETAGS_ICON_H

bool CWnklNameTags::LoadCatIconFromFile()
{
	if(m_pGameClient == nullptr || !m_pGameClient->Storage()->FileExists(WNKL_ICON_PATH, IStorage::TYPE_ALL))
	{
		return false;
	}

	const IGraphics::CTextureHandle Texture = FalconiaLoadCrestTexture(m_pGameClient->Graphics(), WNKL_ICON_PATH);
	if(Texture.IsNullTexture())
	{
		return false;
	}

	if(m_HasCatIconTexture)
	{
		m_pGameClient->Graphics()->UnloadTexture(&m_CatIconTexture);
	}

	m_CatIconTexture = Texture;
	m_HasCatIconTexture = true;
	return true;
}

void CWnklNameTags::StartIconDownload()
{
	// Disable external download from legacy host
	return;
}

void CWnklNameTags::FinishIconDownload()
{
	if(!m_pIconTask || m_pIconTask->State() != EHttpState::DONE)
	{
		return;
	}

	if(m_pIconTask->StatusCode() < 400)
	{
		LoadCatIconFromFile();
	}
}

void CWnklNameTags::UnloadCatIcon()
{
	if(m_pGameClient != nullptr && m_HasCatIconTexture)
	{
		m_pGameClient->Graphics()->UnloadTexture(&m_CatIconTexture);
	}
	m_CatIconTexture = IGraphics::CTextureHandle();
	m_HasCatIconTexture = false;
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_NAMETAGS_WNKL_NAMETAGS_ICON_H
