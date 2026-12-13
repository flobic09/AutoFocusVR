# Test Plan

## VR Smoke Test (relwithdebuginfo build)

**Preconditions**
- Skyrim VR + SKSEVR installed
- AutoFocusVR.dll deployed to `SKSE/Plugins/`
- *Skyrim VR Refocused* (Nexus 32737) **disabled/uninstalled**
- Launch game, reach main menu or in-game
- Optional: *SKSE Menu Framework* installed for menu tests

**Test Matrix**

| # | Scenario | Expected | Log Marker |
|---|----------|----------|------------|
| 1 | In-game, alt-tab to desktop, wait >1s | Game refocuses to foreground | `Refocused via SetForegroundWindow` or `Refocused via AttachThreadInput` |
| 2 | Open console (`~`), alt-tab, wait >1s | **No** refocus | `Refocus skipped: console open` |
| 3 | Tween menu (loading screen/fade), alt-tab | **No** refocus | `Refocus skipped: tween menu open` |
| 4 | Dialogue with NPC, alt-tab | **No** refocus | `Refocus skipped: game paused` |
| 5 | Container/book/map open, alt-tab | **No** refocus | `Refocus skipped: game paused` |
| 6 | Main menu, alt-tab | **No** refocus | `Refocus skipped: game paused` |
| 7 | Minimized Skyrim VR window, wait >1s (RefocusMinimized=false) | **No** refocus | `Refocus skipped: window minimized` |
| 8 | Close menu after scenario 2-6, alt-tab | Refocuses after delay | `Refocused...` |
| 9 | Toggle `Enabled=false` in INI, alt-tab | **No** refocus ever | No refocus logs |
| 10 | Rapid alt-tab back and forth | No oscillation/flicker | Single refocus log per loss, not per frame |
| 11 | Open MCM → AutoFocus VR → Settings, toggle `Enabled` off/on | Immediate effect, no reload needed | `Settings::Save` on Save button, log shows new values |
| 12 | In menu, change `CheckIntervalMs` to 2000, alt-tab | Refocus latency ~2s max | Log shows `CheckIntervalMs=2000` on save |
| 13 | In menu, change `RefocusDelayMs` to 1000, alt-tab | Refocus triggers after ~1s unfocused | Log shows `RefocusDelayMs=1000` on save |
| 14 | Toggle `DebugLog=true` in menu, close menu | Debug-level logs appear immediately | `Settings::Load` shows `DebugLog=true`, per-tick skip logs at debug |
| 15 | Save Settings in menu, restart game | Settings persist | INI file has saved values, log shows `Settings::Load` with same values |

**Pass Criteria**
- All 15 scenarios behave as expected
- No focus fight (window doesn't flash foreground/background repeatedly)
- `AutoFocusVR.log` shows clean state transitions, no error spam
- Skip reasons logged at INFO level once per episode (console/tween/paused/minimized)
- `sksevr.log` shows plugin loaded without errors

**Artifacts to Capture**
- `AutoFocusVR.log` (full run)
- `sksevr.log` (plugin load section)
- Video or description of any failure