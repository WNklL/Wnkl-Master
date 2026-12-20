# <img src="https://tags.quomy.win/WNKL.png" width="40" style="vertical-align: middle;"> Falconia (v3.12.0)

A custom [DDNet](https://ddnet.org/) 20.1 client redesigned with the **White Hawk & Celestial Gold** Falconia interface, quality-of-life features, visual enhancements, and community integration.

> Built on top of the [DDNet](https://github.com/ddnet/ddnet) and [TClient](https://github.com/sjrc6/TClient) source code. Inspired by TClient and RushieClient.  
> Developers: [quomy](https://github.com/quomy), [rXelelo](https://github.com/rXelelo)

---

## Features

### 🎨 Visuals
- Custom background images and animated backgrounds (shown in menu and/or in-game)
- Custom aspect ratio / stretch with per-element HUD exclusion bitmask
- Enhanced laser rendering
- Tiny tees, cursor scaling, white feet rendering
- Custom cursor and arrow textures (loaded from Texture Library)
- Chat animations, modern UI widgets, horizontal settings tabs
- Configurable effect and sound muting (bitmask-based)
- Moving tiles in entities view

### 🛍️ Texture Shop (Texture Library integration)
An in-client browser for [Texture Library](https://teeworlds.xyz/data) — the community texture library.
- Browse and search Tee Skins, Gun Packs, Particles, Entities, Emoticons, HUD, Cursors, Arrows
- Preview textures before downloading
- Auto-apply assets after download (`wnkl_shop_auto_set`)

### 🎙️ Voice Chat
Integrated proximity/team voice chat powered by the Opus audio codec.
- Push-to-talk or automatic voice activation
- Per-player volume control and muting
- Configurable mic gain, bitrate (up to 96 kbps), input/output device selection
- Microphone loopback check
- Nameplate microphone icon for talking players
- Custom voice server address

### ⚡ Performance & Input
- Multi-mode input prediction (`wnkl_inputs`: Fast, Best/Pro, Saiko, Delta, F, and Cloud schemes) — predicts inputs ahead of the next server tick
- Snap Tap SOCD directional cleaner (`wnkl_snap_tap`) and sub-tick input debounce (`wnkl_input_debounce`)
- Improved antiping algorithm with configurable uncertainty scale
- Prediction margin adjustment while frozen and automatic dynamic margin (`wnkl_auto_margin`)
- Anti-latency tools: remove antiping in freeze, smooth prediction margin
- Mouse distance scaling for improved precision
- Mouse boundary limiting

### 🧩 Gameplay & Practice
- Local Practice mode (`cl_local_practice_*`) with ghost overlay, kill-to-real respawn, and external movement alerts
- Auto team lock with configurable delay (`wnkl_auto_team_lock`)
- Auto weapon switch bind (`+wnkl_auto_switch_weapon`, two-weapon cycle)
- Auto lag message (`wnkl_auto_lag_message`, triggered by ping or frame time threshold)
- Auto vote "no" when far on a map
- Auto name change near finish
- Auto reply when minimized or to muted players
- Bind wheel with configurable open animation
- Show player hit boxes (predicted / unpredicted), weapon recharge bars (`cl_show_recharge_bars`), and speedrun splits (`cl_show_splits`)

### 👤 Profiles & Nametags
- Quick-switch player profiles (skin, name, clan, flag, colors, emote)
- Falconia nametags with extended player info
- Player ignore list (persisted across sessions)

### 🎬 Streamer Mode
- Hides sensitive UI elements based on a configurable flag bitmask
- Word blocklist for obscuring player names and chat
- Separate streamer settings tab

### 🌐 Misc
- In-game HUD Music Player (`wnkl_music_player`) with spectrum visualizer and synchronized lyrics
- Custom Discord RPC
- Background draw tool (freehand strokes, auto save/load)
- Custom communities support (configurable JSON URL)
- Anti-quit confirmation popup (`wnkl_anti_quit`)
- Server browser auto-refresh with configurable interval (`wnkl_server_browser_auto_refresh`)
- Filter server browser to show only servers with Falconia users online (`wnkl_br_filter_wnkl`)
- Custom font face selection
- UI scale (50–100%, `wnkl_ui_scale`)
- First-run setup wizard

---

## Supported Platforms

|Platform ||
|-|-|
|Windows|✅|
|Linux|✅|
|macOS|✅|

## Links

- **Website** — [teeworlds.xyz/client](https://teeworlds.xyz/client)
- **Texture Library** — [teeworlds.xyz/data](https://teeworlds.xyz/data)
- **Discord** — [teeworlds.xyz/discord](https://teeworlds.xyz/discord)
---
- **TClient** — [tclient.app](https://tclient.app)
- **RushieClient** — [rushie-client.ru](https://rushie-client.ru)