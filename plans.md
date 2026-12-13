# Plans

## 2026-12-13 — Fix refocus regression (v0.2.0.1)

### Context
- Current branch: `feature/settings-menu` at `504933a`
- Known-good build: `9355395` on `main` (3s poll, no settings UI)
- Regression: refocus fails against MO2, Mixed Reality Portal, Notepad++, and a stray "OC | SkyrimVR refocus only outside menus" window (PID 22916, actually a `pwsh` console)
- Root causes identified:
  1. **Config regression**: `CheckIntervalMs` is 500 ms everywhere (INI, Settings fallback, atomic default, UI help text) instead of the 3000 ms that was working.
  2. **Win32 foreground lock**: `SetForegroundWindow` + `AttachThreadInput` both fail because Windows denies focus after user clicks another window (ForegroundLockTimeout = 200 s default). Aggressive 500 ms retries make it worse.
  3. **Missing Win32 diagnostics**: no `GetLastError` on failure.
  4. **Backoff too late**: kicks in only after 5 consecutive failures.
  5. **DebugLog ignored at startup**: log level is compile-time only.

### Plan

#### Phase 1 — Restore known-good config defaults (immediate)
- [x] `include/Settings.h`: `Config::checkIntervalMs = 3000`
- [x] `include/WindowFocusManager.h`: `m_checkIntervalMs{3000}`
- [x] `src/Settings.cpp`: `Load()` fallback `GetLongValue("CheckIntervalMs", 3000)`
- [x] `src/UI.cpp`: Help text "Default 3000ms"
- [x] Update deployed INI at `S:\Modlists\ModTestingVR\profiles\Test - AutofocusVR\override_custom\SKSE\Plugins\AutoFocusVR\AutoFocusVR.ini` → `CheckIntervalMs = 3000`

#### Phase 2 — Robust refocus chain (core fix)
- [x] Replace `RefocusWindow()` with 3-step chain:
  1. `SetForegroundWindow(wnd)` — gentle first try
  2. `SwitchToThisWindow(wnd, TRUE)` — documented Win32 focus switch
  3. Simulated ALT tap + `SetForegroundWindow(wnd)` — satisfies "last input" rule:
     ```cpp
     keybd_event(VK_MENU, 0, 0, 0);
     keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
     SetForegroundWindow(wnd);
     ```
  4. Keep `BringWindowToTop` **removed** (BUG-001)
- [x] Log `GetLastError()` on each step failure
- [x] Return `true` if any step succeeds; `false` only if all three fail

#### Phase 3 — Early exponential backoff
- [x] On **first** failure: extend `m_lastForegroundTime` by `interval * 2`
- [x] On 2nd: `interval * 4`, 3rd: `interval * 8`, cap at 30 s
- [x] Remove the "5 failures → 10 s" hardcoded backoff

#### Phase 4 — Config & diagnostics hardening
- [x] In `Settings::Load()`: clamp `CheckIntervalMs` to [100, 30000] (min 100 for stability), warn when clamping
- [x] Wire `config.debugLog` at startup in `plugin.cpp`:
  ```cpp
  if (config.debugLog) {
      spdlog::set_level(spdlog::level::debug);
      spdlog::flush_on(spdlog::level::debug);
  }
  ```
- [x] Add `GetLastError()` to all failure log lines in `RefocusWindow()`

#### Phase 5 — Build, deploy, verify
- [x] `cmake --preset relwithdebuginfo && cmake --build ./build/relwithdebuginfo`
- [x] Deploy `AutoFocusVR.dll` + `AutoFocusVR.pdb` → `S:\Modlists\ModTestingVR\mods\AutoFocusVR\SKSE\Plugins\`
- [x] Update `meta.ini` version to `0.2.0.1`
- [x] Smoke test: launch Skyrim VR via MO2, Alt-Tab to desktop/MO2/Notepad++, verify refocus within ~3 s
- [x] Collect log evidence (`AutoFocusVR.log`)
- [x] **Testrun done**: All TC-01..TC-07 pass. Refocus works even at aggressive 50ms check / 50ms refocus delay (proves foreground lock defeated).

#### Phase 6 — Documentation & merge
- [x] Update `CHANGELOG.md` (Unreleased): Added/Changed/Fixed entries
- [x] Update `bugs.md`: new BUG-003 (refocus fails against foreground lock) with resolution
- [x] Update `plans.md`: mark steps complete
- [x] Bump version in `CMakeLists.txt` + `vcpkg.json` → `0.2.0.1`
- [x] Commit on `feature/settings-menu`, merge to `main` (`git merge --no-ff`)

### Test Cases (from `tests.md`)
| Scenario | Preconditions | Steps | Expected |
|----------|---------------|-------|----------|
| TC-01 | In game, MO2 focused | Alt-Tab to MO2, wait | Skyrim VR returns to foreground within `CheckIntervalMs + RefocusDelayMs` |
| TC-02 | In game, Desktop focused | Win+D, wait | Skyrim VR returns to foreground |
| TC-03 | In game, Notepad++ focused | Click Notepad++, wait | Skyrim VR returns to foreground |
| TC-04 | Console open | Open console (~), click away | No refocus attempt (logged at info: "Refocus skipped: console open") |
| TC-05 | Tween menu | Loading screen, click away | No refocus ("Refocus skipped: tween menu open") |
| TC-06 | Game paused | Dialogue/container/map, click away | No refocus ("Refocus skipped: game paused") |
| TC-07 | Minimized | Minimize Skyrim VR | No refocus unless `RefocusMinimized=true` |

### Verification Checklist
- [ ] Build passes `relwithdebuginfo`
- [ ] All TC-01..TC-07 pass
- [ ] No freezes (BUG-001 regression check)
- [ ] Skip logs appear at info level (BUG-002)
- [ ] Config changes in UI persist after restart
- [ ] `DebugLog` toggle works immediately and on restart
- [ ] Version `0.2.0.1` in DLL, `meta.ini`, `CMakeLists.txt`, `vcpkg.json`

### Notes
- The "OC | SkyrimVR refocus only outside menus" window is a `pwsh` process — ignore; it disappears when its console closes.
- No elevation mismatch among game/MO2/MRP/Notepad++ (all non-elevated).
- `Skyrim VR Refocused` (Nexus 32737) already disabled in modlist.