#ifndef GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_PROFILES_H
#define GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_PROFILES_H

#include <string>
#include <vector>

class IStorage;

enum class ETouchPresetTemplate
{
	TWO_FINGER = 0,
	THREE_FINGER_CLAW = 1,
	FOUR_FINGER_PRO_CLAW = 2,
	NUM_PRESETS
};

class CTouchControlsProfiles
{
public:
	static constexpr const char *PROFILE_DIR = "touch_profiles";

	static std::string SanitizeProfileName(const char *pRawName);
	static const char *GetPresetTemplateName(ETouchPresetTemplate Preset);
	static std::string BuildPresetTemplateJson(ETouchPresetTemplate Preset);

	static std::vector<std::string> ListProfiles(IStorage *pStorage);
	static bool ProfileExists(IStorage *pStorage, const char *pName);
	static bool SaveProfile(IStorage *pStorage, const char *pName, const char *pJsonConfig);
	static bool LoadProfile(IStorage *pStorage, const char *pName, std::string &OutJson);
	static bool RenameProfile(IStorage *pStorage, const char *pOldName, const char *pNewName);
	static bool DeleteProfile(IStorage *pStorage, const char *pName);
};

#endif // GAME_CLIENT_COMPONENTS_TOUCH_CONTROLS_PROFILES_H
