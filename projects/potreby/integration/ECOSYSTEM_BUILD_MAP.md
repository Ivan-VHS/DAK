# Potreby ecosystem build integration

The canonical game build is `Ivan-VHS/DAK/projects/potreby`. The separate `Ivan-VHS/Potreby` repository is treated as a versioned content/source snapshot, not overlaid onto the DAK source tree. DAK's existing v0.5.0 source archive and content checks remain authoritative for the current build.

## What is connected

- **DAK** owns the C17 simulation, combat library, HopeYouRise runtime, native Qt host and `potreby-package`.
- **Reaper** is refreshed as the DAK build-time compiler/toolchain submodule. Reaper-authored game policies remain policy inputs; they are not linked as a second combat engine.
- **SAM** supplies the native `EcosystemFrameInputV1` record. Potreby now has a small C17 adapter that validates the ABI, converts the record to `DakGameInputEvent`, and pushes it into the DAK input queue. Its layout and queue path are covered by `potreby-sam-frame-input-abi`.
- **OPlague** supplies a read-only audit of the versioned game-engine subsystem manifest. It runs as validation, never as a game runtime.
- **Pytyliki** supplies whole-host telemetry analysis for post-build/session QA. It is not a per-process profiler and does not enter the game binary.
- **VentuSample** supplies an optional deterministic game-audio pack generator. CI builds it separately and uploads a review artifact. The game package does not consume unreviewed audio automatically.
- **Potreby** supplies the game canon/content snapshot and legacy visual references. The build does not replace current DAK asset registries with legacy content.
- **Kaskad** and **Kungen** remain reference sources: the audited materials are documentation/technique references, not build libraries.

The exact audited source revisions and integration paths are in `ecosystem-dependencies.v1.json`.

## Build

The regular native build remains:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build --parallel --target \
  dak_game_engine_tests \
  dak_potreby_combat_tests \
  dak_potreby_round_director_tests \
  dak_potreby_hyr_ai_tests \
  dak_potreby_hyr_engine_tests \
  potreby_sam_frame_input_abi_tests \
  potreby_native potreby-package
ctest --test-dir build --output-on-failure -R 'dak-potreby|dak-game-engine-core|potreby-sam-frame-input-abi|potreby-native-smoke'
```

The optional VentuSample audio pack is built by `.github/workflows/potreby-ecosystem-content.yml`; it is a separate artifact, not a mandatory compile dependency.

## Explicitly not wired yet

The existing `PotrebyDakAnimationBridge` source and its README describe a newer interface than the current DAK headers expose. It refers to `DakGameAnimationPlayer` and related calls that are not declared by `include/dak/game/animation.h`; the render API also references animation frame/part/pose types that are not declared by the current public headers. The corresponding source files are not part of the current `dak_game_engine` CMake target. The bridge is therefore marked blocked in `animation-bridge-status.v1.json` and is not linked into the native game until those contracts are reconciled. This avoids a false-positive build integration.

## Art readiness

The current DAK fighter sprite index references full-body atlas files that are absent from the project asset tree. The standalone Potreby atlas is a 64x64 portrait sheet; it cannot supply full-body animation frames, collision geometry or frame timing. Those assets remain an explicit art/build gap instead of being silently substituted.

Generated audio and reference art are never auto-imported into the release package. They require review and a deliberate update to the Potreby asset manifest.
