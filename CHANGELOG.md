# Changelog

All notable changes to this project will be documented in this format.

## [Unreleased]

### Added
- Settings menu via SKSE Menu Framework (requires "SKSE Menu Framework" mod)
- Configurable check interval (CheckIntervalMs, default 500ms, range 50-60000)
- Auto-save on setting change (debounced for sliders, immediate for checkboxes)
- Skip reason logging at info level (once per episode): "console open", "tween menu open", "game paused", "window minimized"

### Changed
- Worker poll interval now configurable (was hardcoded 3s, now default 500ms)
- Last-foreground timestamp and refocus delay now atomic (fixes latent data race)

### Fixed
- Missing skip logs (previously only debug-level, now info-level once per episode)
- Build warnings (C4505 SetupLog)

## [0.1.0.0] - 2026-12-13

### Added
- Scaffold from SKSE_template_QY
- Project structure, build presets, logging