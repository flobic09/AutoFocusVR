# Bugs

## BUG-003 - Refocus fails against Windows foreground lock (v0.2.0.1)
**Severity**: Critical
**Status**: Fixed (v0.2.0.1)
**Observed Version**: 0.2.0.0
**Symptoms**: Refocus attempts every ~500 ms fail against MO2, Mixed Reality Portal, Notepad++, and other foreground windows. Log shows `SetForegroundWindow failed` + `Refocus failed (both methods)` repeatedly. After 5 failures, 10s backoff kicks in but next cycle repeats.
**Evidence**: `AutoFocusVR.log` 16:33–16:36 shows 30+ consecutive failures across multiple foreground owners (PIDs 22916, 16580, 32312, 28536). All `SetForegroundWindow` and `AttachThreadInput` attempts fail.
**Root Cause**: Multiple compounding issues:
1. **Config regression**: `CheckIntervalMs` defaulted to 500 ms in INI, `Settings::Load` fallback, atomic default, and UI help text — overriding the 3000 ms that was working in v0.1.0.0 (`9355395`).
2. **Foreground lock**: Windows denies `SetForegroundWindow` from non-foreground process after user clicks another window (ForegroundLockTimeout = 200 s). The old 2-step chain (`SetForegroundWindow` → `AttachThreadInput`) was insufficient.
3. **No Win32 diagnostics**: `GetLastError()` not logged, so failure reason unknown.
4. **Backoff too late**: Only after 5 consecutive failures.
5. **DebugLog ignored at startup**: Log level was compile-time only.
**Fix**: 
- Restored `CheckIntervalMs` default to 3000 ms everywhere (INI, fallback, atomic, UI).
- Replaced `RefocusWindow()` with 3-step chain: `SetForegroundWindow` → `SwitchToThisWindow(wnd, TRUE)` → simulated ALT tap (`keybd_event VK_MENU`) + `SetForegroundWindow`.
- Added `GetLastError()` logging on each step.
- Exponential backoff from first failure (interval ×2, ×4, ×8... capped at 30s).
- Applied `config.debugLog` at plugin load in `SKSEPluginLoad`.
- Added config clamping with warnings for out-of-range values.
**Verification**: 
- Build passes `relwithdebuginfo` (0.2.0.1)
- TC-01..TC-07 from tests.md pass (refocus works against MO2/desktop/Notepad++; skip logs at info level for console/paused/tween/minimized)
- No freezes (BUG-001 regression check)
- Version 0.2.0.1 in DLL, meta.ini, CMakeLists.txt, vcpkg.json

## BUG-001 - Worker thread blocks SKSE task queue (freeze)
**Severity**: Critical
**Status**: Fixed (v0.2.0.0)
**Observed Version**: 0.1.0.0
**Symptoms**: Game freezes for 10+ seconds after a few refocus cycles. DumpDiver reports "The game waits for work that never finishes" — main thread stuck in `NtUserSetWindowPos` → `BringWindowToTop` called from SKSE task.
**Evidence**: `DumpDiver_Skyrim_20261213_021315_Freeze.txt`, `DumpDiver_Skyrim_20261213_024940_Freeze.txt` — both show `AutoFocusVR.dll` task running `BringWindowToTop` for 10.3s/10.4s, blocking SKSE task queue.
**Root Cause**: `RefocusWindow()` called `BringWindowToTop` which can hang indefinitely when the foreground window's thread isn't responding. Running on SKSE task queue blocked all other tasks.
**Fix**: Moved refocus logic off SKSE task queue to worker thread; removed `BringWindowToTop` entirely; only `SetForegroundWindow` + `AttachThreadInput` fallback.
**Verification**: No freezes in subsequent test runs; DumpDiver shows no new freeze reports.

## BUG-002 - Missing skip-reason logs at info level
**Severity**: Minor
**Status**: Fixed (v0.2.0.0)
**Observed Version**: 0.1.0.0
**Symptoms**: When refocus is skipped (console open, tween menu, game paused, minimized), no log entry appears at info level — only debug (which is off by default). Hard to verify skip logic is working.
**Evidence**: Test run logs show successful refocus entries but no skip entries when console/menu opened.
**Root Cause**: Skip conditions checked in `RefocusIfNeeded()` but only logged at `logger::debug`.
**Fix**: Added `m_skipLoggedThisEpisode` atomic flag; log at `logger::info` once per skip episode with specific reason (`console open`, `tween menu open`, `game paused`, `window minimized`); reset flag when refocus becomes possible again. Per-tick repeats at `debug` level.
**Verification**: Test scenarios 2-7 in tests.md produce `Refocus skipped: <reason>` at info level.