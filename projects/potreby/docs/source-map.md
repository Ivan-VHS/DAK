# Potreby source map — 0.5.x

Potreby is the single offline 1v1 fighting-game project owned by DAK. Its canonical repository home is `projects/potreby/`. The playable runtime is native C17; the Qt 6 host presents it locally. Reaper policy files validate the input and AI-director contracts and are not a second combat engine.

## Runtime ownership

| Layer | Authoritative files | Responsibility |
|---|---|---|
| Canonical roster and move manifest | `data/fighters.v1.json` | 15 stable fighter IDs, display data, move/frame profiles and match defaults |
| Compiled combat definitions | `src/combat.c`, `include/potreby/combat.h` | Runtime fighter definitions, input queue, movement, startup/active/recovery, hit/hurt/push geometry, block, damage, hitstop, stun, meter, rounds and deterministic match digest |
| Replay v1 | `src/replay.c`, `include/potreby/replay.h` | Ordered input/step/round events, little-endian serialization, CRC32 validation and deterministic playback |
| CPU opponent | `src/hyr_ai.c`, `include/potreby/hyr_ai.h` | Aggressor/Duelist/Breaker decisions converted into the same validated match-input queue |
| Procedural round director | `src/round_director.c`, `include/potreby/round_director.h`, `data/procedural-rounds.v1.json` | Seeded 3–8 beat AI action phrases, bounded candidate weighting, anti-repeat history and per-beat legality revalidation; no authority over hit confirmation or player input |
| Presentation bridge | `src/hyr_engine.c`, `include/potreby/hyr_engine.h`, `vendor/hope_you_rise/` | Fixed-step budget, entity projection, Q16.16 transforms, broad-phase diagnostics, world hash, software rendering and animation/atlas APIs; it does not apply combat damage |
| Local host | `host/qt/hyr_main.cpp`, `host/qt/potreby_audio.qrc` | Qt 6 window, 15-slot fighter select, keyboard input, local second player/CPU toggle, pause and presentation/audio event handling |
| Arena catalog | `data/arenas.v1.json` | Nine named arena records; stage-specific gameplay hazards and finished arena art remain release work |
| Assets and packaging | `assets/assets.v1.json`, `assets/fighters/`, `assets/audio/`, `os/app.manifest.v1.json`, `cmake/package.cmake` | Logical asset keys, voice bank, app/host contract and deterministic package assembly |

## Reaper contract

- `policy/combat_policy.rpr` validates 60 Hz match settings, the 15 canonical fighter IDs, bounded/ordered input packets, move-profile ranges and replay event shapes.
- `policy/round_director_policy.rpr` checks AI ownership, phrase bounds, readable attack telegraphs, counterplay, candidate-pool limits and mood tags.
- Native C17 code repeats state/range checks before changing a match. Reaper policy is a conformance boundary, not gameplay authority.
- CI checks the roster IDs against `data/fighters.v1.json` and the compiled C roster, then runs the Reaper policies on both the standard and VM engines.

## Design-source ingestion

The two source workbooks remain research/design inputs; placeholder rows and arbitrary generated values are not production content.

| Source | Systems represented | Potreby destination |
|---|---|---|
| `Fighting_Game_Design_48x272.xlsx` (48 sheets) | Gameplay pillars, simulation/input, state machine, frame data, hit/hurt boxes, combo/specials, roster, arcade/AI, arenas, art pipeline, VFX, camera, audio/HUD, localization, QA, save/mod/release | Combat and CPU in `src/`; content in `data/`; presentation in `host/` and `vendor/hope_you_rise/`; unfinished art, stage effects and persistence in the roadmap |
| `Fighting_Game_Master_GDD_45x272.xlsx` (45 sheets) | Combat/movement/defense, frame data, cancels, throws/grappling, meter, matchup, training/tutorial, stages, camera, art/VFX/HUD, audio, netcode, replay, localization and live operations | Implemented combat/CPU/replay/presentation systems above; unimplemented online, rollback, advanced training, persistence and production art stay explicit release gates |
| `POTREBY_CANON_v1.md` | Product identity, original-world direction, mechanics principles, asset provenance/IP review, content and release rules | Product direction and asset acceptance policy; the current DAK roster file and current native runtime take precedence over older prototype tables |

## Content rules

- The selectable roster is the 15 entries in `data/fighters.v1.json`; the two fighters in a match are a separate capacity limit, not a two-character roster limit.
- The nine arena records are canonical catalog entries. A data entry alone does not prove that a finished stage, hazard or campaign route is wired into the host.
- Placeholder names, generated rows, unreviewed numeric balance values and concept-only art are not promoted to production content.
- Fighter portrait references are not production animation atlases. The README and status file distinguish bundled presentation assets from assets still awaiting approval.
- Sound playback is a presentation adapter only. Potreby does not contain a music-production or general-purpose audio-plugin suite.

## Verification sources

- Native combat, replay, AI and HYR integration tests: `tests/test_combat.c`, `tests/test_round_director.c`, `tests/test_hyr_ai.c`, `tests/test_hyr_engine.c`.
- Reaper policy tests: `policy/combat_policy_tests.rpr`, `policy/round_director_policy_tests.rpr`.
- CI workflow: `.github/workflows/potreby-procedural-rounds.yml`.
- Build and package instructions: repository-root `CMakeLists.txt` and this directory's `CMakeLists.txt`.
