#include "test.h"

#include <base/process.h>

#include <engine/shared/json.h>
#include <engine/storage.h>

#include <game/client/components/touch_controls_math.h>
#include <game/client/components/touch_controls_profiles.h>

#include <gtest/gtest.h>

#include <cstring>
#include <filesystem>
#include <set>
#include <string>

using namespace TouchControlsMath;

TEST(TouchControlsMath, SafeAreaInsetsScaleAndClamp)
{
	const vec2 Screen16x9(2133.333f, 1200.0f);
	const SScreenRect Disabled = ComputeSafeScreenRect(Screen16x9, 1920, 1080, 120, 60, 0, 48, false);
	EXPECT_FLOAT_EQ(Disabled.x, 0.0f);
	EXPECT_FLOAT_EQ(Disabled.y, 0.0f);
	EXPECT_FLOAT_EQ(Disabled.w, Screen16x9.x);
	EXPECT_FLOAT_EQ(Disabled.h, Screen16x9.y);

	const SScreenRect Cutout = ComputeSafeScreenRect(Screen16x9, 1920, 1080, 90, 45, 45, 27, true);
	EXPECT_NEAR(Cutout.x, 100.0f, 0.2f);
	EXPECT_NEAR(Cutout.y, 50.0f, 0.2f);
	EXPECT_NEAR(Cutout.w, Screen16x9.x - 150.0f, 0.3f);
	EXPECT_NEAR(Cutout.h, Screen16x9.y - 80.0f, 0.3f);

	// Excessive fake inset is capped at 25% of screen dimensions
	const SScreenRect Capped = ComputeSafeScreenRect(Screen16x9, 1920, 1080, 900, 900, 900, 900, true);
	EXPECT_GE(Capped.w, Screen16x9.x * 0.49f);
	EXPECT_GE(Capped.h, Screen16x9.y * 0.49f);
}

TEST(TouchControlsMath, ResolutionIndependentAnchoringAndScale)
{
	// Right-bottom anchored circular joystick
	const SUnitRect JoyUnit{755000, 580000, 225000, 400000};

	const SScreenRect Safe16x9{0.0f, 0.0f, 1200.0f * (16.0f / 9.0f), 1200.0f};
	const SScreenRect Safe20x9{0.0f, 0.0f, 1200.0f * (20.0f / 9.0f), 1200.0f};
	const SScreenRect Safe4x3{0.0f, 0.0f, 1200.0f * (4.0f / 3.0f), 1200.0f};

	const SScreenRect R16x9 = CalculateButtonScreenRect(JoyUnit, EButtonShape::CIRCLE, EHorizontalAnchor::RIGHT, EVerticalAnchor::BOTTOM, 1.0f, true, Safe16x9);
	const SScreenRect R20x9 = CalculateButtonScreenRect(JoyUnit, EButtonShape::CIRCLE, EHorizontalAnchor::RIGHT, EVerticalAnchor::BOTTOM, 1.0f, true, Safe20x9);
	const SScreenRect R4x3 = CalculateButtonScreenRect(JoyUnit, EButtonShape::CIRCLE, EHorizontalAnchor::RIGHT, EVerticalAnchor::BOTTOM, 1.0f, true, Safe4x3);

	// Circle maintains identical thumb size across ultrawide/tablet aspect ratios
	EXPECT_NEAR(R16x9.w, R16x9.h, 0.1f);
	EXPECT_NEAR(R20x9.w, R16x9.w, 0.1f);
	EXPECT_NEAR(R4x3.w, R16x9.w, 0.1f);

	// Right & bottom screen-edge margins remain invariant
	const float MarginR16 = (Safe16x9.x + Safe16x9.w) - (R16x9.x + R16x9.w);
	const float MarginR20 = (Safe20x9.x + Safe20x9.w) - (R20x9.x + R20x9.w);
	const float MarginR43 = (Safe4x3.x + Safe4x3.w) - (R4x3.x + R4x3.w);
	EXPECT_NEAR(MarginR20, MarginR16, 0.5f);
	EXPECT_NEAR(MarginR43, MarginR16, 0.5f);

	// Scaling up a right-bottom anchored button keeps its right-bottom edge fixed (does not grow off-screen)
	const SScreenRect Scaled = CalculateButtonScreenRect(JoyUnit, EButtonShape::CIRCLE, EHorizontalAnchor::RIGHT, EVerticalAnchor::BOTTOM, 1.5f, true, Safe20x9);
	EXPECT_NEAR(Scaled.w, R20x9.w * 1.5f, 0.5f);
	EXPECT_NEAR((Safe20x9.x + Safe20x9.w) - (Scaled.x + Scaled.w), MarginR20, 0.5f);
	EXPECT_LE(Scaled.x + Scaled.w, Safe20x9.x + Safe20x9.w + 0.01f);
	EXPECT_LE(Scaled.y + Scaled.h, Safe20x9.y + Safe20x9.h + 0.01f);
}

TEST(TouchControlsMath, AnchorInverseRoundTrip)
{
	const SUnitRect Rect{200000, 780000, 140000, 160000};
	const SScreenRect Safe{80.0f, 40.0f, 2500.0f, 1120.0f};

	for(int AnchorH = 0; AnchorH < (int)EHorizontalAnchor::NUM_ANCHORS; ++AnchorH)
	{
		for(int AnchorV = 0; AnchorV < (int)EVerticalAnchor::NUM_ANCHORS; ++AnchorV)
		{
			const auto H = static_cast<EHorizontalAnchor>(AnchorH);
			const auto V = static_cast<EVerticalAnchor>(AnchorV);
			const SScreenRect Screen = CalculateButtonScreenRect(Rect, EButtonShape::ROUNDED_RECT, H, V, 1.25f, true, Safe);
			const ivec2 Recovered = ComputeUnitPosFromScreenTopLeft(Screen.x, Screen.y, Rect.m_W, Rect.m_H, EButtonShape::ROUNDED_RECT, H, V, 1.25f, true, Safe);
			EXPECT_LE(std::abs(Recovered.x - Rect.m_X), 1500);
			EXPECT_LE(std::abs(Recovered.y - Rect.m_Y), 1500);
		}
	}
}

TEST(TouchControlsMath, JoystickAndDirectAimDeadzoneSensitivity)
{
	vec2 Dir;
	float Mag = 0.0f;

	// Within 10% radial deadzone -> returns false
	EXPECT_FALSE(ComputeJoystickAimVector(vec2(0.54f, 0.50f), 10, 100, Dir, Mag));
	EXPECT_FLOAT_EQ(Mag, 0.0f);

	// Right outside 10% deadzone -> smooth tiny continuous magnitude, not 0.1 jump
	EXPECT_TRUE(ComputeJoystickAimVector(vec2(0.575f, 0.50f), 10, 100, Dir, Mag));
	EXPECT_NEAR(Dir.x, 1.0f, 0.001f);
	EXPECT_NEAR(Dir.y, 0.0f, 0.001f);
	EXPECT_GT(Mag, 0.0f);
	EXPECT_LT(Mag, 0.1f);

	// 200% sensitivity doubles rescaled output and clamps cleanly at 1.0
	EXPECT_TRUE(ComputeJoystickAimVector(vec2(0.80f, 0.50f), 10, 200, Dir, Mag));
	EXPECT_FLOAT_EQ(Mag, 1.0f);

	// Direct touch deadzone holds start pos until movement exceeds threshold
	bool Outside = false;
	const vec2 Start(0.60f, 0.40f);
	const vec2 SmallJitter(0.604f, 0.402f);
	const vec2 OffsetLocked = ComputeDirectTouchAimOffset(SmallJitter, Start, 10, 100, Outside);
	EXPECT_FALSE(Outside);
	EXPECT_NEAR(OffsetLocked.x, 0.10f, 0.0001f);
	EXPECT_NEAR(OffsetLocked.y, -0.10f, 0.0001f);

	const vec2 LargeMove(0.75f, 0.40f);
	const vec2 OffsetUnlocked = ComputeDirectTouchAimOffset(LargeMove, Start, 10, 150, Outside);
	EXPECT_TRUE(Outside);
	EXPECT_NEAR(OffsetUnlocked.x, 0.25f * 1.5f, 0.001f);
}

TEST(TouchControlsMath, GridSnapBehavior)
{
	EXPECT_EQ(SnapUnitCoord(134000, 25000, true), 125000);
	EXPECT_EQ(SnapUnitCoord(142000, 25000, true), 150000);
	EXPECT_EQ(SnapUnitCoord(142000, 25000, false), 142000);
}

TEST(TouchProfiles, SanitizeAndPresetsValidJson)
{
	EXPECT_EQ(CTouchControlsProfiles::SanitizeProfileName(nullptr), "");
	EXPECT_EQ(CTouchControlsProfiles::SanitizeProfileName("   ...///:::  "), "");
	EXPECT_EQ(CTouchControlsProfiles::SanitizeProfileName("4 Parmak: Pro / Claw?*  "), "4_Parmak_Pro_Claw");
	EXPECT_EQ(CTouchControlsProfiles::SanitizeProfileName("../evil\\name.json"), "evilnamejson");

	const ETouchPresetTemplate aPresets[] = {
		ETouchPresetTemplate::TWO_FINGER,
		ETouchPresetTemplate::THREE_FINGER_CLAW,
		ETouchPresetTemplate::FOUR_FINGER_PRO_CLAW,
	};

	for(ETouchPresetTemplate Preset : aPresets)
	{
		EXPECT_TRUE(std::strlen(CTouchControlsProfiles::GetPresetTemplateName(Preset)) > 0);
		const std::string Json = CTouchControlsProfiles::BuildPresetTemplateJson(Preset);
		ASSERT_TRUE(!Json.empty());

		json_settings Settings{};
		char aError[json_error_max] = {};
		json_value *pRoot = json_parse_ex(&Settings, Json.c_str(), Json.size(), aError);
		ASSERT_NE(pRoot, nullptr);
		EXPECT_STREQ(aError, "");
		EXPECT_EQ(pRoot->type, json_object);

		const json_value *pButtons = json_object_get(pRoot, "touch-buttons");
		ASSERT_NE(pButtons, nullptr);
		EXPECT_EQ(pButtons->type, json_array);
		const int NumButtons = json_array_length(pButtons);
		EXPECT_GE(NumButtons, 14);

		bool HasPrevWeapon = false;
		bool HasNextWeapon = false;
		bool HasIngameMenu = false;
		bool HasFloatingJoystick = false;
		bool HasSlideOverMove = false;
		bool HasFire = false;
		bool HasHook = false;

		for(int i = 0; i < NumButtons; ++i)
		{
			const json_value *pBtn = json_array_get(pButtons, i);
			ASSERT_NE(pBtn, nullptr);
			const int X = json_int_get(json_object_get(pBtn, "x"));
			const int Y = json_int_get(json_object_get(pBtn, "y"));
			const int W = json_int_get(json_object_get(pBtn, "w"));
			const int H = json_int_get(json_object_get(pBtn, "h"));
			EXPECT_GE(X, 0);
			EXPECT_LE(X, 1000000);
			EXPECT_GE(Y, 0);
			EXPECT_LE(Y, 1000000);
			EXPECT_GE(W, 40000);
			EXPECT_LE(W, 500000);
			EXPECT_GE(H, 40000);
			EXPECT_LE(H, 500000);

			const char *pShape = json_string_get(json_object_get(pBtn, "shape"));
			ASSERT_NE(pShape, nullptr);
			const std::string Shape = pShape;
			EXPECT_TRUE(Shape == "rect" || Shape == "circle" || Shape == "rounded-rect" || Shape == "pill" || Shape == "borderless");

			const char *pAnchorH = json_string_get(json_object_get(pBtn, "anchor-h"));
			const char *pAnchorV = json_string_get(json_object_get(pBtn, "anchor-v"));
			ASSERT_NE(pAnchorH, nullptr);
			ASSERT_NE(pAnchorV, nullptr);

			const json_value *pBehavior = json_object_get(pBtn, "behavior");
			ASSERT_NE(pBehavior, nullptr);
			const char *pBehType = json_string_get(json_object_get(pBehavior, "type"));
			ASSERT_NE(pBehType, nullptr);

			if(std::string(pBehType) == "predefined")
			{
				const char *pId = json_string_get(json_object_get(pBehavior, "id"));
				ASSERT_NE(pId, nullptr);
				const std::string Id = pId;
				if(Id == "ingame-menu")
					HasIngameMenu = true;
				if((Id == "joystick-action" || Id == "joystick-aim") && json_boolean_get(json_object_get(pBtn, "floating")) == 1)
					HasFloatingJoystick = true;
			}
			else if(std::string(pBehType) == "bind")
			{
				const char *pCmd = json_string_get(json_object_get(pBehavior, "command"));
				ASSERT_NE(pCmd, nullptr);
				const std::string Cmd = pCmd;
				if(Cmd == "+prevweapon")
					HasPrevWeapon = true;
				if(Cmd == "+nextweapon")
					HasNextWeapon = true;
				if(Cmd == "+fire")
					HasFire = true;
				if(Cmd == "+hook")
					HasHook = true;
				const char *pTrigger = json_string_get(json_object_get(pBtn, "trigger-mode"));
				if(Cmd == "+left" && pTrigger && std::string(pTrigger) == "slide-over")
					HasSlideOverMove = true;
			}
		}

		EXPECT_TRUE(HasPrevWeapon);
		EXPECT_TRUE(HasNextWeapon);
		EXPECT_TRUE(HasIngameMenu);
		EXPECT_TRUE(HasFloatingJoystick);
		EXPECT_TRUE(HasSlideOverMove);
		EXPECT_TRUE(HasHook);
		if(Preset != ETouchPresetTemplate::TWO_FINGER)
		{
			EXPECT_TRUE(HasFire);
		}

		json_value_free(pRoot);
	}
}

TEST(TouchProfiles, StorageCrudCreateLoadRenameDelete)
{
	const std::filesystem::path TempDir = std::filesystem::temp_directory_path() / ("falconia_touch_profiles_test_" + std::to_string(process_id()));
	std::error_code Ec;
	std::filesystem::remove_all(TempDir, Ec);
	ASSERT_TRUE(std::filesystem::create_directories(TempDir, Ec));

	const std::string TempDirStr = TempDir.string();
	static const char *apArgs[] = {"touch_controls_test"};
	std::unique_ptr<IStorage> pStorage = CreateTempStorage(TempDirStr.c_str(), 1, apArgs);
	ASSERT_NE(pStorage, nullptr);

	EXPECT_TRUE(CTouchControlsProfiles::ListProfiles(pStorage.get()).empty());
	EXPECT_FALSE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Pro Claw"));

	const std::string JsonClaw = CTouchControlsProfiles::BuildPresetTemplateJson(ETouchPresetTemplate::FOUR_FINGER_PRO_CLAW);
	const std::string JsonClassic = CTouchControlsProfiles::BuildPresetTemplateJson(ETouchPresetTemplate::TWO_FINGER);
	EXPECT_TRUE(CTouchControlsProfiles::SaveProfile(pStorage.get(), "Pro Claw", JsonClaw.c_str()));
	EXPECT_TRUE(CTouchControlsProfiles::SaveProfile(pStorage.get(), "Klasik 2P", JsonClassic.c_str()));
	EXPECT_FALSE(CTouchControlsProfiles::SaveProfile(pStorage.get(), "///...", JsonClassic.c_str()));

	EXPECT_TRUE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Pro Claw"));
	EXPECT_TRUE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Pro_Claw"));
	const std::vector<std::string> vListed = CTouchControlsProfiles::ListProfiles(pStorage.get());
	EXPECT_EQ(vListed.size(), 2u);
	EXPECT_EQ(std::set<std::string>(vListed.begin(), vListed.end()), (std::set<std::string>{"Klasik_2P", "Pro_Claw"}));

	std::string LoadedJson;
	EXPECT_TRUE(CTouchControlsProfiles::LoadProfile(pStorage.get(), "Pro Claw", LoadedJson));
	EXPECT_EQ(LoadedJson, JsonClaw);

	// Rename fails if destination already exists or names match
	EXPECT_FALSE(CTouchControlsProfiles::RenameProfile(pStorage.get(), "Pro_Claw", "Klasik_2P"));
	EXPECT_TRUE(CTouchControlsProfiles::RenameProfile(pStorage.get(), "Pro_Claw", "Turnuva 4P"));
	EXPECT_FALSE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Pro_Claw"));
	EXPECT_TRUE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Turnuva_4P"));

	LoadedJson.clear();
	EXPECT_TRUE(CTouchControlsProfiles::LoadProfile(pStorage.get(), "Turnuva 4P", LoadedJson));
	EXPECT_EQ(LoadedJson, JsonClaw);

	EXPECT_TRUE(CTouchControlsProfiles::DeleteProfile(pStorage.get(), "Turnuva 4P"));
	EXPECT_FALSE(CTouchControlsProfiles::ProfileExists(pStorage.get(), "Turnuva_4P"));
	EXPECT_EQ(CTouchControlsProfiles::ListProfiles(pStorage.get()).size(), 1u);

	pStorage.reset();
	std::filesystem::remove_all(TempDir, Ec);
}
