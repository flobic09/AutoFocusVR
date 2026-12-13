# Bugs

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