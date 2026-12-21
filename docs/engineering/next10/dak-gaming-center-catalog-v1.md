# DAK Gaming Center — NEXT-10 forecast

**Task:** unify the native Mora gaming surface, catalogue every game project found in DAK history, and expose truthful project/PR navigation without pretending unfinished titles are playable.  
**Base:** `main` at `c4151c61760093f71040a6702823329ec35997dc`.  
**Working branch:** `feat/dak-gaming-center-library-v1`.  
**Delivery:** [PR #680](https://github.com/Ivan-VHS/DAK/pull/680).

## Known / Inferred / Unknown

- **Known:** Mora now routes Illidia and Mora Boost to one native Gaming Center. Illidia selects Games; Mora Boost selects Performance.
- **Known:** `catalogs/games.v1.json` contains Potreby, Pendulum Latch DX, Phase Shift DX, Pulse Vault DX, Ponble and ORBITAL BREACH. All entries are non-launchable in v1.
- **Known:** Potreby's product roster is Ivan and Mora. Draft expansion content in PR #659 is not treated as an approved roster change.
- **Known:** Arcade1B DX is a shared runtime for three games, not a fourth title; DAK Game Engine and Reaper Game Forge/Game Tuner are tooling/runtime work, not released game titles.
- **Known:** the Arcade DX titles and Ponble integration remain proposals on unmerged branches. ORBITAL BREACH has no source/build files in the current DAK tree.
- **Known:** the C11 catalogue contract test passed locally under strict compiler warnings, including malformed IDs, unknown status, fake launchability and null inputs.
- **Unknown:** Qt6 development packages are absent from the editing environment, so the Qt target has not been built locally. The PR's 88 GitHub check-runs were still queued at the latest observation; no CI pass/fail conclusion is available yet.
- **Inferred:** all current DAK game-related workstreams are represented; Reaper's game-forge, launch and tuning modules are development/host policy tools, not standalone games.

## Rolling horizon

| # | Stage / outcome | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Mora routes, app registry, game branches/PRs, contracts, tests and repository rules | Existing routes, game sources, PR states and constraints recorded | Unmerged work remains distinct from approved content | High | Verified |
| 2 | Create versioned inventory with explicit maturity states | Six unique game records; strict JSON Schema; all launchable flags false; manual schema/inventory validation reported zero errors | Keep runtime/tooling projects out of game list | High | Verified |
| 3 | Add C11 guard for IDs, maturity states and launch claims | Strict C11 compile/test passes, including null and hostile inputs | Keep contract small and side-effect-free | High | Verified |
| 4 | Add bounded QtCore C++ catalogue loader | Loader and native regression source added; enforces file/entry bounds, unique IDs, HTTPS GitHub URLs and non-launchable contract | Requires Qt6 CI build for actual compile evidence | High | Implemented; CI pending |
| 5 | Replace profile-only centre with library and performance tabs | Native Mora dialog shows six cards, search, status and source links; preferences retained | UI smoke test still required | High | Implemented; CI pending |
| 6 | Route Illidia and Mora Boost into same native window | Registry and application-catalogue regression assert both route IDs use gaming-center | Preserve all unrelated app actions | High | Implemented; CI pending |
| 7 | Add schema, native and source-contract regression coverage | Python schema/inventory tests plus C and C++ tests wired into build | Python and C++ CI still pending | High | Implemented; CI pending |
| 8 | Verify target accessibility and native smoke tests | Offscreen desktop smoke and Windows Qt/DPI checks complete | Local Qt6 toolchain is unavailable | Medium | Blocked on CI |
| 9 | Run PR workflows and repair any confirmed regressions | GitHub check-runs conclude; only failures in changed scope are fixed | 88 checks were queued at last observation | Medium | In progress |
| 10 | Final diff review and delivery | PR #680 open against current main, mergeability and check state rechecked; no game PRs merged | Do not merge until required checks/review pass | High | PR opened; merge gate pending |

## Non-goals and safety boundaries

- Do not execute game binaries from catalogue metadata.
- Do not add arbitrary shell commands, install runtimes, download external archives, or alter host settings.
- Do not merge Potreby, Arcade DX, Arcade1B DX or Ponble PRs as part of this catalogue task.
- ORBITAL BREACH remains a concept until real source and build evidence exist.
- Performance controls remain local preferences; they are not claimed to change scheduler/GPU/driver hardware state.

## Reforecast trigger

When GitHub Actions finishes, update stages 4, 7, 8 and 9 from the actual build/test output. Any game PR merge, installed package or qualified game-launch adapter is a separate acceptance gate.
