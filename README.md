# AutoFocus VR

An SKSEVR plugin that keeps the Skyrim VR window focused (foreground) when not in menus that require keyboard/mouse input on the desktop.

## Why?

Several VR mods (VRIK gestures, voice command mods, etc.) simulate keyboard input which goes to whatever window is in the foreground. In VR, the Skyrim VR window can easily lose focus to other desktop apps (Discord, OVR Toolkit, browser, etc.), breaking these mods.

Unlike the original *Skyrim VR Refocused* (Nexus 32737), this plugin:
- Gets the game window handle directly from the engine (no fragile `FindWindow("Skyrim VR")` by title)
- Runs the focus check on the game thread via SKSE's task interface (safe UI/menu queries)
- Respects paused state and specific menus — won't fight you when the console, tween menu, or any pause menu is open
- Configurable delay, poll interval, and behavior via INI or in-game settings menu

## Installation

1. Install with a mod manager (Mod Organizer 2 recommended).
2. Place `AutoFocusVR.dll` and `AutoFocusVR.pdb` in `SKSE/Plugins/`.
3. **Optional but recommended**: Install *SKSE Menu Framework* (Nexus/Mod Organizer) for the in-game settings menu.
4. The config file `AutoFocusVR.ini` will be created automatically at `Data/SKSE/Plugins/AutoFocusVR/AutoFocusVR.ini` on first run.
5. **Important**: If you have *Skyrim VR Refocused* (Nexus 32737) installed, **disable or uninstall it** — two plugins fighting over foreground will cause focus oscillation.

## Configuration

`Data/SKSE/Plugins/AutoFocusVR/AutoFocusVR.ini`:

```ini
[General]
Enabled=true                    ; Master toggle
RefocusDelayMs=500              ; Milliseconds unfocused before refocusing (min 50, max 60000)
CheckIntervalMs=3000            ; How often to check for focus loss (min 100, max 30000)
SkipWhenPaused=true             ; Skip refocus while game is paused (console, menus, dialogue, etc.)
SkipInConsole=true              ; Skip while console is open
SkipInTweenMenu=true            ; Skip while tween menu (loading/fade) is open
RefocusMinimized=false          ; Don't restore minimized window
DebugLog=false                  ; Verbose debug logging
```

- `SkipWhenPaused=true` covers console, tween menu, dialogue, containers, books, map, main menu, loading screens — any menu that increments `numPausesGame`.
- `SkipInConsole`/`SkipInTweenMenu` are redundant with `SkipWhenPaused` but kept for explicit control.
- `CheckIntervalMs` controls how frequently the plugin checks for focus loss. Lower = faster refocus, higher = more stable. Default 3000ms.

## In-Game Settings Menu

If *SKSE Menu Framework* is installed, open the MCM/settings menu and navigate to **AutoFocus VR → Settings**. All INI options are available as live controls (checkboxes, sliders, inputs). Changes apply immediately; a **Save Settings** button persists them to the INI. A **Reload Settings** button re-reads the INI.

## Building

Requires:
- Visual Studio 2022 + CMake + vcpkg
- `COMMONLIB_SSE_FOLDER` environment variable pointing to a CommonLibSSE-NG build (with `ENABLE_SKYRIM_VR=ON`)

```bash
# Debug
cmake --preset debug
cmake --build ./build/debug

# RelWithDebInfo (recommended for testing)
cmake --preset relwithdebuginfo
cmake --build ./build/relwithdebuginfo

# Release
cmake --preset release
cmake --build ./build/release
```

Output: `build/<preset>/AutoFocusVR.dll` + `AutoFocusVR.pdb`

## Logs

Plugin log: `<Skyrim VR>\My Games\Skyrim VR\SKSE\AutoFocusVR.log` (or MO2 equivalent)

## License

GPL-3.0-or-later — see [LICENSE](LICENSE) for full text.

This project statically links CommonLibSSE-NG (GPL-3.0-or-later with Modding/Linking Exceptions). The exceptions cover linking against Skyrim, SKSE, and GPU SDKs — they do **not** cover plugin code. Therefore, AutoFocus VR is licensed under GPL-3.0-or-later.

[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](https://www.gnu.org/licenses/gpl-3.0.html)