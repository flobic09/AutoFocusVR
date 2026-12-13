# Changelog

All notable changes to this project will be documented in this format.

## [Unreleased]

### Added
- Settings menu via SKSE Menu Framework (requires "SKSE Menu Framework" mod)
- Configurable check interval (CheckIntervalMs, default 3000ms, range 100-30000)
- Auto-save on setting change (debounced for sliders, immediate for checkboxes)
- Skip reason logging at info level (once per episode): "console open", "tween menu open", "game paused", "window minimized"
- Robust 3-step refocus chain: SetForegroundWindow → SwitchToThisWindow → ALT+SetForegroundWindow
- Exponential backoff on refocus failure (2x, 4x, 8x... capped at 30s)
- Config clamping with warnings for out-of-range values
- DebugLog setting now applies at startup (not just runtime)

### Changed
- Worker poll interval default changed from 500ms to 3000ms (stable baseline)
- CheckIntervalMs range narrowed to [100, 30000] (was [50, 60000])
- Last-foreground timestamp and refocus delay now atomic (fixes latent data race)

### Fixed
- Missing skip logs (previously only debug-level, now info-level once per episode)
- Build warnings (C4505 SetupLog)
- Refocus failing against foreground lock (MO2, Mixed Reality Portal, other apps)
- Config regression: stale INI defaulting CheckIntervalMs to 500ms
- DebugLog ignored at startup (was compile-time only)

## [0.1.0.0] - 2026-12-13

### Added
- Scaffold from SKSE_template_QY
- Project structure, build presets, logging