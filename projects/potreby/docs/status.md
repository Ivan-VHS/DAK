# Potreby integration status

**Roster:** 15 selectable fighters. **Match:** two active fighter slots. **Stage metadata:** nine arena records. **Network:** offline-only.

## Included in the unified build

- C17 deterministic combat runtime at 60 Hz: input, collision geometry, attack/guard resolution, damage/stun, round progression and state digest.
- Local CPU Duelist and local two-player keyboard mode.
- 15-fighter selection; one match still has two active fighters.
- HopeYouRise world projection, fixed-step interface, world hash, broad-phase diagnostics and ARGB8888 software renderer.
- Replay record/playback API with ordered events, step digest and CRC32.
- Procedural round director and Reaper policies for actions, moves, animation markers and local replay sequencing.
- Machine-readable art bible for 15 canonical fighter IDs and 64 vector source frames per fighter (960 total).
- GDD compatibility C17 library now participates in parent CMake, tests and package graph.
- With POTREBY_BUILD_NATIVE=ON the package contains bin/potreby.

## Asset readiness

- 15 SVG source atlases: source_atlas_committed; all remain not_consumed_by_qt_host.
- 15 palette profiles: concept_profile_only.
- 960 vector frames are committed in SVG source atlases; live renderer import and screenshot QA remain open.
- Voice-bank event playback is present; no full soundtrack/audio-production suite.
- Nine arena records do not equal nine fully rendered interactive stages.

## Verification contract

CI is configured to build the Qt host and run its offscreen --self-test, compile the combat/HYR/GDD libraries, run Python presentation validation and execute the Reaper gameplay tests. Do not mark the branch verified until its GitHub Actions run is green.

## Open release gates

SVG-to-runtime atlas import, live animation selection and screenshot QA; stage selection and hazards; expanded jump/throw/parry/cancel/combo move coverage and balance review; replay file UX; controller hotplug; cross-platform Qt deployment; audio endpoint qualification; Duck shell registration and atomic updates; target-hardware sanitizer/soak/frametime qualification. Online rollback/netcode is outside the current offline scope.
