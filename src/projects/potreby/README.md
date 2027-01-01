# Potreby — deterministic fighting game for DAK

Potreby is an offline fighting game for DAK. The current combat module has a **13-fighter selectable roster** and two simultaneous match slots. Canonical source location: `projects/potreby/`.

## Implemented

- C17 fixed-step 60 Hz combat runtime linked to the DAK Game Engine.
- Eight-slot input ring with an eight-simulation-frame expiry window, deterministic state transitions, hit/hurt/push geometry, hit/block handling and round adjudication.
- Seeded PCG32 random stream included in the deterministic state digest.
- Host-step counter and Q16.16 previous/current position interpolation; interpolated coordinates are presentation-only and never feed the simulation.
- Caller-owned `.rpl` recording and playback with input-event ordering, per-step state-digest comparison, versioned little-endian serialization and CRC32 corruption detection.
- Strict fighter/asset/host manifests and Reaper input/replay policy.
- Versioned 100-style martial-arts profile mapped exactly once across the canonical 15 fighters, with individual stance, footwork, rhythm, range, defence, Light/Heavy/Special names, signature combos and bounded animation plans.
- CMake install rules and a `.pak` + SHA-256 package target.
- **Deterministic procedural round director v1:** seeded Park–Miller selection, 3–8 beat phrases on an eight-slot rhythm grid, five authored action categories, contextual integer weights, anti-repeat history, eight mood tags, syncopated/rubato timing, transition/momentum metadata and AI-only playback into the existing input queue with per-beat revalidation.

The director never overrides human input and never decides collision, hit confirmation, hitboxes, damage or recovery. See [Procedural Rounds v1](docs/PROCEDURAL_ROUNDS_V1.md) and the [versioned profile](data/procedural-rounds.v1.json).

## Offline Reaper policy

`policy/offline_profile.rpr` and `policy/offline_profile_tests.rpr` verify the offline game profile: Arcade, Local Versus, Training and Replay; exactly two fighter slots; fixed 60 Hz simulation; no remote participants or network dependency. Reaper remains the admission and policy-validation layer; the C17 combat runtime is the sole authority for simulation and hit confirmation.

The workflow checks both files in Reaper's static checker and runs the policy tests in both the interpreter and VM. See `docs/OFFLINE_RPR_CONTRACT_V1.md`.

- **Ivan** — fighter ID `1`.
- **Mora** — fighter ID `2`.

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests dak_potreby_visual_contract_tests potreby-package --parallel
ctest --test-dir build --output-on-failure -R "dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director|dak-potreby-visual-contract"

```

## Architecture

```sh
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/combat_policy.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/round_director_policy.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/round_director_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/round_director_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/round_director_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/input_buffer.neka.rpr
PYTHONPATH=projects/reaper python -m reaper projects/potreby/policy/composite_input_buffer_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm projects/potreby/policy/composite_input_buffer_tests.rpr
```

## Roster and visual assets

The active canonical roster is Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max and Shcherbaty. `POTREBY_ROSTER_COUNT` is 13; `POTREBY_FIGHTER_COUNT` remains 2 because one match contains two fighters.

The asset manifest declares the 13 logical sprite keys, 2–4 px atlas-padding, feet-center pivot and 16–32-color palette constraints. The retained fighter references are preview material only; production sprite atlases and animation frames are not yet bundled. Collision proxies are transparent and must never be presented as character artwork. Flat rectangles, primitive stand-ins and placeholder bodies are not acceptable production assets.

Potreby does not include audio playback, voice profiles or Qt Multimedia dependencies. Audio production remains isolated in VentuSample.

## Replay contract

The recorder uses caller-provided fixed-capacity storage. The host calls `potreby_replay_record_input()` after every accepted input sample, `potreby_replay_record_step()` after every successful host step (including hitstop), and `potreby_replay_record_round_transition()` immediately after a successful round transition. Playback replays the exact ordered input events and checks the deterministic digest after each step. The `.rpl` file uses format version 2, is little-endian and CRC32 checked. Version 1 replays are rejected explicitly because the input-buffer rules changed. CRC32 detects accidental corruption; it is not an authenticity mechanism. The match digest is regression evidence, not an anti-cheat signature.

The procedural director exposes a stable plan digest, but the `.rpl` v1 event format has not yet been extended with director-decision events. Hosts must not describe those events as recorded until that format extension is implemented.

## Native HopeYouRise host

Potreby uses HopeYouRise as a native C17 game-engine stack: fixed-step clock, generation-checked entity world, Q16.16 transforms, layer-masked AABB broad phase, canonical world hash, software renderer, sprite-atlas renderer and deterministic animation clip/event player.

The 100-style profile is loaded by the native Qt host as read-only presentation metadata. Fighter-select cards and the combat HUD show each character's style badge and named signature move; the combat resolver remains authoritative for hit confirmation, damage, timing and recovery. Validate the exact 15-fighter/100-style assignment with `python3 tests/validate_martial_arts_motion.py`. See [Martial Arts and Motion v1](docs/MARTIAL_ARTS_MOTION_V1.md), `data/martial-arts-motion.v1.json` and `schemas/martial-arts-motion.v1.schema.json`.

The uploaded `16-Bit Grunts.wav` source was split and pitch-shaped into 15 distinct short PCM-16 mono voice effects. The Qt host plays the selected fighter's voice when an attack becomes active and when that fighter enters hitstun, blockstun or KO. Sound playback is presentation-only and never changes combat state, frame timing or replay digests. See [Roster and Audio v1](docs/ROSTER_AUDIO_V1.md), `data/fighters.v1.json`, `data/fighter-art-index.v1.json` and `assets/audio/voice-bank.v1.json`.

The visual identity contract `data/fighter-visual-identity.v1.json` locks each canonical fighter's silhouette, head/hair, costume, colour accent, unique select-screen marker and explicit no-change rules. The native host validates all 15 IDs and accent values against `fighters.v1.json`, then displays the identity marker alongside the style badge. Validate with `python3 tests/validate_fighter_visual_identity.py`. This preserves the approved design direction; it does not claim production sprite sheets are already present. See `schemas/fighter-visual-identity.v1.schema.json`.

The asset manifest declares all 15 logical sprite keys and the 2–4 px atlas-padding, feet-center pivot, and 16–32-color palette constraints. The roster artwork exists as concept references in the Library; production sprite atlases and animation frames are not yet bundled, so the 15 sprite entries remain `awaiting_source_art`.

The DAK app manifest declares the host module ABI, system/user-data locations, host capabilities, `.rpl` association, foreground scheduling hint and desired atomic-slot update metadata. The current repository does not expose a Duck shell registrar or standalone game-window API. This is a validated host contract, not a claim that DAK has already registered or launched Potreby. The host must implement manifest consumption, window lifecycle, controller polling, rendering, audio playback and atomic activation/rollback. `.fmod` and `.fpal` are not registered before their safe importers exist.

To build the native host, install a C++17 compiler and Qt 6 Widgets development modules (for example `qt6-base-dev` on Ubuntu 24.04), then run from the DAK repository root:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests dak_potreby_visual_contract_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## C# impact presentation companion

A separate .NET 10 module is supplied in `projects/potreby/csharp/`. It turns impacts already confirmed by the native combat resolver into deterministic animation, VFX, camera, audio and haptics cue packets. C17/Reaper retain ownership of hit confirmation, damage, stun, hit-stop timing and replay state. The current Qt host still needs a native confirmed-impact event adapter and an `IPotrebyPresentationSink` implementation before these cues execute in the running game.

The source and 100-item requirement traceability are stored in the SHA-256-pinned archive `csharp/potreby-csharp-presentation-v1.tar.gz.b64`. The dedicated workflow verifies the archive, extracts it, builds with .NET 10 and runs the smoke tests. The 8192 px value is a source-texture ceiling, not a claim of an operational 8K framebuffer; the current HYR renderer remains a 2D software/pixel-art backend.

## DAK game-session lease v1

Potreby includes a bounded C17 consumer guard for the DAK game-session lease (`potreby/dak_session.h`). Every operation is bound to a session ID, session generation, authority epoch and surface generation. The guard validates monotonic input sequence/tick watermarks, 60 Hz timing, surface dimensions and pitch, render-command and frame-time limits, and memory, CPU and worker quotas.

The game receives only clock, input and surface-presentation capabilities by default; optional user-data access is scoped to the current user. Network, raw-device, kernel-driver and audio-device capabilities are not part of this lease. Audio/DSP remains owned by VentuSample.

Build and run the consumer contract tests:

```sh
cmake -S projects/potreby/session-contract -B build/potreby -DBUILD_TESTING=ON
cmake --build build/potreby --target dak_potreby_session_tests --parallel
ctest --test-dir build/potreby --output-on-failure -R dak-potreby-dak-session
```

This is the game-side admission guard and versioned contract, not a claim that the privileged DAK process/session provider or hardware surface broker is already live. A trusted DAK host must authenticate and issue the lease, re-check live capabilities, enforce quotas and revoke stale generations. The system-layer catalogue deliberately keeps broker admission blocked while the service-supervisor dependency remains below policy-implemented maturity.