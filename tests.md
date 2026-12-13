# Test Plan

## VR Smoke Test (relwithdebuginfo build)

**Preconditions**
- Skyrim VR + SKSEVR installed
- AutoFocusVR.dll deployed to `SKSE/Plugins/`
- *Skyrim VR Refocused* (Nexus 32737) **disabled/uninstalled**
- Launch game, reach main menu or in-game

**Test Matrix**

| # | Scenario | Expected | Log Marker |
|---|----------|----------|------------|
| 1 | In-game, alt-tab to desktop, wait 1s | Game refocuses to foreground | `Refocused via SetForegroundWindow` or `Refocused via AttachThreadInput` |
| 2 | Open console (`~`), alt-tab, wait >1s | **No** refocus | `Skip refocus - console open` (debug) or `Skip refocus - game paused` |
| 3 | Tween menu (loading screen/fade), alt-tab | **No** refocus | `Skip refocus - tween menu open` or `Skip refocus - game paused` |
| 4 | Dialogue with NPC, alt-tab | **No** refocus | `Skip refocus - game paused` |
| 5 | Container/book/map open, alt-tab | **No** refocus | `Skip refocus - game paused` |
| 6 | Main menu, alt-tab | **No** refocus | `Skip refocus - game paused` |
| 7 | Minimized Skyrim VR window, wait >1s (RefocusMinimized=false) | **No** refocus | `Skip refocus - window minimized` |
| 8 | Close menu after scenario 2-6, alt-tab | Refocuses after delay | `Refocused...` |
| 9 | Toggle `Enabled=false` in INI, reload (kDataLoaded not needed, just toggle), alt-tab | **No** refocus ever | No refocus logs |
| 10 | Rapid alt-tab back and forth | No oscillation/flicker | Single refocus log per loss, not per frame |

**Pass Criteria**
- All 10 scenarios behave as expected
- No focus fight (window doesn't flash foreground/background repeatedly)
- `AutoFocusVR.log` shows clean state transitions, no error spam
- `sksevr.log` shows plugin loaded without errors

**Artifacts to Capture**
- `AutoFocusVR.log` (full run)
- `sksevr.log` (plugin load section)
- Video or description of any failure