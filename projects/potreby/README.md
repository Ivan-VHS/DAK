# Potreby — deterministic fighting game for DAK

Potreby is an offline fighting game for DAK. The current combat module has a **13-fighter selectable roster** and two simultaneous match slots. Canonical source location: `projects/potreby/`.

## Implemented

- C17 fixed-step 60 Hz combat runtime linked to the DAK Game Engine.
- Bounded input buffer, deterministic state transitions, hit/hurt/push geometry, hit/block handling and round adjudication.
- Seeded PCG32 random stream included in the deterministic state digest.
- Host-step counter and Q16.16 previous/current position interpolation; interpolated coordinates are presentation-only and never feed the simulation.
- Caller-owned `.rpl` recording and playback with input-event ordering, per-step state-digest comparison, versioned little-endian serialization and CRC32 corruption detection.
- Strict fighter/asset/host manifests and Reaper input/replay policy.
- **100-rule visual production contract v2:** expanded source registry, C17 profile/atlas/frame/VFX/exception validators and native-host startup gate. The full rules remain release-blocking until their evidence is present.
- CMake install rules and a `.pak` + SHA-256 package target.
- **Deterministic procedural round director v1:** seeded Park–Miller selection, 3–8 beat phrases on an eight-slot rhythm grid, five authored action categories, contextual integer weights, anti-repeat history, eight mood tags, syncopated/rubato timing, transition/momentum metadata and AI-only playback into the existing input queue with per-beat revalidation.

The director never overrides human input and never decides collision, hit confirmation, hitboxes, damage or recovery. See [Procedural Rounds v1](docs/PROCEDURAL_ROUNDS_V1.md) and the [versioned profile](data/procedural-rounds.v1.json).

## Offline Reaper policy

`policy/offline_profile.rpr` and `policy/offline_profile_tests.rpr` verify the offline game profile: Arcade, Local Versus, Training and Replay; exactly two fighter slots; fixed 60 Hz simulation; no remote participants or network dependency. Reaper remains the admission and policy-validation layer; the C17 combat runtime is the sole authority for simulation and hit confirmation.

The workflow checks both files in Reaper's static checker and runs the policy tests in both the interpreter and VM. See `docs/OFFLINE_RPR_CONTRACT_V1.md`.

## Build and test

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests dak_potreby_visual_contract_tests potreby-package --parallel
ctest --test-dir build --output-on-failure -R "dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director|dak-potreby-visual-contract"

```

Reaper policy checks and runtime parity:

```sh
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/combat_policy.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/round_director_policy.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/round_director_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/round_director_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/round_director_policy_tests.rpr
```

## Roster and visual assets

The active canonical roster is Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max and Shcherbaty. `POTREBY_ROSTER_COUNT` is 13; `POTREBY_FIGHTER_COUNT` remains 2 because one match contains two fighters.

The asset manifest declares the 13 logical sprite keys, 2–4 px atlas-padding, feet-center pivot and 16–32-color palette constraints. The retained fighter references are preview material only; production sprite atlases and animation frames are not yet bundled. Collision proxies are transparent and must never be presented as character artwork. Flat rectangles, primitive stand-ins and placeholder bodies are not acceptable production assets.

Potreby does not include audio playback, voice profiles or Qt Multimedia dependencies. Audio production remains isolated in VentuSample.

## Replay contract

The recorder uses caller-provided fixed-capacity storage. The host calls `potreby_replay_record_input()` after each accepted input sample, `potreby_replay_record_step()` after each successful host step (including hitstop), and `potreby_replay_record_round_transition()` after a successful round transition. Playback replays the exact ordered input events and checks the deterministic digest after each step. The `.rpl` file is versioned, little-endian and CRC32 checked. CRC32 detects accidental corruption; it is not an authenticity mechanism. The match digest is regression evidence, not an anti-cheat signature.

The procedural director exposes a stable plan digest, but the `.rpl` v1 event format has not yet been extended with director-decision events. Hosts must not describe those events as recorded until that format extension is implemented.

## Native HopeYouRise host

Potreby uses HopeYouRise as a native C17 game-engine stack: fixed-step clock, generation-checked entity world, Q16.16 transforms, layer-masked AABB broad phase, canonical world hash, software renderer, sprite-atlas renderer and deterministic animation clip/event player.

The separate `dak_potreby_hyr_engine` library synchronizes the two authoritative fighters into a HYR world for presentation and diagnostics. Potreby remains the sole owner of combat simulation and hit confirmation; HYR AABB pairs never confirm hits or apply damage.

The Qt 6 host uses Widgets only, advances the combat runtime through the HYR tick budget and displays the stage in a native window. Press **C** to switch player two between a local human and the HopeYouRise Duelist CPU. The game remains fully offline.

The active native roster contains 13 retained fighters and starts its default match with Kurt and Vita. The two retired fighter definitions, dedicated SVG resources and special rendering path have been removed. Production-quality animation sheets for the retained roster are not yet bundled; concept strips are preview material only and are not treated as runtime art.

To build the native host, install a C++17 compiler and Qt 6 Widgets development modules (for example `qt6-base-dev` on Ubuntu 24.04), then run from the DAK repository root:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests dak_potreby_visual_contract_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## C# impact presentation companion

A separate .NET 10 module is supplied in `projects/potreby/csharp/`. It turns impacts already confirmed by the native combat resolver into deterministic animation, VFX, camera, audio and haptics cue packets. C17/Reaper retain ownership of hit confirmation, damage, stun, hit-stop timing and replay state. The current Qt host still needs a native confirmed-impact event adapter and an `IPotrebyPresentationSink` implementation before these cues execute in the running game.

The source and 100-item requirement traceability are stored in the SHA-256-pinned archive `csharp/potreby-csharp-presentation-v1.tar.gz.b64`. The dedicated workflow verifies the archive, extracts it, builds with .NET 10 and runs the smoke tests. The 8192 px value is a source-texture ceiling, not a claim of an operational 8K framebuffer; the current HYR renderer remains a 2D software/pixel-art backend.
