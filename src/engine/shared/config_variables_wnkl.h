// This file can be included several times.

#ifndef MACRO_CONFIG_INT
#error "The config macros must be defined"
#define MACRO_CONFIG_INT(Name, ScriptName, Def, Min, Max, Flags, Desc) ;
#define MACRO_CONFIG_COL(Name, ScriptName, Def, Flags, Desc) ;
#define MACRO_CONFIG_STR(Name, ScriptName, Len, Def, Flags, Desc) ;
#endif

MACRO_CONFIG_INT(WnklAutoTeamLock, wnkl_auto_team_lock, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically lock your team after joining it")
MACRO_CONFIG_INT(WnklAutoTeamLockDelay, wnkl_auto_team_lock_delay, 0, 0, 60, CFGFLAG_CLIENT | CFGFLAG_SAVE, "How many seconds to wait before automatically locking your team")
MACRO_CONFIG_INT(WnklAntiQuit, wnkl_anti_quit, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Always show a confirmation popup before quitting the client")
MACRO_CONFIG_STR(WnklFirstRun, first_run, 16, "false", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Whether the WNKL first-run setup should be shown")
MACRO_CONFIG_INT(WnklServerBrowserAutoRefresh, wnkl_server_browser_auto_refresh, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically refresh the current server browser tab")
MACRO_CONFIG_INT(WnklServerBrowserRefreshInterval, wnkl_server_browser_refresh_interval, 5, 1, 30, CFGFLAG_CLIENT | CFGFLAG_SAVE, "How often to automatically refresh the current server browser tab, in seconds")
MACRO_CONFIG_INT(WnklBrFilterWnkl, wnkl_br_filter_wnkl, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show only servers where WNKL users are currently online")
MACRO_CONFIG_INT(WnklShopAutoSet, wnkl_shop_auto_set, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically apply shop assets after downloading them")
MACRO_CONFIG_INT(WnklAspectRatioEnabled, wnkl_aspect_ratio_enabled, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply a custom stretched aspect ratio to ingame rendering")
MACRO_CONFIG_INT(WnklAspectRatio, wnkl_aspect_ratio, 177, 1, 10000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom ingame aspect ratio multiplied by 100, e.g. 177 means 1.77")
MACRO_CONFIG_INT(WnklAspectRatioCustom, wnkl_aspect_ratio_custom, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Use separate width and height inputs for the ingame stretched aspect ratio")
MACRO_CONFIG_INT(WnklAspectRatioCustomX, wnkl_aspect_ratio_custom_x, 1920, 1, 100000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom aspect ratio width input, e.g. 1920")
MACRO_CONFIG_INT(WnklAspectRatioCustomY, wnkl_aspect_ratio_custom_y, 1080, 1, 100000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom aspect ratio height input, e.g. 1080")
MACRO_CONFIG_INT(WnklAspectRatioExclude, wnkl_aspect_ratio_exclude_hud, 1, 0, 7, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of ingame UI elements to render without the custom aspect ratio stretch")
MACRO_CONFIG_INT(WnklUiScale, wnkl_ui_scale, 100, 50, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Scale the menu UI in percent, where 100 is the default size")
MACRO_CONFIG_INT(WnklNewMainMenu, wnkl_new_main_menu, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the start menu in the compact WNKL layout")
MACRO_CONFIG_INT(WnklCustomBackgroundMainMenu, wnkl_custom_background_main_menu, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the selected custom background image in the main menu")
MACRO_CONFIG_INT(WnklCustomBackgroundGame, wnkl_custom_background_game, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the selected custom background image ingame behind the world")
MACRO_CONFIG_STR(WnklCustomBackgroundImage, wnkl_custom_background_image, 128, "firstbg.jpg", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Selected custom background image filename inside wnkl/backgrounds")
MACRO_CONFIG_INT(WnklEnhancedLaser, wnkl_enhanced_laser, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Use WNKL enhanced laser rendering")
MACRO_CONFIG_INT(WnklMuteSounds, wnkl_mute_sounds, 0, 0, 31, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of WNKL sound muting options")
MACRO_CONFIG_INT(WnklHideEffects, wnkl_hide_effects, 0, 0, 7, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of WNKL effect hiding options")
MACRO_CONFIG_INT(WnklChatAnimations, wnkl_chat_animations, 0, 0, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of WNKL chat animation options")
MACRO_CONFIG_INT(WnklModernUi, wnkl_modern_ui, 0, 0, 11, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of WNKL modern UI widgets")
MACRO_CONFIG_INT(WnklHorizontalSettingsTabs, wnkl_horizontal_settings_tabs, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show the main settings tabs in a horizontal top bar")
MACRO_CONFIG_INT(WnklStreamerMode, wnkl_streamer_mode, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable WNKL streamer mode")
MACRO_CONFIG_INT(WnklStreamerFlags, wnkl_streamer_flags, 0, 0, 7, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Bitmask of WNKL streamer mode options")

MACRO_CONFIG_INT(WnklVoiceChatEnable, wnkl_voice_chat_enable, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable integrated voice chat")
MACRO_CONFIG_INT(WnklVoiceChatActivationMode, wnkl_voice_chat_activation_mode, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice activation mode (0 = automatic activation, 1 = push-to-talk)")
MACRO_CONFIG_INT(WnklVoiceChatVolume, wnkl_voice_chat_volume, 100, 0, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice playback volume in percent")
MACRO_CONFIG_INT(WnklVoiceChatMicGain, wnkl_voice_chat_mic_gain, 100, 0, 300, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Microphone gain in percent")
MACRO_CONFIG_INT(WnklVoiceChatBitrate, wnkl_voice_chat_bitrate, 96, 6, 96, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice Opus bitrate in kbps")
MACRO_CONFIG_INT(WnklVoiceChatInputDevice, wnkl_voice_chat_input_device, -1, -1, 64, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice input device index (-1 = system default)")
MACRO_CONFIG_INT(WnklVoiceChatOutputDevice, wnkl_voice_chat_output_device, -1, -1, 64, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice output device index (-1 = system default)")
MACRO_CONFIG_INT(WnklVoiceChatMicMuted, wnkl_voice_chat_mic_muted, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Mute voice microphone")
MACRO_CONFIG_INT(WnklVoiceChatHeadphonesMuted, wnkl_voice_chat_headphones_muted, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Mute voice playback")
MACRO_CONFIG_INT(WnklVoiceChatMicCheck, wnkl_voice_chat_mic_check, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable microphone check (local loopback)")
MACRO_CONFIG_INT(WnklVoiceChatNameplateIcon, wnkl_voice_chat_nameplate_icon, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show microphone icon in name plates for talking players")
MACRO_CONFIG_STR(WnklVoiceChatServerAddress, wnkl_voice_chat_server_address, 128, "127.0.0.1:8777", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Voice server address")
MACRO_CONFIG_STR(WnklVoiceChatMutedNames, wnkl_voice_chat_muted_names, 512, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Comma-separated list of muted voice nicknames (case-insensitive)")
MACRO_CONFIG_STR(WnklVoiceChatNameVolumes, wnkl_voice_chat_name_volumes, 512, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Comma-separated list of voice nickname volumes in percent (name=value, case-insensitive)")

MACRO_CONFIG_INT(WnklAutoLagMessage, wnkl_auto_lag_message, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically send a message when experiencing lag")
MACRO_CONFIG_STR(WnklAutoLagMessageText, wnkl_auto_lag_message_text, 128, "lag", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Custom message to send when experiencing lag")
MACRO_CONFIG_INT(WnklAutoLagMessagePing, wnkl_auto_lag_message_ping, 200, 100, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Minimum ping threshold in milliseconds to trigger lag message")
MACRO_CONFIG_INT(WnklAutoLagMessageThreshold, wnkl_auto_lag_message_threshold, 200, 100, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Frame time threshold in milliseconds to detect real game lag")
MACRO_CONFIG_INT(WnklAutoSwitchFirstWeapon, wnkl_auto_switch_first_weapon, 0, 0, 4, CFGFLAG_CLIENT | CFGFLAG_SAVE, "First weapon to select for the WNKL auto switch bind (0 = hammer, 1 = pistol, 2 = shotgun, 3 = grenade, 4 = laser)")
MACRO_CONFIG_INT(WnklAutoSwitchSecondWeapon, wnkl_auto_switch_second_weapon, 1, 0, 4, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Second weapon to select for the WNKL auto switch bind (0 = hammer, 1 = pistol, 2 = shotgun, 3 = grenade, 4 = laser)")

// Local Practice
MACRO_CONFIG_INT(ClLocalPracticeKillToReal, cl_local_practice_kill_to_real, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Respawn at the real tee position instead of map spawn on kill")
MACRO_CONFIG_INT(ClLocalPracticeExitOnMove, cl_local_practice_exit_on_move, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Exit local practice automatically if your real tee is moved by external force")
MACRO_CONFIG_INT(ClLocalPracticeFreezeAim, cl_local_practice_freeze_aim, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Freeze mouse aiming in local practice when frozen")
MACRO_CONFIG_INT(ClLocalPracticeGhost, cl_local_practice_ghost, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show real tee as a ghost while local practice is active")
MACRO_CONFIG_INT(ClLocalPracticeGhostAlpha, cl_local_practice_ghost_alpha, 50, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Opacity of the ghost tee in local practice")
MACRO_CONFIG_INT(ClLocalPracticeGhostFade, cl_local_practice_ghost_fade, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fade ghost tee out when practice tee is close to it")
MACRO_CONFIG_INT(ClLocalPracticeAlert, cl_local_practice_alert, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Display notification alert when real tee is moved or affected on server")
MACRO_CONFIG_INT(ClLocalPracticeAlertTime, cl_local_practice_alert_time, 3, 1, 10, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Alert display duration in seconds")
MACRO_CONFIG_INT(ClLocalPracticeAlertColor, cl_local_practice_alert_color, 0, 0, 360, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Alert indicator color")

// Fast Input / Flux Input Presets & Controls
MACRO_CONFIG_INT(FastInputPower, fast_input_power, 30, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast input power percentage")
MACRO_CONFIG_INT(FastInputSharpness, fast_input_sharpness, 43, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Fast input sharpness percentage")
MACRO_CONFIG_INT(FastInputQuickStop, fast_input_quick_stop, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Gives short priority to A/D direction changes and releases")
MACRO_CONFIG_INT(FastInputNetSpikeProtection, fast_input_net_spike_protection, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Smooths input prediction during network ping spikes")
MACRO_CONFIG_INT(EcFluxInputAmount, ec_flux_input_amount, 100, 0, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Flux prediction offset in hundredths of a tick (100 = 1.00 ticks)")

// Modlar ve Otomasyon
MACRO_CONFIG_INT(BlockAwareness, block_awareness, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Highlight block zones and warn on approach")
MACRO_CONFIG_INT(FocusMode, focus_mode, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Hide non-essential UI during gameplay")
MACRO_CONFIG_INT(GoresMode, gores_mode, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Optimized physics for gores maps")
MACRO_CONFIG_INT(CopyWorld, copy_world, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Render secondary predicted copy world")
MACRO_CONFIG_INT(GameplaySounds, gameplay_sounds, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Special audio triggers for race actions")

// Recharge Bars (Weapon cooldown indicators)
MACRO_CONFIG_INT(ClShowRechargeBars, cl_show_recharge_bars, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show weapon recharge and cooldown bars below characters")

// Continue Hook Line
MACRO_CONFIG_INT(RcContinueHookLine, rc_continue_hook_line, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Continue hookline trajectory past hit obstacle")
MACRO_CONFIG_COL(RcHookLineContinueColor, rc_hook_line_continue_color, 0x50FF50FF, CFGFLAG_CLIENT | CFGFLAG_SAVE | CFGFLAG_COLALPHA, "Color of continued hookline")
MACRO_CONFIG_INT(RcContinuePlayerHookLine, rc_continue_player_hook_line, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Continue hookline trajectory past hit player")
MACRO_CONFIG_COL(RcHookLinePlayerContinueColor, rc_hook_line_player_continue_color, 0xFF9600FF, CFGFLAG_CLIENT | CFGFLAG_SAVE | CFGFLAG_COLALPHA, "Color of continued player hookline")

// Above/Same/Below Player Position Alignment Helper
MACRO_CONFIG_INT(RcNotifyWhenAbovePosPlayer, rc_notify_when_above_pos_player, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show indicator when above player/dummy")
MACRO_CONFIG_INT(RcNotifyWhenSamePosPlayer, rc_notify_when_same_pos_player, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show indicator when on same Y level as player/dummy")
MACRO_CONFIG_INT(RcNotifyWhenBelowPosPlayer, rc_notify_when_below_pos_player, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show indicator when below player/dummy")

// Dummy Swap Timer
MACRO_CONFIG_INT(RcEnableSwapTimer, rc_enable_swap_timer, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show dummy swap timer bar on HUD")
MACRO_CONFIG_INT(RcEnableSwapTimerPosY, rc_enable_swap_timer_pos_y, 70, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Vertical position of swap timer on HUD")

// Anti-AFK & Spectator Movement Alert
MACRO_CONFIG_INT(RcPlayOnMoveNonactive, rc_play_on_move_nonactive, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Play sound and show alert when your tee is moved while inactive/tabbed out")
MACRO_CONFIG_INT(RcSoundOnMoveNonactive, rc_sound_on_move_nonactive, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Alert sound when moved: 0=notification, 1=grenade boom, 2=msg ping")

// Spectator Freeview Flight
MACRO_CONFIG_INT(RcSpectatorMoveEnable, rc_spectator_move_enabled, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Allow WASD flight in spectator freeview mode")
MACRO_CONFIG_INT(RcSpectatorMoveSpeed, rc_spectator_move_speed, 100, 10, 300, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Spectator freeview flight movement speed")

// Kaizo Client Features
MACRO_CONFIG_INT(ClChatInputBackground, cl_chat_input_background, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show sleek background box behind chat input")
MACRO_CONFIG_INT(ClShowPerfStats, cl_show_perf_stats, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show real-time Effective TPS and performance stats HUD")
MACRO_CONFIG_INT(ClFastRespawn, cl_fast_respawn, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Send instant respawn packet on death")
MACRO_CONFIG_INT(ClShowSplits, cl_show_splits, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show speedrun checkpoint splits timer on HUD")
MACRO_CONFIG_INT(ClEmotionalTees, cl_emotional_tees, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Dynamically animate tee eye expressions based on state")
MACRO_CONFIG_INT(ClAutoLoginEnable, cl_auto_login_enable, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Automatically send /login password on joining server")
MACRO_CONFIG_STR(ClAutoLoginPassword, cl_auto_login_password, 128, "", CFGFLAG_CLIENT | CFGFLAG_SAVE, "Password used for automatic server /login")

// WNKL Inputs System
MACRO_CONFIG_INT(WnklInputs, wnkl_inputs, 0, 0, 6, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Input prediction mode (0 = off, 1 = fast, 2 = best, 3 = saiko, 4 = delta, 5 = f, 6 = cloud)")
MACRO_CONFIG_INT(WnklProInputAmount, wnkl_pro_input_amount, 20, 0, 1000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Best input prediction amount in 0.01 ticks")
MACRO_CONFIG_INT(WnklProInputSmoothing, wnkl_pro_input_smoothing, 0, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Best input smoothing amount (0-100%)")
MACRO_CONFIG_INT(WnklProInputLatencyComp, wnkl_pro_input_latency_comp, 0, 0, 50, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Best input latency compensation (0-50%)")
MACRO_CONFIG_INT(WnklProInputInterpolation, wnkl_pro_input_interpolation, 1, 1, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Best input interpolation mode (1 = linear, 2 = cubic, 3 = smooth)")
MACRO_CONFIG_INT(WnklProInputOthers, wnkl_pro_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply best input to other tees")
MACRO_CONFIG_INT(WnklSaikoInputAmount, wnkl_saiko_input_amount, 0, 0, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Saiko input amount in 0.01 ticks")
MACRO_CONFIG_INT(WnklSaikoInputOthers, wnkl_saiko_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply Saiko input to other tees")
MACRO_CONFIG_INT(WnklDeltaInputAmount, wnkl_delta_input_amount, 0, 0, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Delta input amount in 0.01 ticks")
MACRO_CONFIG_INT(WnklDeltaInputOthers, wnkl_delta_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply delta input to other tees")
MACRO_CONFIG_INT(WnklFInputAmount, wnkl_f_input_amount, 0, 0, 5000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "F input amount in 0.001-tick units (0=off, 1000=1.000 ticks, max 5000=5.000 ticks)")
MACRO_CONFIG_INT(WnklFInputOthers, wnkl_f_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply F input to other tees")
MACRO_CONFIG_INT(WnklCloudInputAmount, wnkl_cloud_input_amount, 0, 0, 500, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Cloud input amount in 0.01 ticks")
MACRO_CONFIG_INT(WnklCloudInputOthers, wnkl_cloud_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply cloud input to other tees")
MACRO_CONFIG_INT(WnklSnapTap, wnkl_snap_tap, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable WNKL Snap Tap SOCD directional cleaner")
MACRO_CONFIG_INT(WnklSnapTapDelay, wnkl_snap_tap_delay, 0, 0, 1000, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Snap tap delay in milliseconds")
MACRO_CONFIG_INT(WnklInputDebounce, wnkl_input_debounce, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Preserve button presses shorter than one simulation tick")
MACRO_CONFIG_INT(WnklAutoMargin, wnkl_auto_margin, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Auto margin")

// WNKL Music Player
MACRO_CONFIG_INT(WnklMusicPlayer, wnkl_music_player, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Enable Music Player HUD element")
MACRO_CONFIG_INT(WnklMusicPlayerX, wnkl_music_player_x, 20, 0, 3840, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music Player HUD X position")
MACRO_CONFIG_INT(WnklMusicPlayerY, wnkl_music_player_y, 200, 0, 2160, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music Player HUD Y position")
MACRO_CONFIG_INT(WnklMusicPlayerScale, wnkl_music_player_scale, 100, 50, 250, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music Player HUD Scale percentage")
MACRO_CONFIG_INT(WnklMusicPlayerVisualizerMode, wnkl_music_player_visualizer_mode, 1, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player visualizer mode (0=bottom, 1=center, 2=up)")
MACRO_CONFIG_INT(WnklMusicPlayerVisualizerRounding, wnkl_music_player_visualizer_rounding, 200, 0, 200, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player visualizer rounding (0=cube, 200=soft)")
MACRO_CONFIG_INT(WnklMusicPlayerVisualizerColumns, wnkl_music_player_visualizer_columns, 6, 5, 10, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player visualizer bar count")
MACRO_CONFIG_INT(WnklMusicPlayerColorMode, wnkl_music_player_color_mode, 1, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player visualizer color mode (0=static, 1=cover, 2=rainbow)")
MACRO_CONFIG_COL(WnklMusicPlayerStaticColor, wnkl_music_player_static_color, 0xFF3388FFU, CFGFLAG_CLIENT | CFGFLAG_SAVE | CFGFLAG_COLALPHA, "Static color for the music player")
MACRO_CONFIG_INT(WnklMusicPlayerBgMode, wnkl_music_player_bg_mode, 0, 0, 2, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player background mode (0=black, 1=custom, 2=cover)")
MACRO_CONFIG_COL(WnklMusicPlayerBgColor, wnkl_music_player_bg_color, 0x000000FAU, CFGFLAG_CLIENT | CFGFLAG_SAVE | CFGFLAG_COLALPHA, "Background color for the music player")
MACRO_CONFIG_INT(WnklMusicPlayerTextScale, wnkl_music_player_text_scale, 100, 70, 150, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Music player text scale in percent")
MACRO_CONFIG_INT(WnklMusicPlayerShowLyrics, wnkl_music_player_show_lyrics, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show synchronized song lyrics in the music player")
MACRO_CONFIG_INT(WnklMusicPlayerShowCurrentTime, wnkl_music_player_show_current_time, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show current time tab under lyrics")
MACRO_CONFIG_INT(WnklMusicPlayerMergeTimer, wnkl_music_player_merge_timer, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Merge game timer into the music player instead of song title")



