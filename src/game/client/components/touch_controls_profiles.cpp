#include "touch_controls_profiles.h"

#include <base/io.h>
#include <base/str.h>

#include <engine/font_icons.h>
#include <engine/shared/jsonwriter.h>
#include <engine/storage.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
struct SPresetButtonSpec
{
	int m_X;
	int m_Y;
	int m_W;
	int m_H;
	const char *m_pShape;
	const char *m_pAnchorH;
	const char *m_pAnchorV;
	const char *m_pTriggerMode = "hold";
	const char *m_pCustomLabel = "";
	const char *m_pCustomIcon = "";
	const char *m_pVisibility = "ingame";
	const char *m_pVisibility2 = "";
	const char *m_pBehaviorType = "bind";
	const char *m_pLabel = "";
	const char *m_pLabelType = "plain";
	const char *m_pCommand = "";
	const char *m_pPredefinedId = "";
	int m_ExtraMenuNum = 1;
	bool m_Floating = false;
	const char *m_pBorderColor = "D4AF3778";
	int m_BorderWidthTenths = 15;
};

void WritePresetButton(CJsonWriter &Writer, const SPresetButtonSpec &Btn)
{
	Writer.BeginObject();
	Writer.WriteAttribute("x");
	Writer.WriteIntValue(Btn.m_X);
	Writer.WriteAttribute("y");
	Writer.WriteIntValue(Btn.m_Y);
	Writer.WriteAttribute("w");
	Writer.WriteIntValue(Btn.m_W);
	Writer.WriteAttribute("h");
	Writer.WriteIntValue(Btn.m_H);
	Writer.WriteAttribute("shape");
	Writer.WriteStrValue(Btn.m_pShape);
	Writer.WriteAttribute("anchor-h");
	Writer.WriteStrValue(Btn.m_pAnchorH);
	Writer.WriteAttribute("anchor-v");
	Writer.WriteStrValue(Btn.m_pAnchorV);
	if(str_comp(Btn.m_pTriggerMode, "hold") != 0)
	{
		Writer.WriteAttribute("trigger-mode");
		Writer.WriteStrValue(Btn.m_pTriggerMode);
	}
	if(Btn.m_Floating)
	{
		Writer.WriteAttribute("floating");
		Writer.WriteBoolValue(true);
	}
	if(Btn.m_pCustomLabel[0] != '\0')
	{
		Writer.WriteAttribute("custom-label");
		Writer.WriteStrValue(Btn.m_pCustomLabel);
	}
	if(Btn.m_pCustomIcon[0] != '\0')
	{
		Writer.WriteAttribute("custom-icon");
		Writer.WriteStrValue(Btn.m_pCustomIcon);
	}
	if(Btn.m_BorderWidthTenths > 0)
	{
		Writer.WriteAttribute("border-color");
		Writer.WriteStrValue(Btn.m_pBorderColor);
		Writer.WriteAttribute("border-width");
		Writer.WriteIntValue(Btn.m_BorderWidthTenths);
	}

	Writer.WriteAttribute("visibilities");
	Writer.BeginArray();
	if(Btn.m_pVisibility[0] != '\0')
		Writer.WriteStrValue(Btn.m_pVisibility);
	if(Btn.m_pVisibility2[0] != '\0')
		Writer.WriteStrValue(Btn.m_pVisibility2);
	Writer.EndArray();

	Writer.WriteAttribute("behavior");
	Writer.BeginObject();
	Writer.WriteAttribute("type");
	Writer.WriteStrValue(Btn.m_pBehaviorType);
	if(str_comp(Btn.m_pBehaviorType, "predefined") == 0)
	{
		Writer.WriteAttribute("id");
		Writer.WriteStrValue(Btn.m_pPredefinedId);
		if(str_comp(Btn.m_pPredefinedId, "extra-menu") == 0)
		{
			Writer.WriteAttribute("number");
			Writer.WriteIntValue(Btn.m_ExtraMenuNum);
		}
	}
	else
	{
		Writer.WriteAttribute("label");
		Writer.WriteStrValue(Btn.m_pLabel);
		Writer.WriteAttribute("label-type");
		Writer.WriteStrValue(Btn.m_pLabelType);
		Writer.WriteAttribute("command");
		Writer.WriteStrValue(Btn.m_pCommand);
	}
	Writer.EndObject();
	Writer.EndObject();
}

std::string BuildProfileRelPath(const char *pSanitizedName)
{
	return std::string(CTouchControlsProfiles::PROFILE_DIR) + "/" + pSanitizedName + ".json";
}

int CollectProfileCallback(const char *pName, int IsDir, int StorageType, void *pUser)
{
	(void)StorageType;
	if(IsDir)
		return 0;
	const size_t Len = str_length(pName);
	if(Len <= 5 || str_comp_nocase(pName + Len - 5, ".json") != 0)
		return 0;
	auto *pvProfiles = static_cast<std::vector<std::string> *>(pUser);
	pvProfiles->emplace_back(pName, Len - 5);
	return 0;
}
} // namespace

std::string CTouchControlsProfiles::SanitizeProfileName(const char *pRawName)
{
	if(!pRawName)
		return "";
	std::string Result;
	Result.reserve(48);
	for(const unsigned char *p = reinterpret_cast<const unsigned char *>(pRawName); *p != '\0' && Result.size() < 48; ++p)
	{
		const unsigned char Ch = *p;
		if(Ch == '/' || Ch == '\\' || Ch == ':' || Ch == '*' || Ch == '?' || Ch == '"' || Ch == '<' || Ch == '>' || Ch == '|' || Ch == '.')
			continue;
		if(Ch < 32)
			continue;
		if(Ch == ' ')
		{
			if(!Result.empty() && Result.back() != ' ' && Result.back() != '_')
				Result.push_back('_');
			continue;
		}
		Result.push_back(static_cast<char>(Ch));
	}
	while(!Result.empty() && (Result.back() == '_' || Result.back() == ' '))
		Result.pop_back();
	return Result;
}

const char *CTouchControlsProfiles::GetPresetTemplateName(ETouchPresetTemplate Preset)
{
	switch(Preset)
	{
	case ETouchPresetTemplate::TWO_FINGER: return "2 Parmak (Klasik)";
	case ETouchPresetTemplate::THREE_FINGER_CLAW: return "3 Parmak Claw";
	case ETouchPresetTemplate::FOUR_FINGER_PRO_CLAW: return "4 Parmak Pro Claw";
	default: return "2 Parmak (Klasik)";
	}
}

std::string CTouchControlsProfiles::BuildPresetTemplateJson(ETouchPresetTemplate Preset)
{
	CJsonStringWriter Writer;
	Writer.BeginObject();
	Writer.WriteAttribute("direct-touch-ingame");
	Writer.WriteStrValue(Preset == ETouchPresetTemplate::TWO_FINGER ? "action" : "disabled");
	Writer.WriteAttribute("direct-touch-spectate");
	Writer.WriteStrValue("aim");
	Writer.WriteAttribute("background-color-inactive");
	Writer.WriteStrValue("0D132270");
	Writer.WriteAttribute("background-color-active");
	Writer.WriteStrValue("D4AF3798");
	Writer.WriteAttribute("touch-buttons");
	Writer.BeginArray();

	auto Add = [&](const SPresetButtonSpec &Spec) {
		WritePresetButton(Writer, Spec);
	};

	// Common top center vote buttons
	Add({.m_X = 390000, .m_Y = 20000, .m_W = 95000, .m_H = 70000, .m_pShape = "pill", .m_pAnchorH = "center", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pVisibility = "vote-active", .m_pVisibility2 = "-demo-player", .m_pLabel = "Vote yes", .m_pLabelType = "localized", .m_pCommand = "vote yes"});
	Add({.m_X = 515000, .m_Y = 20000, .m_W = 95000, .m_H = 70000, .m_pShape = "pill", .m_pAnchorH = "center", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pVisibility = "vote-active", .m_pVisibility2 = "-demo-player", .m_pLabel = "Vote no", .m_pLabelType = "localized", .m_pCommand = "vote no"});

	// Top left Menu/ESC + Extra Menu
	Add({.m_X = 18000, .m_Y = 20000, .m_W = 75000, .m_H = 80000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "", .m_pBehaviorType = "predefined", .m_pPredefinedId = "ingame-menu"});
	Add({.m_X = 103000, .m_Y = 20000, .m_W = 75000, .m_H = 80000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "", .m_pBehaviorType = "predefined", .m_pPredefinedId = "extra-menu", .m_ExtraMenuNum = 1});

	// Extra menu utilities (zoom, chat, emoticon, spectate, scoreboard)
	Add({.m_X = 18000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "extra-menu", .m_pVisibility2 = "zoom-allowed", .m_pLabel = "Zoom+", .m_pCommand = "zoom+"});
	Add({.m_X = 103000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "extra-menu", .m_pVisibility2 = "zoom-allowed", .m_pLabel = "Zoom-", .m_pCommand = "zoom-"});
	Add({.m_X = 188000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "extra-menu", .m_pLabel = "Skor", .m_pCommand = "+scoreboard"});
	Add({.m_X = 273000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomIcon = FontIcon::COMMENT, .m_pVisibility = "extra-menu", .m_pVisibility2 = "-demo-player", .m_pLabel = "Chat", .m_pLabelType = "localized", .m_pCommand = "chat all"});
	Add({.m_X = 358000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "extra-menu", .m_pVisibility2 = "ingame", .m_pBehaviorType = "predefined", .m_pPredefinedId = "emoticon"});
	Add({.m_X = 358000, .m_Y = 120000, .m_W = 75000, .m_H = 72000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pVisibility = "extra-menu", .m_pVisibility2 = "-ingame", .m_pBehaviorType = "predefined", .m_pPredefinedId = "spectate"});

	// Top right Dummy Toggle (when connected)
	Add({.m_X = 805000, .m_Y = 20000, .m_W = 85000, .m_H = 76000, .m_pShape = "rounded-rect", .m_pAnchorH = "right", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Dummy", .m_pVisibility = "dummy-connected", .m_pLabel = "Toggle dummy", .m_pLabelType = "localized", .m_pCommand = "toggle cl_dummy 0 1"});

	if(Preset == ETouchPresetTemplate::TWO_FINGER)
	{
		// Classic 2-thumb mobile layout
		Add({.m_X = 18000, .m_Y = 770000, .m_W = 130000, .m_H = 200000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_LEFT, .m_pLabel = "Move left", .m_pLabelType = "localized", .m_pCommand = "+left"});
		Add({.m_X = 158000, .m_Y = 770000, .m_W = 130000, .m_H = 200000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_RIGHT, .m_pLabel = "Move right", .m_pLabelType = "localized", .m_pCommand = "+right"});
		Add({.m_X = 88000, .m_Y = 585000, .m_W = 140000, .m_H = 165000, .m_pShape = "circle", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pCustomIcon = FontIcon::CHEVRON_UP, .m_pLabel = "Jump", .m_pLabelType = "localized", .m_pCommand = "+jump"});

		Add({.m_X = 190000, .m_Y = 20000, .m_W = 72000, .m_H = 80000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah-", .m_pLabel = "Prev. weapon", .m_pLabelType = "localized", .m_pCommand = "+prevweapon"});
		Add({.m_X = 272000, .m_Y = 20000, .m_W = 72000, .m_H = 80000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah+", .m_pLabel = "Next weapon", .m_pLabelType = "localized", .m_pCommand = "+nextweapon"});

		Add({.m_X = 900000, .m_Y = 20000, .m_W = 82000, .m_H = 76000, .m_pShape = "rounded-rect", .m_pAnchorH = "right", .m_pAnchorV = "top", .m_pBehaviorType = "predefined", .m_pPredefinedId = "swap-action"});
		Add({.m_X = 745000, .m_Y = 570000, .m_W = 230000, .m_H = 400000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pBehaviorType = "predefined", .m_pPredefinedId = "joystick-action", .m_Floating = true});
		Add({.m_X = 635000, .m_Y = 780000, .m_W = 100000, .m_H = 180000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pCustomLabel = "Kanca", .m_pLabel = "Hook", .m_pCommand = "+hook"});
	}
	else if(Preset == ETouchPresetTemplate::THREE_FINGER_CLAW)
	{
		// Left thumb moves, left index jumps, right thumb aims & fires/hooks
		Add({.m_X = 18000, .m_Y = 770000, .m_W = 135000, .m_H = 200000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_LEFT, .m_pLabel = "Move left", .m_pLabelType = "localized", .m_pCommand = "+left"});
		Add({.m_X = 163000, .m_Y = 770000, .m_W = 135000, .m_H = 200000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_RIGHT, .m_pLabel = "Move right", .m_pLabelType = "localized", .m_pCommand = "+right"});

		// Left index jump & weapons
		Add({.m_X = 18000, .m_Y = 230000, .m_W = 145000, .m_H = 190000, .m_pShape = "circle", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pCustomIcon = FontIcon::CHEVRON_UP, .m_pLabel = "Jump", .m_pLabelType = "localized", .m_pCommand = "+jump"});
		Add({.m_X = 190000, .m_Y = 20000, .m_W = 72000, .m_H = 80000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah-", .m_pLabel = "Prev. weapon", .m_pLabelType = "localized", .m_pCommand = "+prevweapon"});
		Add({.m_X = 272000, .m_Y = 20000, .m_W = 72000, .m_H = 80000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah+", .m_pLabel = "Next weapon", .m_pLabelType = "localized", .m_pCommand = "+nextweapon"});

		// Right thumb pure aim + dedicated Hook & Fire arc
		Add({.m_X = 760000, .m_Y = 580000, .m_W = 215000, .m_H = 385000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pBehaviorType = "predefined", .m_pPredefinedId = "joystick-aim", .m_Floating = true});
		Add({.m_X = 635000, .m_Y = 760000, .m_W = 115000, .m_H = 205000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pCustomLabel = "Ates", .m_pLabel = "Fire", .m_pCommand = "+fire"});
		Add({.m_X = 655000, .m_Y = 540000, .m_W = 115000, .m_H = 205000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pCustomLabel = "Kanca", .m_pLabel = "Hook", .m_pCommand = "+hook"});
	}
	else // FOUR_FINGER_PRO_CLAW
	{
		// Left thumb: slide-over L/R strafe
		Add({.m_X = 18000, .m_Y = 760000, .m_W = 140000, .m_H = 210000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_LEFT, .m_pLabel = "Move left", .m_pLabelType = "localized", .m_pCommand = "+left"});
		Add({.m_X = 168000, .m_Y = 760000, .m_W = 140000, .m_H = 210000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "bottom", .m_pTriggerMode = "slide-over", .m_pCustomIcon = FontIcon::CHEVRON_RIGHT, .m_pLabel = "Move right", .m_pLabelType = "localized", .m_pCommand = "+right"});

		// Left index: dedicated big Jump + weapon cycle + quick weapons
		Add({.m_X = 18000, .m_Y = 230000, .m_W = 150000, .m_H = 190000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pCustomLabel = "Ziplama", .m_pCustomIcon = FontIcon::CHEVRON_UP, .m_pLabel = "Jump", .m_pLabelType = "localized", .m_pCommand = "+jump"});
		Add({.m_X = 190000, .m_Y = 20000, .m_W = 68000, .m_H = 78000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah-", .m_pLabel = "Prev. weapon", .m_pLabelType = "localized", .m_pCommand = "+prevweapon"});
		Add({.m_X = 266000, .m_Y = 20000, .m_W = 68000, .m_H = 78000, .m_pShape = "pill", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Silah+", .m_pLabel = "Next weapon", .m_pLabelType = "localized", .m_pCommand = "+nextweapon"});
		Add({.m_X = 190000, .m_Y = 230000, .m_W = 68000, .m_H = 76000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Cekic", .m_pLabel = "Hammer", .m_pCommand = "+weapon1"});
		Add({.m_X = 266000, .m_Y = 230000, .m_W = 68000, .m_H = 76000, .m_pShape = "rounded-rect", .m_pAnchorH = "left", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "Lazer", .m_pLabel = "Laser", .m_pCommand = "+weapon5"});

		// Right index: dedicated Hook + Fire + Hammerfly toggle
		Add({.m_X = 855000, .m_Y = 125000, .m_W = 128000, .m_H = 195000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "top", .m_pCustomLabel = "Kanca", .m_pLabel = "Hook", .m_pCommand = "+hook"});
		Add({.m_X = 715000, .m_Y = 125000, .m_W = 128000, .m_H = 195000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "top", .m_pCustomLabel = "Ates", .m_pLabel = "Fire", .m_pCommand = "+fire"});
		Add({.m_X = 900000, .m_Y = 20000, .m_W = 82000, .m_H = 76000, .m_pShape = "rounded-rect", .m_pAnchorH = "right", .m_pAnchorV = "top", .m_pTriggerMode = "tap", .m_pCustomLabel = "H.Fly", .m_pVisibility = "dummy-connected", .m_pLabel = "Hammerfly", .m_pCommand = "toggle cl_dummy_hammer 0 1"});

		// Right thumb: huge precision Floating Aim Joystick
		Add({.m_X = 735000, .m_Y = 550000, .m_W = 245000, .m_H = 420000, .m_pShape = "circle", .m_pAnchorH = "right", .m_pAnchorV = "bottom", .m_pBehaviorType = "predefined", .m_pPredefinedId = "joystick-aim", .m_Floating = true});
	}

	Writer.EndArray();
	Writer.EndObject();
	return Writer.GetOutputString();
}

std::vector<std::string> CTouchControlsProfiles::ListProfiles(IStorage *pStorage)
{
	std::vector<std::string> vProfiles;
	if(!pStorage)
		return vProfiles;
	pStorage->ListDirectory(IStorage::TYPE_SAVE, PROFILE_DIR, CollectProfileCallback, &vProfiles);
	std::sort(vProfiles.begin(), vProfiles.end(), [](const std::string &A, const std::string &B) {
		return str_comp_nocase(A.c_str(), B.c_str()) < 0;
	});
	vProfiles.erase(std::unique(vProfiles.begin(), vProfiles.end()), vProfiles.end());
	return vProfiles;
}

bool CTouchControlsProfiles::ProfileExists(IStorage *pStorage, const char *pName)
{
	const std::string Clean = SanitizeProfileName(pName);
	if(!pStorage || Clean.empty())
		return false;
	return pStorage->FileExists(BuildProfileRelPath(Clean.c_str()).c_str(), IStorage::TYPE_SAVE);
}

bool CTouchControlsProfiles::SaveProfile(IStorage *pStorage, const char *pName, const char *pJsonConfig)
{
	const std::string Clean = SanitizeProfileName(pName);
	if(!pStorage || Clean.empty() || !pJsonConfig)
		return false;
	pStorage->CreateFolder(PROFILE_DIR, IStorage::TYPE_SAVE);
	const std::string Path = BuildProfileRelPath(Clean.c_str());
	IOHANDLE File = pStorage->OpenFile(Path.c_str(), IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
		return false;
	const unsigned Len = str_length(pJsonConfig);
	const unsigned Written = io_write(File, pJsonConfig, Len);
	io_close(File);
	return Written == Len;
}

bool CTouchControlsProfiles::LoadProfile(IStorage *pStorage, const char *pName, std::string &OutJson)
{
	OutJson.clear();
	const std::string Clean = SanitizeProfileName(pName);
	if(!pStorage || Clean.empty())
		return false;
	const std::string Path = BuildProfileRelPath(Clean.c_str());
	void *pData = nullptr;
	unsigned Len = 0;
	if(!pStorage->ReadFile(Path.c_str(), IStorage::TYPE_SAVE, &pData, &Len) || !pData)
		return false;
	OutJson.assign(static_cast<const char *>(pData), Len);
	free(pData);
	return !OutJson.empty();
}

bool CTouchControlsProfiles::RenameProfile(IStorage *pStorage, const char *pOldName, const char *pNewName)
{
	const std::string OldClean = SanitizeProfileName(pOldName);
	const std::string NewClean = SanitizeProfileName(pNewName);
	if(!pStorage || OldClean.empty() || NewClean.empty() || OldClean == NewClean)
		return false;
	if(ProfileExists(pStorage, NewClean.c_str()))
		return false;
	std::string Json;
	if(!LoadProfile(pStorage, OldClean.c_str(), Json))
		return false;
	if(!SaveProfile(pStorage, NewClean.c_str(), Json.c_str()))
		return false;
	pStorage->RemoveFile(BuildProfileRelPath(OldClean.c_str()).c_str(), IStorage::TYPE_SAVE);
	return true;
}

bool CTouchControlsProfiles::DeleteProfile(IStorage *pStorage, const char *pName)
{
	const std::string Clean = SanitizeProfileName(pName);
	if(!pStorage || Clean.empty())
		return false;
	return pStorage->RemoveFile(BuildProfileRelPath(Clean.c_str()).c_str(), IStorage::TYPE_SAVE);
}
