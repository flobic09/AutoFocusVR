# Plans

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