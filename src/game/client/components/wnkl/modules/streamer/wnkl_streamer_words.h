#ifndef GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_WNKL_STREAMER_WORDS_H
#define GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_WNKL_STREAMER_WORDS_H

static constexpr const char *STREAMER_WORDS_FILE = "streamer_words.txt";
static const char *const gs_apDefaultStreamerWords[] = {
	"пидор",
	"чурка",
	"петух",
	"петушок",
	"петушня",
	"пидорасы",
	"пидрилы",
	"негры",
	"нигеры",
	"негор",
	"негар",
	"nigger",
	"niggers",
	"nigga",
	"niga",
	"sniggers",
	"niggerz",
	"пидорасня",
	"пидорасина",
	"kys",
	"kill your self",
	"suicide",
	"суицид",
	"суициднись",
	"убейся",
	"вскройся",
	"нiгер",
	"HuGGER",
};

static bool WordExists(const std::vector<std::string> &vWords, const char *pWord)
{
	return std::any_of(vWords.begin(), vWords.end(), [pWord](const std::string &Word) {
		return str_utf8_comp_nocase(Word.c_str(), pWord) == 0;
	});
}

bool CWnklClient::IsStreamerModeEnabled() const
{
	return g_Config.m_WnklStreamerMode != 0;
}

bool CWnklClient::HasStreamerFlag(int Flag) const
{
	return IsStreamerModeEnabled() && (g_Config.m_WnklStreamerFlags & Flag) != 0;
}

void CWnklClient::EnsureStreamerWordsLoaded()
{
	if(m_StreamerWordsLoaded)
	{
		return;
	}

	m_StreamerWordsLoaded = true;
	m_vStreamerBlockedWords.clear();

	for(const char *pWord : gs_apDefaultStreamerWords)
	{
		m_vStreamerBlockedWords.emplace_back(pWord);
	}

	IOHANDLE File = Storage()->OpenFile(STREAMER_WORDS_FILE, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(File)
	{
		CLineReader LineReader;
		LineReader.OpenFile(File);
		while(const char *pLine = LineReader.Get())
		{
			char aWord[128];
			str_copy(aWord, pLine, sizeof(aWord));
			str_utf8_trim_right(aWord);
			const char *pTrimmed = str_utf8_skip_whitespaces(aWord);
			if(*pTrimmed != '\0' && !WordExists(m_vStreamerBlockedWords, pTrimmed))
			{
				m_vStreamerBlockedWords.emplace_back(pTrimmed);
			}
		}
		io_close(File);
	}
}

void CWnklClient::SaveStreamerWords() const
{
	IOHANDLE File = Storage()->OpenFile(STREAMER_WORDS_FILE, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
	{
		return;
	}

	for(const auto &Word : m_vStreamerBlockedWords)
	{
		io_write(File, Word.c_str(), Word.length());
		io_write(File, "\n", 1);
	}
	io_close(File);
}

void CWnklClient::AddStreamerBlockedWord(const char *pWord)
{
	EnsureStreamerWordsLoaded();

	char aWord[128];
	str_copy(aWord, pWord, sizeof(aWord));
	str_utf8_trim_right(aWord);
	const char *pTrimmedWord = str_utf8_skip_whitespaces(aWord);
	if(*pTrimmedWord == '\0' || WordExists(m_vStreamerBlockedWords, pTrimmedWord))
	{
		return;
	}

	m_vStreamerBlockedWords.emplace_back(pTrimmedWord);
	SaveStreamerWords();
}

void CWnklClient::RemoveStreamerBlockedWord(int Index)
{
	EnsureStreamerWordsLoaded();

	if(Index < 0 || Index >= (int)m_vStreamerBlockedWords.size())
	{
		return;
	}

	m_vStreamerBlockedWords.erase(m_vStreamerBlockedWords.begin() + Index);
	SaveStreamerWords();
}

const std::vector<std::string> &CWnklClient::StreamerBlockedWords()
{
	EnsureStreamerWordsLoaded();
	return m_vStreamerBlockedWords;
}

void CWnklClient::BuildStreamerBlockedWordsPreview(char *pOutput, size_t OutputSize)
{
	EnsureStreamerWordsLoaded();

	pOutput[0] = '\0';
	for(size_t i = 0; i < m_vStreamerBlockedWords.size(); ++i)
	{
		if(i != 0)
		{
			str_append(pOutput, ", ", OutputSize);
		}
		str_append(pOutput, m_vStreamerBlockedWords[i].c_str(), OutputSize);
	}
}

int CWnklClient::StreamerBlockedWordCount()
{
	EnsureStreamerWordsLoaded();
	return (int)m_vStreamerBlockedWords.size();
}

#endif // GAME_CLIENT_COMPONENTS_WNKL_MODULES_STREAMER_WNKL_STREAMER_WORDS_H
