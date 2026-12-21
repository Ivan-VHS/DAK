# NEXT-10 — Potreby quasi-random round director

**Task:** potreby-quasi-random-round-v1  
**Repository:** Ivan-VHS/DAK  
**Branch:** feat/potreby-quasi-random-round-v1  
**Goal:** introduce a reproducible 3–8 beat cinematic phrase director without weakening combat authority, counterplay or replay determinism.

## Known / Inferred / Unknown

### Known

- The canonical location projects/potreby/ did not exist on main when inspected.
- DAK already provides a fixed-step game engine with Q16.16 transforms, ordered input events, render snapshots and state digests.
- Reaper is the policy/orchestration language; DAK owns the game-specific source and integration.
- The intended roster is Ivan (ID 1) and Mora (ID 2) only.
- The DAK root build uses C17 for the host-side game engine.

### Inferred

- The director should select only legal actions for director-controlled fighters. Player commands remain authoritative.
- Camera, VFX and audio cues are presentation events and cannot affect hit confirmation.
- Beat phrases and hit-confirmed combos require separate state.

### Unknown

- Final authored move catalogues and frame data for Ivan and Mora.
- Actual arena collision shapes, stage-object manifest and prop lifecycle.
- Production Reaper/native binding and cross-runtime vector parity.
- Host renderer cue schema and approved display profiles.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect DAK ownership, game engine, CMake and mandatory rules | None | Source paths and boundaries recorded | Resolve repo tree directly if a nested path is absent | High | Verified |
| 2 | Define phrase/combo split, fairness and replay contract | Stage 1 | Normative spec and profile agree | Visual beats must not count as combo hits | High | Verified |
| 3 | Implement stable round seed and Park–Miller stream | Stage 2 | Strict C17 build and reference vectors pass | Check modular arithmetic and state range | High | Verified locally |
| 4 | Add bounded rejection sampling and weighted picker | Stage 3 | Pool boundaries and repeatability tests pass | Return typed failure on invalid pool/retry cap | High | Verified locally |
| 5 | Add Reaper policy predicates and runtime contract suite | Stage 2 | Reaper check and tests pass on reference runtime and VM | Runtime/FFI subset is not assumed; CI owns executable proof | Medium | Source added; CI pending |
| 6 | Integrate Potreby library and tests into DAK CMake | Stages 3–4 | CMake target builds and CTest reports pass | Full DAK checkout not available locally | High | Verified in minimal fixture |
| 7 | Add authored Ivan/Mora move profiles and legal candidate pipeline | Stages 2, 5 | Both profiles validate; illegal candidates reject | Frame data not yet authored; begin with schema/data review | Low | Predicted |
| 8 | Bind semantic arena zones and finite stage objects | Stage 7 | Geometry/object tests reject phantom props and hidden hitboxes | Arena collision source unknown; dust fallback remains presentation-only | Low | Predicted |
| 9 | Add host presentation cues, debug overlays and visual regression | Stages 7–8 | Silhouettes/HUD remain readable; simulation digest unaffected | Renderer contract unknown; use immutable cue stream | Medium | Predicted |
| 10 | Add replay recorder, cross-runtime vectors and release evidence | Stages 6–9 | Same tuple reproduces choices and simulation digest in CI | Native/Reaper adapter may require a versioned boundary | Medium | Predicted |

## Executed evidence

- Repository inspection confirmed the DAK fixed-step engine API, C17 build ownership and mandatory repository policies.
- Strict standalone compile passed with cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror.
- Native RNG contract tests passed: Potreby round RNG contracts passed.
- Minimal CMake fixture configured, built the target and passed CTest (1/1).
- A separate CMake fixture with DAK_ENABLE_SANITIZERS=ON passed ASan/UBSan and CTest (1/1).
- The round-profile JSON Schema validates the profile, exact two-fighter roster and 3–8 phrase limits.
- Clang strict C17 compilation and the native RNG contracts also passed.
- The repository root CMake and existing Reaper/game-engine CI workflows are updated on this branch.
- Reaper runtime execution, full DAK configure/build, live combat integration, renderer regression and replay recorder are not yet verified or implemented.

## Scope boundary

This slice establishes the deterministic mechanism, project profile, gameplay contract and CI gates. It does not claim a complete playable fight, authored AI move catalogue, arena physics, native/Reaper bridge, presentation adapter or replay recorder.
