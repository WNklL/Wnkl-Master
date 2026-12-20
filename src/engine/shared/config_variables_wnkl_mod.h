// This file can be included several times.

#ifndef MACRO_CONFIG_INT
#error "The config macros must be defined"
#define MACRO_CONFIG_INT(Name, ScriptName, Def, Min, Max, Flags, Desc) ;
#define MACRO_CONFIG_COL(Name, ScriptName, Def, Flags, Desc) ;
#define MACRO_CONFIG_STR(Name, ScriptName, Len, Def, Flags, Desc) ;
#endif

// =========================================================================
// Falconia Visual Effects & Client UI Features
// =========================================================================
MACRO_CONFIG_INT(WnklExtEnable, wnkl_ext_enable, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Master toggle for Falconia visual effects and UI features")

// Corner Indicator (Offscreen Teammate / Player Radar)
MACRO_CONFIG_INT(WnklModCornerIndicator, wnkl_mod_corner_indicator, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show off-screen teammate indicators at screen borders")
MACRO_CONFIG_INT(WnklModCornerIndicatorShowAlive, wnkl_mod_corner_indicator_show_alive, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show alive teammates on screen edge")
MACRO_CONFIG_INT(WnklModCornerIndicatorShowFrozen, wnkl_mod_corner_indicator_show_frozen, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show frozen teammates on screen edge")
MACRO_CONFIG_INT(WnklModCornerIndicatorIndicateLastTeammate, wnkl_mod_corner_indicator_indicate_last_teammate, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Highlight last surviving teammate")
MACRO_CONFIG_INT(WnklModCornerIndicatorSizeAlive, wnkl_mod_corner_indicator_size_alive, 28, 10, 80, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Indicator size alive")
MACRO_CONFIG_INT(WnklModCornerIndicatorSizeFrozen, wnkl_mod_corner_indicator_size_frozen, 28, 10, 80, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Indicator size frozen")
MACRO_CONFIG_INT(WnklModCornerIndicatorLastTeammateSize, wnkl_mod_corner_indicator_last_teammate_size, 34, 10, 80, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Indicator size last teammate")
MACRO_CONFIG_INT(WnklModCornerIndicatorOnlyInTeam, wnkl_mod_corner_indicator_only_in_team, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Only show indicators when in a team")

// Keystrokes HUD
MACRO_CONFIG_INT(WnklModKeystrokes, wnkl_mod_keystrokes, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show Keystrokes HUD on screen")
MACRO_CONFIG_INT(WnklModKeystrokesX, wnkl_mod_keystrokes_x, 85, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Keystrokes HUD X position (%)")
MACRO_CONFIG_INT(WnklModKeystrokesY, wnkl_mod_keystrokes_y, 75, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Keystrokes HUD Y position (%)")
MACRO_CONFIG_INT(WnklModKeystrokesScale, wnkl_mod_keystrokes_scale, 100, 30, 250, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Keystrokes HUD Scale (%)")
MACRO_CONFIG_INT(WnklModKeystrokesShowMouse, wnkl_mod_keystrokes_show_mouse, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show LMB & RMB buttons in Keystrokes HUD")
MACRO_CONFIG_INT(WnklModKeystrokesShowSpace, wnkl_mod_keystrokes_show_space, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show Space (Jump) button in Keystrokes HUD")
MACRO_CONFIG_INT(WnklModKeystrokesShowWS, wnkl_mod_keystrokes_show_ws, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show W & S keys in Keystrokes HUD")
MACRO_CONFIG_INT(WnklModKeystrokesShowCps, wnkl_mod_keystrokes_show_cps, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show Clicks Per Second (CPS) on mouse buttons")
MACRO_CONFIG_INT(WnklModKeystrokesTheme, wnkl_mod_keystrokes_theme, 1, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Keystrokes color theme (0: Klasik Dark, 1: Siber Neon Cyan, 2: RGB Prizma, 3: Karbon Altin)")
MACRO_CONFIG_INT(WnklModKeystrokesOutline, wnkl_mod_keystrokes_outline, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show neon outline around keys")

// Cursor Trail
MACRO_CONFIG_INT(WnklModCursorTrail, wnkl_mod_cursor_trail, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show cursor trail behind crosshair")
MACRO_CONFIG_INT(WnklModCursorTrailFrames, wnkl_mod_cursor_trail_frames, 12, 1, 50, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Number of frames in cursor trail")
MACRO_CONFIG_INT(WnklModCursorTrailSize, wnkl_mod_cursor_trail_size, 100, 10, 300, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Cursor trail size (%)")
MACRO_CONFIG_INT(WnklModCursorTrailOpacity, wnkl_mod_cursor_trail_opacity, 70, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Cursor trail opacity (%)")

// Chat Bubbles
MACRO_CONFIG_INT(WnklModChatBubbles, wnkl_mod_chat_bubbles, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show speech bubbles above player tees when they chat")
MACRO_CONFIG_INT(WnklModChatBubbleDuration, wnkl_mod_chat_bubble_duration, 5, 1, 20, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Chat bubble duration in seconds")
MACRO_CONFIG_INT(WnklModChatBubbleSize, wnkl_mod_chat_bubble_size, 8, 4, 20, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Chat bubble font size")

// Weapon VFX (Laser Glow, Shotgun Glow, Rocket Glow)
MACRO_CONFIG_INT(WnklModLaserGlow, wnkl_mod_laser_glow, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable dynamic laser glow VFX")
MACRO_CONFIG_INT(WnklModLaserGlowPower, wnkl_mod_laser_glow_power, 50, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Laser glow intensity")
MACRO_CONFIG_INT(WnklModLaserGlowMode, wnkl_mod_laser_glow_mode, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Laser glow style (0 = Classic, 1 = Prism, 2 = Pulse, 3 = Crystal)")
MACRO_CONFIG_COL(WnklModLaserGlowColor, wnkl_mod_laser_glow_color, 0, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom laser glow color (0 for default)")

MACRO_CONFIG_INT(WnklModShotgunGlow, wnkl_mod_shotgun_glow, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable dynamic shotgun glow VFX")
MACRO_CONFIG_INT(WnklModShotgunGlowPower, wnkl_mod_shotgun_glow_power, 50, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Shotgun glow intensity")
MACRO_CONFIG_INT(WnklModShotgunGlowMode, wnkl_mod_shotgun_glow_mode, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Shotgun glow style (0 = Classic, 1 = Prism, 2 = Pulse, 3 = Crystal)")
MACRO_CONFIG_COL(WnklModShotgunGlowColor, wnkl_mod_shotgun_glow_color, 0, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom shotgun glow color (0 for default)")

MACRO_CONFIG_INT(WnklModRocketGlow, wnkl_mod_rocket_glow, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable rocket glow trail VFX")
MACRO_CONFIG_INT(WnklModRocketGlowPower, wnkl_mod_rocket_glow_power, 50, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Rocket glow trail intensity")
MACRO_CONFIG_INT(WnklModRocketGlowMode, wnkl_mod_rocket_glow_mode, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Rocket glow style (0 = Classic, 1 = Pulse, 2 = Prism, 3 = Crystal)")
MACRO_CONFIG_COL(WnklModRocketGlowColor, wnkl_mod_rocket_glow_color, 0, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom rocket glow trail color (0 for default)")

// Fast Actions (Quick Action Wheel / Binds)
MACRO_CONFIG_INT(WnklModFastActions, wnkl_mod_fast_actions, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable Fast Actions quick radial / bind bar")
MACRO_CONFIG_INT(WnklModFastActionsAnimTime, wnkl_mod_fast_actions_anim_time, 250, 0, 1000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions animation duration (ms)")
MACRO_CONFIG_STR(WnklModFastActionSlot1Name, wnkl_mod_fa_slot1_name, 64, "Pause", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 1 name")
MACRO_CONFIG_STR(WnklModFastActionSlot1Cmd, wnkl_mod_fa_slot1_cmd, 256, "/pause", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 1 command")
MACRO_CONFIG_STR(WnklModFastActionSlot2Name, wnkl_mod_fa_slot2_name, 64, "Kill", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 2 name")
MACRO_CONFIG_STR(WnklModFastActionSlot2Cmd, wnkl_mod_fa_slot2_cmd, 256, "kill", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 2 command")
MACRO_CONFIG_STR(WnklModFastActionSlot3Name, wnkl_mod_fa_slot3_name, 64, "Rescue", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 3 name")
MACRO_CONFIG_STR(WnklModFastActionSlot3Cmd, wnkl_mod_fa_slot3_cmd, 256, "/r", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 3 command")
MACRO_CONFIG_STR(WnklModFastActionSlot4Name, wnkl_mod_fa_slot4_name, 64, "Teleport", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 4 name")
MACRO_CONFIG_STR(WnklModFastActionSlot4Cmd, wnkl_mod_fa_slot4_cmd, 256, "/tele", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 4 command")
MACRO_CONFIG_STR(WnklModFastActionSlot5Name, wnkl_mod_fa_slot5_name, 64, "Practice", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 5 name")
MACRO_CONFIG_STR(WnklModFastActionSlot5Cmd, wnkl_mod_fa_slot5_cmd, 256, "/practice", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 5 command")
MACRO_CONFIG_STR(WnklModFastActionSlot6Name, wnkl_mod_fa_slot6_name, 64, "Restart", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 6 name")
MACRO_CONFIG_STR(WnklModFastActionSlot6Cmd, wnkl_mod_fa_slot6_cmd, 256, "/restart", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast Actions slot 6 command")

// Flying Nameplates (Floating smooth nameplates)
MACRO_CONFIG_INT(WnklModFlyingNamePlates, wnkl_mod_flying_nameplates, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable physics-based smooth floating nameplates")
MACRO_CONFIG_INT(WnklModFlyingNamePlatesLift, wnkl_mod_flying_nameplates_lift, 8, 0, 50, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Floating nameplate lift offset")
MACRO_CONFIG_INT(WnklModFlyingNamePlatesDrag, wnkl_mod_flying_nameplates_drag, 12, 0, 50, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Floating nameplate velocity drag")
MACRO_CONFIG_INT(WnklModFlyingNamePlatesFollow, wnkl_mod_flying_nameplates_follow, 15, 1, 50, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Floating nameplate follow speed")
MACRO_CONFIG_INT(WnklModFlyingNamePlatesHideLine, wnkl_mod_flying_nameplates_hideline, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Hide balloon tether rope on flying nameplates")

// 3D Particles
MACRO_CONFIG_INT(WnklMod3DParticles, wnkl_mod_3d_particles, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable floating 3D wireframe particles")
MACRO_CONFIG_INT(WnklMod3DParticlesType, wnkl_mod_3d_particles_type, 1, 1, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles shape (1 = Cube, 2 = Heart, 3 = Mixed)")
MACRO_CONFIG_INT(WnklMod3DParticlesSizeMax, wnkl_mod_3d_particles_size_max, 16, 4, 40, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles maximum size")
MACRO_CONFIG_INT(WnklMod3DParticlesDensity, wnkl_mod_3d_particles_density, 20, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles density / count (%)")
MACRO_CONFIG_INT(WnklMod3DParticlesSpeed, wnkl_mod_3d_particles_speed, 30, 0, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles drift speed")
MACRO_CONFIG_INT(WnklMod3DParticlesDepth, wnkl_mod_3d_particles_depth, 200, 50, 800, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles depth range")
MACRO_CONFIG_INT(WnklMod3DParticlesAlpha, wnkl_mod_3d_particles_alpha, 70, 10, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles opacity (%)")
MACRO_CONFIG_INT(WnklMod3DParticlesColorMode, wnkl_mod_3d_particles_color_mode, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles color mode (0 = Custom, 1 = Rainbow, 2 = Random)")
MACRO_CONFIG_COL(WnklMod3DParticlesColor, wnkl_mod_3d_particles_color, 16777215, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles custom color")
MACRO_CONFIG_INT(WnklMod3DParticlesGlow, wnkl_mod_3d_particles_glow, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles glow effect")
MACRO_CONFIG_INT(WnklMod3DParticlesPushStrength, wnkl_mod_3d_particles_push_strength, 300, 0, 1000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "3D Particles push-away strength from player")

// Hook VFX (Rainbow, Fire, Lightning, Cosmic)
MACRO_CONFIG_INT(WnklModHookVfx, wnkl_mod_hook_vfx, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable Hook visual effects (Hook VFX)")
MACRO_CONFIG_INT(WnklModHookVfxMode, wnkl_mod_hook_vfx_mode, 1, 0, 4, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Hook VFX style (0 = Standard, 1 = Rainbow, 2 = Fire, 3 = Lightning, 4 = Cosmic)")
MACRO_CONFIG_INT(WnklModHookVfxOwnOnly, wnkl_mod_hook_vfx_own_only, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Only apply Hook VFX to own tee")
MACRO_CONFIG_INT(WnklModHookVfxSparks, wnkl_mod_hook_vfx_sparks, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show sparks and embers along hook chain")
MACRO_CONFIG_COL(WnklModHookVfxColor, wnkl_mod_hook_vfx_color, 0, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom hook VFX color (0 for automatic)")

// Player Aura & Atmospheric Effects
MACRO_CONFIG_INT(WnklModTeeAura, wnkl_mod_tee_aura, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable pulsating Tee energy glow aura")
MACRO_CONFIG_COL(WnklModTeeAuraColor, wnkl_mod_tee_aura_color, 0, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom Tee glow aura color (0 for body color)")
MACRO_CONFIG_INT(WnklModAirJumpShockwave, wnkl_mod_air_jump_shockwave, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show expanding shockwave ring on double jump")
MACRO_CONFIG_INT(WnklModWeatherEffect, wnkl_mod_weather_effect, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atmospheric weather particles (0 = Off, 1 = Snow, 2 = Rain, 3 = Falling Stars)")
