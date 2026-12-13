# **AGENTS.md**
_Instructions for agents working in this repository. Optimized for modular SKSE64 mod development and cross-project reuse._

## **Project**
AutoFocus VR — SKSEVR plugin that keeps the Skyrim VR window focused when not in paused menus. Built with CommonLibSSE, CMake, vcpkg. Version in `CMakeLists.txt` and `vcpkg.json` (`major.minor.fix.build`).

## **Versioning**
- Format: **major.minor.fix.build** (matches CMake project version)
- Behaviour-changing changes → bump version in both `CMakeLists.txt` and `vcpkg.json` (keep in sync)
- Increment `.build` once per change set (or before deploying a new binary). No double-bumps.
- Build-only/deployment-only changes that produce a new binary also require a build-number bump.
- **Release rule**: before creating a release archive, ensure version is finalized and `CHANGELOG.md` is updated.

## **Plans**
- Write implementation plans to `plans.md` at repo root before starting work
- Newest plan at top, retain history below
- Update as work progresses: mark steps complete, record blockers/decisions
- Commit `plans.md` with the task it describes
- In plan mode, discuss in chat unless user explicitly asks for a plan file

## **Bugs**
- Track every defect in `bugs.md` at repo root
- Use `BUG-###` with severity, status, observed version, symptoms, evidence, root cause, verification
- Reproducible: include `Test Case` (preconditions, steps, expected, log markers)
- Not reproducible: `Test Case: N/A - unable to reproduce deterministically` + missing instrumentation
- Newest bug at top, update status as work progresses
- Reference BUG ID in commits and plan entries

## **CHANGELOG.md**
- Exactly one `## [Unreleased]` at top
- On release: add `## [x.y.z.w] - YYYY-MM-DD` below Unreleased, move entries there
- Groups: `### Added`, `### Changed`, `### Fixed`, `### Removed`, `### Deprecated`
- User-visible changes only

## **README.md**
- Short: install + usage
- Update on install steps, supported versions, settings changes
- Avoid internal design details
- Include "Quick Build" section with default local build command

## **Build Instructions**
Use CMake presets from `CMakePresets.json`:

```bash
# Debug (development/iteration)
cmake --preset debug && cmake --build ./build/debug

# RelWithDebInfo (optimized + symbols, recommended for testing)
cmake --preset relwithdebuginfo && cmake --build ./build/relwithdebuginfo

# Release (shipping)
cmake --preset release && cmake --build ./build/release
```

Output in `./build/<preset>/`.

### Build Notes
- `relwithdebuginfo` = optimized with debug info (`/DEBUG /OPT:REF /INCREMENTAL:NO`)
- `release` = shipping config; strip/separate PDBs only for distribution
- `vcpkg --recurse` only for new third-party deps; keep minimal
- CommonLibSSE pinned to SKSE runtime version; pin in `vcpkg.json`

## **Testing**
- See `tests.md` for test plan, manual scenarios, required logs/artifacts
- Run relevant checks before marking verified; confirm build succeeds for target preset
- After successful test run ("testrun done"), follow **Test Run Completion**
- Capture log evidence from paths in **Logs** / `config.local.md`

## **Test Run Completion** ("testrun done")
1. **Collect evidence**: pass/fail, build/preset, version, log excerpts/paths
2. **Update tracking**: record in `plans.md`/`bugs.md` (Test Case result, BUG-### refs)
3. **Update docs**: if behavior changed, update `CHANGELOG.md` (Unreleased) and `README.md`
4. **Versioning check**: if new behaviour-changing binary validated, ensure `CMakeLists.txt` + `vcpkg.json` bumped/synced (once per change set)
5. **Commit scoped changes**: `git status` first; stage only task-related files; never unrelated changes; reference BUG/plan in commit message
6. **Next step**: if failed, root-cause notes on same `fix/`/`feature/` branch; if passed, merge/release flow per Branch Lifecycle

## **Coding Style**
- **C++**: Follow existing style. `clang-format -i` before committing (`.clang-format` at root)
- **CMake**: Modern (target-based, no globals). Lowercase functions, uppercase variables
- **Naming**:
  - Classes/structs: `PascalCase` (e.g., `WindowFocusManager`)
  - Functions/methods: `camelCase` (e.g., `getGameHwnd()`)
  - Member variables: `m_pascalCase` (e.g., `m_GameHwnd`)
  - Constants: `kPascalCase` (e.g., `kDefaultDelayMs`)
  - Namespaces: `snake_case` (e.g., `autofocus_vr`)
- **Headers**: `#pragma once`. Forward declare where possible
- **Error handling**: `REL::Relocation`/`REL::ID` for SKSE addresses. Check returns; log failures with context
- **Logging**: `logger::info`/`error`/`debug`. Include file:line in debug builds
- **Dependencies**: Prefer stdlib over custom utils. Minimize third-party includes in headers

## **LLM / AI Agent Integration (OpenCode)**
- **Session context**: Keep `AGENTS.md` and `plans.md` in context
- **Task workflow**:
  1. Read `plans.md` for current plan
  2. Create/update plan entry before implementation
  3. Implement on dedicated branch (`feature/` or `fix/`)
  4. Run build + tests
  5. Update `CHANGELOG.md` (Unreleased) + version bump
  6. Commit with BUG/PLAN references
- **Prompt discipline**:
  - Ask for clarification before assuming (`question` tool)
  - Prefer parallel tool calls for independent ops
  - Use dedicated tools (`read`/`edit`/`glob`/`grep`) over shell
  - `grep`/`glob` before `read` for exploration
  - Never commit unrelated files — check `git status` first
- **Subagents**: `explore` for codebase questions; `general` for multi-step. No file mods in plan mode.
- **Skills**: Load via `skill` tool (e.g., `microsoft-foundry` for Azure AI)
- **Automation**: `automation` tool for recurring checks (build health, version drift, log analysis)

## **Plan Mode Directive**
**In Plan Mode: do NOT modify any repository files.** Plan mode = analysis/discussion/planning only. All file modifications (write, edit, shell commands that change files) wait for implementation agent switch. This includes:
- No `write`, `edit`, file-modifying `shell`
- No creating/updating `plans.md`, `bugs.md`, `CHANGELOG.md`, docs (except plan file if user explicitly asks, in OpenCode plan directory only)
- No version bumps, commits, deployments
- No asking subagents to modify files
- Read-only ops allowed: `read`, `grep`, `glob`, `search`, `question`

## **Scripting Preference**
Prefer **PowerShell 5.1** or **PowerShell Core**. Use `python.exe` (3.x) only when PowerShell insufficient (complex regex, structured data, binary manipulation). Applies to CI/automation too.

## **Logs**
- Core plugin: `<game-dir>\My Games\Skyrim VR\SKSE\AutoFocusVR.log` (via `SKSE::log`)
- SKSE loader: `<game-dir>\My Games\Skyrim VR\SKSE\sksevr.log`
- Portable: relative paths preferred; absolute documented in `config.local.md`

## **Project-Specific Configuration**
Environment paths in `config.local.md` (gitignored). Copy `config.local.example.md` → `config.local.md` and adapt. Do not commit `config.local.md`.

Required keys:
- `mod_dir` — MO2 mod directory for deployment
- `skse_log_dir` — SKSE log folder (game directory)
- `game_dir` — Skyrim VR install directory

## **Agent Rules**
- Bump versions in `CMakeLists.txt` + `vcpkg.json` for behaviour changes (keep in sync)
- Update `CHANGELOG.md` + `README.md` as needed
- Keep docs accurate and user-focused
- After successful test run ("testrun done"), follow **Test Run Completion**. Review `git status`; stage only task-related files; leave unrelated changes alone.
- Don't revert unrelated local changes unless user explicitly asks.
- Deploy directly to MO2 mod directory during development; no release archives for iteration.
- Build release archives only when feature complete and ready for release.

## **Deployment**
After successful build, deploy (adapt per `config.local.md`):
- `AutoFocusVR.dll` + `AutoFocusVR.pdb` → `<mod-dir>\SKSE\Plugins\`
- Update `<mod-dir>\meta.ini` `[General] version=` to deployed DLL's compiled version (read `build/<preset>/__AutoFocusVRPlugin.cpp` `REL::Version`). Create `meta.ini` if missing.
- Config file `AutoFocusVR.ini` is generated by plugin on first run at `Data/SKSE/Plugins/AutoFocusVR/AutoFocusVR.ini`.

## **Definition of Done**
- [ ] Relevant build preset passes (`debug`/`relwithdebuginfo`/`release`)
- [ ] Relevant tests/checks from `tests.md` completed (or N/A documented)
- [ ] Versions synced in `CMakeLists.txt` + `vcpkg.json` when behaviour/binary changed
- [ ] `CHANGELOG.md` updated (Unreleased) for user-visible changes
- [ ] Docs updated (`README.md` / `plans.md` / `bugs.md`) as needed
- [ ] Only task-related files staged/committed; unrelated local changes untouched

# Branches
Use `feature/<short-kebab-case-name>` for features, `fix/<short-kebab-case-name>` for bug fixes. Explicit prefixes required; no `codex/` unless user requests.

Before creating branch/worktree, inspect existing branches and reuse matching fix/feature branch. Verify actual branch name after creation. Preserve unrelated work.

## **Branch Lifecycle**
- Start every bug fix on `fix/...`, feature on `feature/...`; never on `main`.
- Inspect existing branches before creating; reuse matching branch when it exists.
- Work on dedicated branch until verification succeeds. Commit with BUG identifiers when applicable.
- No merge of partial work, failed experiments, unverified behaviour.
- After verified, merge task branch into `main`.
- Prefer `git merge --no-ff` for multi-commit merges or explicit release boundary; fast-forward only when `main` hasn't diverged.
- `git status` + `git diff --check` before merge. Stage only task-related files; resolve unrelated work first.
- After merge, return to `main`; run `git status --short`, `git log -1`, `git rev-parse --abbrev-ref HEAD` to verify.
- Keep source branch after merge unless user asks for deletion.
- If build/test fails after merge, fix on new `fix/...` branch, not directly on `main`.

## **Release / Archive**
- Commit scoped changes before release archives.
- Record source commit + artifact hashes in untracked local release note (path chosen by maintainer; no secrets/local-only paths unless intended).
- Ensure `CHANGELOG.md` and versions finalized before packaging.