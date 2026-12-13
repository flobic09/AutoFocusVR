# Plans

## 2026-12-13 - Settings menu & configurable poll interval (0.2.0.0)

**Objective**: Add SKSE Menu Framework settings UI, make poll interval configurable, add skip-reason logging.

### Steps
1. Add `skse-mcp` dependency to vcpkg.json ✓
2. Add SKSE_MCP_INCLUDE_DIRS to CMakeLists.txt ✓
3. Settings: add `checkIntervalMs` (default 500ms, clamp 50-60000), `kSettingsPath` constant, mutable `GetConfig()`, no-arg `Save()` ✓
4. WindowFocusManager: configurable poll interval (50ms slices), atomic timestamp/delay, skip logging once per episode at info level ✓
5. UI: `UI.h`/`UI.cpp` with `UI::Register()` at kDataLoaded, section "AutoFocus VR", item "Settings", live-bound controls for all 8 settings, debounced auto-save, status lines ✓
6. Version bump to 0.2.0.0 in CMakeLists.txt + vcpkg.json ✓
7. Docs: CHANGELOG.md Unreleased, README.md (menu key, dependency), tests.md (menu scenarios), bugs.md (BUG-001 freeze, BUG-002 missing skip logs) ✓
8. Build relwithdebuginfo, deploy, VR smoke test → merge to main

### Verification
- See tests.md for updated smoke test matrix (menu open/close, interval change live, save persists, skip log markers)

## 2026-12-13 - Initial implementation (0.1.0.0)

**Objective**: Implement the core refocus behavior for Skyrim VR.

### Steps
1. Scaffold from SKSE_template_QY ✓
2. Settings (INI) with SimpleIni ✓
3. WindowFocusManager: worker thread, SKSE task tick, skip logic ✓
4. Plugin entry: VR guard, kDataLoaded init, handle refresh on load ✓
5. CMake/vcpkg trim to spdlog + simpleini ✓
6. Docs: README, CHANGELOG, config.example ✓
7. Build debug + relwithdebuginfo
8. VR smoke test (see tests.md)
9. Version bump if behavior change needed, merge to main

### Verification
- See tests.md for smoke test matrix