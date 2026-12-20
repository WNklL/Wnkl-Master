#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_CORE_WNKL_LIFECYCLE_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_CORE_WNKL_LIFECYCLE_H

void CWnklClient::OnConsoleInit()
{
	if(ConfigManager() != nullptr)
	{
		ConfigManager()->RegisterCallback(ConfigSaveCallback, this, ConfigDomain::WNKL);
	}

	Console()->Register("wnkl_ignore_player", "s[player_name]", CFGFLAG_CLIENT, ConIgnorePlayer, this, "Add a player name to the WNKL ignore list");
	Console()->Register("wnkl_unignore_player", "s[player_name]", CFGFLAG_CLIENT, ConUnignorePlayer, this, "Remove a player name from the WNKL ignore list");
	Console()->Register("wnkl_star_player", "s[player_name]", CFGFLAG_CLIENT, ConStarPlayer, this, "Add a player name to the WNKL star list");
	Console()->Register("wnkl_unstar_player", "s[player_name]", CFGFLAG_CLIENT, ConUnstarPlayer, this, "Remove a player name from the WNKL star list");
}

void CWnklClient::OnInit()
{
	ResetAutoTeamLock();
	m_NameTags.Init(GameClient());
	LoadArrowAsset(g_Config.m_ClAssetArrows);
	LoadCursorAsset(g_Config.m_ClAssetCursor);
	EnsureCustomBackgroundFolder();
	EnsureSelectedCustomBackgroundLoaded();
	UpdateAspectRatioOverride();
}

void CWnklClient::OnUpdate()
{
	if(m_pBackgroundDownloadTask && m_pBackgroundDownloadTask->Done())
	{
		FinishDefaultBackgroundDownload();
		m_pBackgroundDownloadTask = nullptr;
	}

	UpdateAspectRatioOverride();
	EnsureSelectedCustomBackgroundLoaded();
	m_NameTags.Update();
	CheckAndSendLagMessage();
}

void CWnklClient::OnReset()
{
	ResetAutoTeamLock();
	m_NameTags.Reset();
}

void CWnklClient::OnRender()
{
	if(Client()->State() == IClient::STATE_ONLINE || Client()->State() == IClient::STATE_DEMOPLAYBACK)
	{
		if(HasGameCustomBackground())
		{
			RenderCustomBackground();
		}
	}

	if(!g_Config.m_WnklAutoTeamLock ||
		Client()->State() != IClient::STATE_ONLINE ||
		GameClient()->m_Snap.m_LocalClientId < 0 ||
		!GameClient()->m_Snap.m_pLocalCharacter ||
		!GameClient()->m_Snap.m_pLocalInfo)
	{
		ResetAutoTeamLock();
		return;
	}

	const int Team = GameClient()->m_Teams.Team(GameClient()->m_Snap.m_LocalClientId);
	if(Team <= TEAM_FLOCK || Team >= TEAM_SUPER)
	{
		ResetAutoTeamLock();
		return;
	}

	if(IsLocalTeamLocked())
	{
		m_AutoTeamLockTeam = Team;
		m_AutoTeamLockStart = std::chrono::nanoseconds::zero();
		m_AutoTeamLockIssued = false;
		return;
	}

	const auto Now = time_get_nanoseconds();
	if(m_AutoTeamLockTeam != Team || m_AutoTeamLockStart == std::chrono::nanoseconds::zero())
	{
		m_AutoTeamLockTeam = Team;
		m_AutoTeamLockStart = Now;
		m_AutoTeamLockIssued = false;
	}

	if(m_AutoTeamLockIssued)
	{
		return;
	}

	if(Now - m_AutoTeamLockStart < std::chrono::seconds(g_Config.m_WnklAutoTeamLockDelay))
	{
		return;
	}

	Console()->ExecuteLine("say /lock 1", IConsole::CLIENT_ID_UNSPECIFIED);
	m_AutoTeamLockIssued = true;
}

void CWnklClient::OnStateChange(int NewState, int OldState)
{
	if(NewState != IClient::STATE_ONLINE)
	{
		ResetAutoTeamLock();
	}

	m_NameTags.OnStateChange(NewState, OldState);
}

void CWnklClient::OnShutdown()
{
	Graphics()->ClearScreenAspectOverride();
	m_NameTags.Shutdown();
	AbortTask(m_pBackgroundDownloadTask);

	if(m_HasCustomCursor)
	{
		Graphics()->UnloadTexture(&m_CursorTexture);
		m_HasCustomCursor = false;
	}
	if(m_HasCustomArrow)
	{
		Graphics()->UnloadTexture(&m_ArrowTexture);
		m_HasCustomArrow = false;
	}
	UnloadCustomBackgroundTexture();
	m_aLoadedBackgroundImage[0] = '\0';
}

void CWnklClient::OnNewSnapshot()
{
	UpdateIgnoredPlayers();
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_CORE_WNKL_LIFECYCLE_H
