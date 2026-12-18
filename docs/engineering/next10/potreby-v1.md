# Potreby v1 — NEXT-10 forecast

**Outcome:** integrate the first executable two-fighter combat slice into DAK, using the repository's Reaper + C17 language routing. Scope is Ivan and Mora only.

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---:|---|---|---|---|
| 1 | Confirm DAK ownership, language routing and existing game-engine seam | Existing C17 engine, Reaper policy layer and `.vhs/language-profile.v1.json` inspected | No standalone Potreby repository was found / High | Verified |
| 2 | Define combat contracts and roster | 60 Hz, 16-slot/12-frame input buffer, state phases, boxes and Ivan/Mora profiles | Provisional balance values need later playtesting / High | Verified |
| 3 | Implement C17 deterministic combat core | Startup/active/recovery, hit/block, pushbox/hurtbox/hitbox, round rules, digest and DAK render-intent bridge | Bounds and integer overflow; covered by native tests / High | Implemented |
| 4 | Add executable regression tests | CTest covers input bounds, phases, hit/block, trades, hitstop, rounds, double KO and render publication | Full repository CI still required / High | Implemented locally |
| 5 | Add roster schema and parity validation | Draft 2020-12 schema; Python unittest compares manifest values to C defaults | Validator tool must be present in CI / High | Implemented |
| 6 | Add Reaper command policy and conformance fixture | Reference and VM runtimes must print the same PASS marker | Remote Reaper runtime required / Medium | Implemented; CI pending |
| 7 | Integrate CMake and game-engine workflow | Target builds with C17, ASan/UBSan; CI path filters include Potreby | Existing root workflow may need path updates / High | Implemented |
| 8 | Connect a host presentation surface and licensed sprite assets | Renderer resolves `sprite_key` to opaque DAK asset IDs; both fighters display at integer scale | No sprite artwork/atlas was supplied in this code increment / Low | Planned |
| 9 | Add training overlays and replay fixtures | Frame data, input history, collision boxes and repeatable state digests visible in a host surface | Depends on renderer/input surface / Medium | Planned |
| 10 | Run matchup, soak and release qualification | 60 Hz traces, p99 frame-time, resource soak, golden frames and release checklist | Requires playable host UI and target hardware evidence / Low | Planned |

## Known / Inferred / Unknown

- **Known:** DAK owns a host-side C17 game engine core and the repository routes policy to Reaper. Potreby did not exist as a game directory in the inspected tree. The current roster request names Ivan and Mora.
- **Inferred:** `games/potreby/` is the correct DAK-owned integration point because the DAK repository owns OS/game-runtime integration and already contains the generic game engine.
- **Unknown:** Final sprite artwork, exact intended visual appearance, matchup targets, controller mapping, final move balance and target renderer availability. These are not fabricated by this increment.
