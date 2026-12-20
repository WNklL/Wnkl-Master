#include "warlist.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>

void CWarList::OnNewSnapshot()
{
	UpdateWarPlayers();
}

void CWarList::OnConsoleInit()
{
	IConfigManager *pConfigManager = Kernel()->RequestInterface<IConfigManager>();
	if(pConfigManager)
		pConfigManager->RegisterCallback(ConfigSaveCallback, this, ConfigDomain::TCLIENTWARLIST);

	Console()->Register("update_war_group", "i[group_index] s[name] i[color]", CFGFLAG_CLIENT, ConUpsertWarType, this, "Update or add a specific war group");
	Console()->Register("add_war_entry", "s[group] s[name] s[clan] r[reason]", CFGFLAG_CLIENT, ConAddWarEntry, this, "Adds a specific war entry");

	Console()->Register("war_name", "s[group] s[name] ?r[reason]", CFGFLAG_CLIENT, ConName, this, "Add a name war entry");
	Console()->Register("war_clan", "s[group] s[clan] ?r[reason]", CFGFLAG_CLIENT, ConClan, this, "Add a clan war entry");
	Console()->Register("remove_war_name", "s[group] s[name]", CFGFLAG_CLIENT, ConRemoveName, this, "Remove a name war entry");
	Console()->Register("remove_war_clan", "s[group] s[clan]", CFGFLAG_CLIENT, ConRemoveClan, this, "Remove a clan war entry");

	// In-game commands
	Console()->Register("war_name_index", "i[group_index] s[name] ?r[reason]", CFGFLAG_CLIENT, ConNameIndex, this, "Add a war entry by group index");
	Console()->Register("war_clan_index", "i[group_index] s[name] ?r[reason]", CFGFLAG_CLIENT, ConClanIndex, this, "Add a clan war entry by group index");
	Console()->Register("remove_war_name_index", "i[group_index] s[name]", CFGFLAG_CLIENT, ConRemoveNameIndex, this, "Remove a war entry by group index");
	Console()->Register("remove_war_clan_index", "i[group_index] s[name]", CFGFLAG_CLIENT, ConRemoveClanIndex, this, "Remove a clan war entry by group index");

	// Easy war commands
	Console()->Register("war", "s[name] ?r[reason]", CFGFLAG_CLIENT, ConWar, this, "Add a player to enemy war list");
	Console()->Register("clanwar", "s[name_or_clan] ?r[reason]", CFGFLAG_CLIENT, ConClanWar, this, "Add a clan to enemy war list");
	Console()->Register("delwar", "s[name]", CFGFLAG_CLIENT, ConDelWar, this, "Remove a player from enemy war list");
	Console()->Register("unwar", "s[name]", CFGFLAG_CLIENT, ConDelWar, this, "Remove a player from enemy war list");
	Console()->Register("delclanwar", "s[name_or_clan]", CFGFLAG_CLIENT, ConDelClanWar, this, "Remove a clan from enemy war list");
	Console()->Register("unclanwar", "s[name_or_clan]", CFGFLAG_CLIENT, ConDelClanWar, this, "Remove a clan from enemy war list");

	Console()->Register("team_war", "s[name] ?r[reason]", CFGFLAG_CLIENT, ConTeam, this, "Add a player to team list");
	Console()->Register("clanteam", "s[name_or_clan] ?r[reason]", CFGFLAG_CLIENT, ConClanTeam, this, "Add a clan to team list");
	Console()->Register("delteam", "s[name]", CFGFLAG_CLIENT, ConDelTeam, this, "Remove a player from team list");
	Console()->Register("unteam", "s[name]", CFGFLAG_CLIENT, ConDelTeam, this, "Remove a player from team list");
	Console()->Register("delclanteam", "s[name_or_clan]", CFGFLAG_CLIENT, ConDelClanTeam, this, "Remove a clan from team list");
	Console()->Register("unclanteam", "s[name_or_clan]", CFGFLAG_CLIENT, ConDelClanTeam, this, "Remove a clan from team list");

	Console()->Register("warlist", "?s[filter]", CFGFLAG_CLIENT, ConWarList, this, "List all war entries");
	Console()->Register("clearwar", "", CFGFLAG_CLIENT, ConClearWar, this, "Clear all war entries");
}

// In-game war Commands
void CWarList::ConNameIndex(IConsole::IResult *pResult, void *pUserData)
{
	int Index = pResult->GetInteger(0);
	const char *pName = pResult->GetString(1);
	const char *pReason = pResult->GetString(2);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->AddWarEntryInGame(Index, pName, pReason, false);
}
void CWarList::ConClanIndex(IConsole::IResult *pResult, void *pUserData)
{
	int Index = pResult->GetInteger(0);
	const char *pName = pResult->GetString(1);
	const char *pReason = pResult->GetString(2);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->AddWarEntryInGame(Index, pName, pReason, true);
}
void CWarList::ConRemoveNameIndex(IConsole::IResult *pResult, void *pUserData)
{
	int Index = pResult->GetInteger(0);
	const char *pName = pResult->GetString(1);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(Index, pName, false);
}
void CWarList::ConRemoveClanIndex(IConsole::IResult *pResult, void *pUserData)
{
	int Index = pResult->GetInteger(0);
	const char *pName = pResult->GetString(1);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(Index, pName, true);
}

void CWarList::ConWar(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	const char *pName = pResult->GetString(0);
	const char *pReason = pResult->NumArguments() > 1 ? pResult->GetString(1) : "";
	pThis->AddWarEntryInGame(1, pName, pReason, false);
}

void CWarList::ConClanWar(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	const char *pName = pResult->GetString(0);
	const char *pReason = pResult->NumArguments() > 1 ? pResult->GetString(1) : "";
	pThis->AddWarEntryInGame(1, pName, pReason, true);
}

void CWarList::ConDelWar(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(1, pResult->GetString(0), false);
}

void CWarList::ConDelClanWar(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(1, pResult->GetString(0), true);
}

void CWarList::ConTeam(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	const char *pName = pResult->GetString(0);
	const char *pReason = pResult->NumArguments() > 1 ? pResult->GetString(1) : "";
	pThis->AddWarEntryInGame(2, pName, pReason, false);
}

void CWarList::ConClanTeam(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	const char *pName = pResult->GetString(0);
	const char *pReason = pResult->NumArguments() > 1 ? pResult->GetString(1) : "";
	pThis->AddWarEntryInGame(2, pName, pReason, true);
}

void CWarList::ConDelTeam(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(2, pResult->GetString(0), false);
}

void CWarList::ConDelClanTeam(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntryInGame(2, pResult->GetString(0), true);
}

void CWarList::ConWarList(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->PrintWarList();
}

void CWarList::ConClearWar(IConsole::IResult *pResult, void *pUserData)
{
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->ClearWarList();
}

void CWarList::ConRemoveNameWar(IConsole::IResult *pResult, void *pUserData) { ConDelWar(pResult, pUserData); }
void CWarList::ConRemoveClanWar(IConsole::IResult *pResult, void *pUserData) { ConDelClanWar(pResult, pUserData); }
void CWarList::ConNameTeam(IConsole::IResult *pResult, void *pUserData) { ConTeam(pResult, pUserData); }
void CWarList::ConRemoveNameTeam(IConsole::IResult *pResult, void *pUserData) { ConDelTeam(pResult, pUserData); }
void CWarList::ConRemoveClanTeam(IConsole::IResult *pResult, void *pUserData) { ConDelClanTeam(pResult, pUserData); }

// Generic Commands
void CWarList::ConName(IConsole::IResult *pResult, void *pUserData)
{
	const char *pType = pResult->GetString(0);
	const char *pName = pResult->GetString(1);
	const char *pReason = pResult->GetString(2);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->AddWarEntry(pName, "", pReason, pType);
}
void CWarList::ConClan(IConsole::IResult *pResult, void *pUserData)
{
	const char *pType = pResult->GetString(0);
	const char *pClan = pResult->GetString(1);
	const char *pReason = pResult->GetString(2);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->AddWarEntry("", pClan, pReason, pType);
}
void CWarList::ConRemoveName(IConsole::IResult *pResult, void *pUserData)
{
	const char *pType = pResult->GetString(0);
	const char *pName = pResult->GetString(1);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntry(pName, "", pType);
}
void CWarList::ConRemoveClan(IConsole::IResult *pResult, void *pUserData)
{
	const char *pType = pResult->GetString(0);
	const char *pClan = pResult->GetString(1);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->RemoveWarEntry("", pClan, pType);
}

// Backend Commands for config file
void CWarList::ConAddWarEntry(IConsole::IResult *pResult, void *pUserData)
{
	const char *pType = pResult->GetString(0);
	const char *pName = pResult->GetString(1);
	const char *pClan = pResult->GetString(2);
	const char *pReason = pResult->GetString(3);
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->AddWarEntry(pName, pClan, pReason, pType);
}
void CWarList::ConUpsertWarType(IConsole::IResult *pResult, void *pUserData)
{
	int Index = pResult->GetInteger(0);
	const char *pType = pResult->GetString(1);
	unsigned int ColorInt = pResult->GetInteger(2);
	ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(ColorInt));
	CWarList *pThis = static_cast<CWarList *>(pUserData);
	pThis->UpsertWarType(Index, pType, Color);
}

void CWarList::AddWarEntryInGame(int WarType, const char *pName, const char *pReason, bool IsClan)
{
	if(!pName || pName[0] == '\0')
		return;
	if(WarType < 0 || WarType >= (int)m_WarTypes.size())
		return;

	CWarType *pWarType = m_WarTypes[WarType];
	CWarEntry Entry(pWarType);
	str_copy(Entry.m_aReason, pReason);

	if(IsClan)
	{
		bool FoundUser = false;
		for(auto &Client : GameClient()->m_aClients)
		{
			if(!Client.m_Active)
				continue;
			if(str_comp(Client.m_aName, pName) == 0)
			{
				FoundUser = true;
				if(Client.m_aClan[0] != '\0')
				{
					str_copy(Entry.m_aClan, Client.m_aClan);
				}
				else
				{
					char aBuf[128];
					str_format(aBuf, sizeof(aBuf), "[WarList] Player '%s' does not have a clan", pName);
					GameClient()->Echo(aBuf);
					return;
				}
				break;
			}
		}
		if(!FoundUser)
		{
			str_copy(Entry.m_aClan, pName);
		}
	}
	else
	{
		str_copy(Entry.m_aName, pName);
	}

	if(!g_Config.m_TcWarListAllowDuplicates)
		RemoveWarEntryDuplicates(Entry.m_aName, Entry.m_aClan);

	AddWarEntry(Entry.m_aName, Entry.m_aClan, Entry.m_aReason, Entry.m_pWarType->m_aWarName);
	UpdateWarPlayers();
	if(GameClient()->ConfigManager())
		GameClient()->ConfigManager()->Save();

	char aBuf[256];
	if(IsClan)
	{
		if(Entry.m_aReason[0])
			str_format(aBuf, sizeof(aBuf), "[WarList] Added clan '%s' to %s list (Reason: %s)", Entry.m_aClan, Entry.m_pWarType->m_aWarName, Entry.m_aReason);
		else
			str_format(aBuf, sizeof(aBuf), "[WarList] Added clan '%s' to %s list", Entry.m_aClan, Entry.m_pWarType->m_aWarName);
	}
	else
	{
		if(Entry.m_aReason[0])
			str_format(aBuf, sizeof(aBuf), "[WarList] Added player '%s' to %s list (Reason: %s)", Entry.m_aName, Entry.m_pWarType->m_aWarName, Entry.m_aReason);
		else
			str_format(aBuf, sizeof(aBuf), "[WarList] Added player '%s' to %s list", Entry.m_aName, Entry.m_pWarType->m_aWarName);
	}
	GameClient()->Echo(aBuf);
}

void CWarList::RemoveWarEntryInGame(int WarType, const char *pName, bool IsClan)
{
	if(!pName || pName[0] == '\0')
		return;
	if(WarType >= (int)m_WarTypes.size())
		return;

	CWarType *pWarType = WarType >= 0 ? m_WarTypes[WarType] : nullptr;
	char aTargetClan[MAX_CLAN_LENGTH] = "";
	char aTargetName[MAX_NAME_LENGTH] = "";

	if(IsClan)
	{
		bool FoundUser = false;
		for(auto &Client : GameClient()->m_aClients)
		{
			if(!Client.m_Active)
				continue;
			if(str_comp(Client.m_aName, pName) == 0)
			{
				FoundUser = true;
				if(Client.m_aClan[0] != '\0')
				{
					str_copy(aTargetClan, Client.m_aClan);
				}
				break;
			}
		}
		if(!FoundUser || aTargetClan[0] == '\0')
		{
			str_copy(aTargetClan, pName);
		}
	}
	else
	{
		str_copy(aTargetName, pName);
	}

	bool Removed = false;
	for(auto It = m_vWarEntries.begin(); It != m_vWarEntries.end();)
	{
		bool Match = false;
		if(IsClan)
			Match = (str_comp(It->m_aClan, aTargetClan) == 0 && aTargetClan[0] != '\0');
		else
			Match = (str_comp(It->m_aName, aTargetName) == 0 && aTargetName[0] != '\0');

		if(Match && (!pWarType || It->m_pWarType == pWarType))
		{
			It = m_vWarEntries.erase(It);
			Removed = true;
		}
		else
		{
			++It;
		}
	}

	UpdateWarPlayers();
	if(GameClient()->ConfigManager())
		GameClient()->ConfigManager()->Save();

	char aBuf[128];
	if(Removed)
	{
		if(IsClan)
			str_format(aBuf, sizeof(aBuf), "[WarList] Removed clan '%s' from list", aTargetClan);
		else
			str_format(aBuf, sizeof(aBuf), "[WarList] Removed player '%s' from list", aTargetName);
	}
	else
	{
		if(IsClan)
			str_format(aBuf, sizeof(aBuf), "[WarList] Clan '%s' was not found in list", aTargetClan);
		else
			str_format(aBuf, sizeof(aBuf), "[WarList] Player '%s' was not found in list", aTargetName);
	}
	GameClient()->Echo(aBuf);
}

void CWarList::UpdateWarEntry(int Index, const char *pName, const char *pClan, const char *pReason, CWarType *pType)
{
	if(Index >= 0 && Index < static_cast<int>(m_vWarEntries.size()))
	{
		str_copy(m_vWarEntries[Index].m_aName, pName);
		str_copy(m_vWarEntries[Index].m_aClan, pClan);
		str_copy(m_vWarEntries[Index].m_aReason, pReason);
		m_vWarEntries[Index].m_pWarType = pType;
	}
}

void CWarList::UpsertWarType(int Index, const char *pType, ColorRGBA Color)
{
	if(str_comp(pType, "none") == 0)
		return;

	if(Index >= 0 && Index < static_cast<int>(m_WarTypes.size()))
	{
		str_copy(m_WarTypes[Index]->m_aWarName, pType);
		m_WarTypes[Index]->m_Color = Color;
	}
	else
	{
		AddWarType(pType, Color);
	}
}

void CWarList::AddWarEntry(const char *pName, const char *pClan, const char *pReason, const char *pType)
{
	if(str_comp(pName, "") == 0 && str_comp(pClan, "") == 0)
		return;

	CWarType *WarType = FindWarType(pType);
	if(WarType == m_pWarTypeNone)
	{
		AddWarType(pType, ColorRGBA(0.0f, 0.0f, 0.0f, 1.0f));
		WarType = FindWarType(pType);
	}

	CWarEntry Entry(WarType);
	str_copy(Entry.m_aReason, pReason);

	if(str_comp(pClan, "") != 0)
		str_copy(Entry.m_aClan, pClan);
	else if(str_comp(pName, "") != 0)
		str_copy(Entry.m_aName, pName);

	if(!g_Config.m_TcWarListAllowDuplicates)
		RemoveWarEntryDuplicates(pName, pClan);
	m_vWarEntries.push_back(Entry);
}

void CWarList::RemoveWarEntryDuplicates(const char *pName, const char *pClan)
{
	if(str_comp(pName, "") == 0 && str_comp(pClan, "") == 0)
		return;

	for(auto It = m_vWarEntries.begin(); It != m_vWarEntries.end();)
	{
		bool IsDuplicate =
			(str_comp(It->m_aName, pName) == 0) &&
			(str_comp(It->m_aClan, pClan) == 0);

		if(IsDuplicate)
			It = m_vWarEntries.erase(It);
		else
			++It;
	}
}

void CWarList::AddWarType(const char *pType, ColorRGBA Color)
{
	if(str_comp(pType, "none") == 0)
		return;

	CWarType *Type = FindWarType(pType);
	if(Type == m_pWarTypeNone)
	{
		CWarType *NewType = new CWarType(pType, Color);
		m_WarTypes.push_back(NewType);
	}
	else
	{
		Type->m_Color = Color;
	}
}

void CWarList::RemoveWarEntry(const char *pName, const char *pClan, const char *pType)
{
	CWarType *pWarType = FindWarType(pType);
	CWarEntry Entry(pWarType, pName, pClan, "");
	auto It = std::find(m_vWarEntries.begin(), m_vWarEntries.end(), Entry);
	if(It != m_vWarEntries.end())
		m_vWarEntries.erase(It);
}

void CWarList::RemoveWarEntry(CWarEntry *Entry)
{
	auto It = std::find_if(m_vWarEntries.begin(), m_vWarEntries.end(),
		[Entry](const CWarEntry &WarEntry) { return &WarEntry == Entry; });
	if(It != m_vWarEntries.end())
		m_vWarEntries.erase(It);
}

void CWarList::RemoveWarType(const char *pType)
{
	CWarType Type(pType);

	auto It = std::find_if(m_WarTypes.begin(), m_WarTypes.end(),
		[&Type](CWarType *pWarTypePtr) { return *pWarTypePtr == Type; });
	if(It != m_WarTypes.end())
	{
		// Don't remove default war types
		if(!(*It)->m_Removable)
			return;

		// Find all war entries and set them to None if they are using this type
		for(CWarEntry &Entry : m_vWarEntries)
		{
			if(*Entry.m_pWarType == **It)
			{
				Entry.m_pWarType = m_pWarTypeNone;
			}
		}
		m_WarTypes.erase(It);
	}
}

CWarType *CWarList::FindWarType(const char *pType)
{
	CWarType Type(pType);
	auto It = std::find_if(m_WarTypes.begin(), m_WarTypes.end(),
		[&Type](CWarType *pWarTypePtr) { return *pWarTypePtr == Type; });
	if(It != m_WarTypes.end())
		return *It;
	else
		return m_pWarTypeNone;
}

CWarEntry *CWarList::FindWarEntry(const char *pName, const char *pClan, const char *pType)
{
	CWarType *pWarType = FindWarType(pType);
	CWarEntry Entry(pWarType, pName, pClan, "");
	auto It = std::find(m_vWarEntries.begin(), m_vWarEntries.end(), Entry);

	if(It != m_vWarEntries.end())
		return &(*It);
	else
		return nullptr;
}

ColorRGBA CWarList::GetPriorityColor(int ClientId)
{
	if(m_WarPlayers[ClientId].m_WarClan && !m_WarPlayers[ClientId].m_WarName)
		return m_WarPlayers[ClientId].m_ClanColor;
	else
		return m_WarPlayers[ClientId].m_NameColor;
}

ColorRGBA CWarList::GetNameplateColor(int ClientId)
{
	return m_WarPlayers[ClientId].m_NameColor;
}

ColorRGBA CWarList::GetClanColor(int ClientId)
{
	return m_WarPlayers[ClientId].m_ClanColor;
}

bool CWarList::GetAnyWar(int ClientId)
{
	if(ClientId < 0)
		return false;
	return m_WarPlayers[ClientId].m_WarClan || m_WarPlayers[ClientId].m_WarName;
}

bool CWarList::GetNameWar(int ClientId)
{
	if(ClientId < 0)
		return false;
	return m_WarPlayers[ClientId].m_WarName;
}
bool CWarList::GetClanWar(int ClientId)
{
	if(ClientId < 0)
		return false;
	return m_WarPlayers[ClientId].m_WarClan;
}

void CWarList::GetReason(char *pReason, int ClientId)
{
	str_copy(pReason, m_WarPlayers[ClientId].m_aReason, sizeof(m_WarPlayers[ClientId].m_aReason));
}

CWarDataCache &CWarList::GetWarData(int ClientId)
{
	return m_WarPlayers[ClientId];
}

void CWarList::SortWarEntries()
{
	// TODO
}

void CWarList::UpdateWarPlayers()
{
	for(int i = 0; i < (int)m_WarTypes.size(); ++i)
		m_WarTypes[i]->m_Index = i;

	for(int i = 0; i < MAX_CLIENTS; ++i)
	{
		if(!GameClient()->m_aClients[i].m_Active)
			continue;

		m_WarPlayers[i].m_WarName = false;
		m_WarPlayers[i].m_WarClan = false;
		memset(m_WarPlayers[i].m_aReason, 0, sizeof(m_WarPlayers[i].m_aReason));
		m_WarPlayers[i].m_NameColor = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		m_WarPlayers[i].m_ClanColor = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		m_WarPlayers[i].m_WarGroupMatches.clear();
		m_WarPlayers[i].m_WarGroupMatches.resize((int)m_WarTypes.size(), false);

		for(CWarEntry &Entry : m_vWarEntries)
		{
			if(str_comp(GameClient()->m_aClients[i].m_aName, Entry.m_aName) == 0 && str_comp(Entry.m_aName, "") != 0)
			{
				str_copy(m_WarPlayers[i].m_aReason, Entry.m_aReason);
				m_WarPlayers[i].m_WarName = true;
				m_WarPlayers[i].m_NameColor = Entry.m_pWarType->m_Color;
				m_WarPlayers[i].m_WarGroupMatches[Entry.m_pWarType->m_Index] = true;
			}
			else if(str_comp(GameClient()->m_aClients[i].m_aClan, Entry.m_aClan) == 0 && str_comp(Entry.m_aClan, "") != 0)
			{
				// Name war reason has priority over clan war reason
				if(!m_WarPlayers[i].m_WarName)
					str_copy(m_WarPlayers[i].m_aReason, Entry.m_aReason);

				m_WarPlayers[i].m_WarClan = true;
				m_WarPlayers[i].m_ClanColor = Entry.m_pWarType->m_Color;
				m_WarPlayers[i].m_WarGroupMatches[Entry.m_pWarType->m_Index] = true;
			}
		}
	}
}

CWarList::~CWarList()
{
	for(CWarType *WarType : m_WarTypes)
		delete WarType;
	m_WarTypes.clear();
}

CWarList::CWarList()
{
	str_copy(m_WarTypes[0]->m_aWarName, "none");
	m_WarTypes[0]->m_Color = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
}

static inline void EscapeParam(char *pDst, const char *pSrc, int Size)
{
	str_escape(&pDst, pSrc, pDst + Size);
}

void CWarList::ConfigSaveCallback(IConfigManager *pConfigManager, void *pUserData)
{
	CWarList *pThis = (CWarList *)pUserData;

	char aBuf[1024];
	for(int i = 0; i < static_cast<int>(pThis->m_WarTypes.size()); i++)
	{
		CWarType &WarType = *pThis->m_WarTypes[i];

		// Imported wartypes don't get saved
		if(WarType.m_Imported)
			continue;

		char aEscapeType[MAX_WARLIST_TYPE_LENGTH * 2];
		EscapeParam(aEscapeType, WarType.m_aWarName, sizeof(aEscapeType));
		ColorHSLA Color = color_cast<ColorHSLA>(WarType.m_Color);

		str_format(aBuf, sizeof(aBuf), "update_war_group %d \"%s\" %d", i, aEscapeType, Color.Pack(false));
		pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENTWARLIST);
	}
	for(CWarEntry &Entry : pThis->m_vWarEntries)
	{
		// Imported entries don't get saved
		if(Entry.m_Imported)
			continue;

		char aEscapeType[MAX_WARLIST_TYPE_LENGTH * 2];
		char aEscapeName[MAX_NAME_LENGTH * 2];
		char aEscapeClan[MAX_CLAN_LENGTH * 2];
		char aEscapeReason[MAX_WARLIST_REASON_LENGTH * 2];
		EscapeParam(aEscapeType, Entry.m_pWarType->m_aWarName, sizeof(aEscapeType));
		EscapeParam(aEscapeName, Entry.m_aName, sizeof(aEscapeName));
		EscapeParam(aEscapeClan, Entry.m_aClan, sizeof(aEscapeClan));
		EscapeParam(aEscapeReason, Entry.m_aReason, sizeof(aEscapeReason));

		str_format(aBuf, sizeof(aBuf), "add_war_entry \"%s\" \"%s\" \"%s\" \"%s\"", aEscapeType, aEscapeName, aEscapeClan, aEscapeReason);
		pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENTWARLIST);
	}
}

void CWarList::ParseTargetAndReason(const char *pArgs, char *pTarget, int TargetSize, char *pReason, int ReasonSize)
{
	pTarget[0] = '\0';
	pReason[0] = '\0';

	if(!pArgs)
		return;

	const char *pCur = str_utf8_skip_whitespaces(pArgs);
	if(!*pCur)
		return;

	if(*pCur == '"')
	{
		pCur++; // skip opening quote
		int i = 0;
		while(*pCur && *pCur != '"' && i < TargetSize - 1)
		{
			pTarget[i++] = *pCur++;
		}
		pTarget[i] = '\0';
		if(*pCur == '"')
			pCur++;
	}
	else
	{
		// First check if an active player's name is a prefix of pCur
		int BestLen = 0;
		for(const auto &Client : GameClient()->m_aClients)
		{
			if(!Client.m_Active || Client.m_aName[0] == '\0')
				continue;
			int NameLen = str_length(Client.m_aName);
			if(str_comp_num(pCur, Client.m_aName, NameLen) == 0)
			{
				if(pCur[NameLen] == '\0' || str_isspace(pCur[NameLen]))
				{
					if(NameLen > BestLen)
						BestLen = NameLen;
				}
			}
		}

		if(BestLen > 0)
		{
			str_copy(pTarget, pCur, std::min(TargetSize, BestLen + 1));
			pCur += BestLen;
		}
		else
		{
			int i = 0;
			while(*pCur && !str_isspace(*pCur) && i < TargetSize - 1)
			{
				pTarget[i++] = *pCur++;
			}
			pTarget[i] = '\0';
		}
	}

	pCur = str_utf8_skip_whitespaces(pCur);
	if(*pCur)
	{
		if(*pCur == '"')
		{
			pCur++;
			int i = 0;
			while(*pCur && *pCur != '"' && i < ReasonSize - 1)
			{
				pReason[i++] = *pCur++;
			}
			pReason[i] = '\0';
		}
		else
		{
			str_copy(pReason, pCur, ReasonSize);
		}
	}
}

void CWarList::PrintWarList()
{
	GameClient()->Echo("--- War List ---");
	if(m_vWarEntries.empty())
	{
		GameClient()->Echo("War list is empty.");
		return;
	}

	char aBuf[256];
	for(size_t i = 0; i < m_vWarEntries.size(); ++i)
	{
		const auto &Entry = m_vWarEntries[i];
		const char *pTypeName = Entry.m_pWarType ? Entry.m_pWarType->m_aWarName : "none";
		if(Entry.m_aClan[0])
		{
			if(Entry.m_aReason[0])
				str_format(aBuf, sizeof(aBuf), "[%d] [Clan] %s (%s) - %s", (int)i + 1, Entry.m_aClan, pTypeName, Entry.m_aReason);
			else
				str_format(aBuf, sizeof(aBuf), "[%d] [Clan] %s (%s)", (int)i + 1, Entry.m_aClan, pTypeName);
		}
		else
		{
			if(Entry.m_aReason[0])
				str_format(aBuf, sizeof(aBuf), "[%d] %s (%s) - %s", (int)i + 1, Entry.m_aName, pTypeName, Entry.m_aReason);
			else
				str_format(aBuf, sizeof(aBuf), "[%d] %s (%s)", (int)i + 1, Entry.m_aName, pTypeName);
		}
		GameClient()->Echo(aBuf);
	}
}

void CWarList::ClearWarList()
{
	m_vWarEntries.clear();
	UpdateWarPlayers();
	if(GameClient()->ConfigManager())
		GameClient()->ConfigManager()->Save();
	GameClient()->Echo("[WarList] War list cleared.");
}

bool CWarList::TryHandleChatCommand(const char *pLine)
{
	if(!pLine)
		return false;

	const char *pStr = str_utf8_skip_whitespaces(pLine);
	if(*pStr != '!' && *pStr != '.')
		return false;

	// Skip prefix '!' or '.'
	pStr++;
	pStr = str_utf8_skip_whitespaces(pStr);

	char aCommand[64];
	int i = 0;
	while(*pStr && !str_isspace(*pStr) && i < (int)sizeof(aCommand) - 1)
	{
		aCommand[i++] = *pStr++;
	}
	aCommand[i] = '\0';

	pStr = str_utf8_skip_whitespaces(pStr);

	if(str_comp_nocase(aCommand, "war") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !war <player> [reason]");
			return true;
		}
		AddWarEntryInGame(1, aTarget, aReason, false);
		return true;
	}
	else if(str_comp_nocase(aCommand, "clanwar") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !clanwar <clan/player> [reason]");
			return true;
		}
		AddWarEntryInGame(1, aTarget, aReason, true);
		return true;
	}
	else if(str_comp_nocase(aCommand, "delwar") == 0 || str_comp_nocase(aCommand, "unwar") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !delwar <player>");
			return true;
		}
		RemoveWarEntryInGame(1, aTarget, false);
		return true;
	}
	else if(str_comp_nocase(aCommand, "delclanwar") == 0 || str_comp_nocase(aCommand, "unclanwar") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !delclanwar <clan/player>");
			return true;
		}
		RemoveWarEntryInGame(1, aTarget, true);
		return true;
	}
	else if(str_comp_nocase(aCommand, "team") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !team <player> [reason]");
			return true;
		}
		AddWarEntryInGame(2, aTarget, aReason, false);
		return true;
	}
	else if(str_comp_nocase(aCommand, "clanteam") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !clanteam <clan/player> [reason]");
			return true;
		}
		AddWarEntryInGame(2, aTarget, aReason, true);
		return true;
	}
	else if(str_comp_nocase(aCommand, "delteam") == 0 || str_comp_nocase(aCommand, "unteam") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !delteam <player>");
			return true;
		}
		RemoveWarEntryInGame(2, aTarget, false);
		return true;
	}
	else if(str_comp_nocase(aCommand, "delclanteam") == 0 || str_comp_nocase(aCommand, "unclanteam") == 0)
	{
		char aTarget[MAX_NAME_LENGTH];
		char aReason[MAX_WARLIST_REASON_LENGTH];
		ParseTargetAndReason(pStr, aTarget, sizeof(aTarget), aReason, sizeof(aReason));
		if(aTarget[0] == '\0')
		{
			GameClient()->Echo("Usage: !delclanteam <clan/player>");
			return true;
		}
		RemoveWarEntryInGame(2, aTarget, true);
		return true;
	}
	else if(str_comp_nocase(aCommand, "warlist") == 0)
	{
		PrintWarList();
		return true;
	}
	else if(str_comp_nocase(aCommand, "clearwar") == 0)
	{
		ClearWarList();
		return true;
	}

	return false;
}
