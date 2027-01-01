# Potreby — deterministic combat module

Potreby is a DAK-owned fighting-game module. The playable roster is intentionally limited to **Ivan** and **Mora**. Canonical source location: `projects/potreby/`.

## Implemented in this increment

- C17 fixed-step 60 Hz combat runtime linked to the DAK Game Engine.
- Bounded input buffer, deterministic state transitions, hit/hurt/push geometry, hit/block handling and round adjudication.
- Seeded PCG32 random stream included in the deterministic state digest.
- Host-step counter and Q16.16 previous/current position interpolation; interpolated coordinates are presentation-only and never feed the simulation.
- Caller-owned `.rpl` recording and playback with input-event ordering, per-step state-digest comparison, versioned little-endian serialization and CRC32 corruption detection.
- Strict fighter/asset/host manifests and Reaper input/replay policy.
- CMake install rules and a `.pak` + SHA-256 package target.
- **Deterministic procedural round director v1:** seeded Park–Miller selection, 3–8 beat phrases on an eight-slot rhythm grid, five authored action categories, contextual integer weights, anti-repeat history, eight mood tags, syncopated/rubato timing, transition/momentum metadata and AI-only playback into the existing input queue with per-beat revalidation.

The director never overrides human input and never decides collision, hit confirmation, hitboxes, damage or recovery. See [Procedural Rounds v1](docs/PROCEDURAL_ROUNDS_V1.md) and the [versioned profile](data/procedural-rounds.v1.json).

## Build and test

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests potreby-package --parallel
ctest --test-dir build --output-on-failure -R "dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director"
python -m unittest tests.test_potreby_roster tests.test_potreby_runtime_contract -v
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

## Replay contract

The recorder uses caller-provided fixed-capacity storage. The host calls `potreby_replay_record_input()` after every accepted input sample, `potreby_replay_record_step()` after every successful host step (including hitstop), and `potreby_replay_record_round_transition()` immediately after a successful round transition. Playback replays the exact ordered input events and checks the deterministic digest after each step. The `.rpl` file is versioned, little-endian and CRC32 checked. CRC32 detects accidental corruption; it is not an authenticity mechanism. The match digest is regression evidence, not an anti-cheat signature.

The procedural director exposes a stable plan digest, but the `.rpl` v1 event format has not yet been extended with director-decision events. Hosts must not describe those events as recorded until that format extension is implemented.

## Assets and Duck integration

The canonical roster is Kade, Nyra, Blaise, Vexa, Axiom, Bront, Nox, Cipher, Sable, Lynx, Rhea, Kestrel, Grom, Jett and Rask. `POTREBY_ROSTER_COUNT` is 15; `POTREBY_FIGHTER_COUNT` remains 2 because a match still contains two fighters. The native host opens on a keyboard-driven 15-fighter select screen.

The uploaded `16-Bit Grunts.wav` source was split and pitch-shaped into 15 distinct short PCM-16 mono voice effects. The Qt host plays the selected fighter's voice when an attack becomes active and when that fighter enters hitstun, blockstun or KO. Sound playback is presentation-only and never changes combat state, frame timing or replay digests. See [Roster and Audio v1](docs/ROSTER_AUDIO_V1.md), `data/fighters.v1.json`, `data/fighter-art-index.v1.json` and `assets/audio/voice-bank.v1.json`.

The asset manifest declares all 15 logical sprite keys and the 2–4 px atlas-padding, feet-center pivot, and 16–32-color palette constraints. The roster artwork exists as concept references in the Library; production sprite atlases and animation frames are not yet bundled, so the 15 sprite entries remain `awaiting_source_art`.

The Duck app manifest declares the host module ABI, system/user-data locations, host capabilities, `.rpl` association, foreground scheduling hint and desired atomic-slot update metadata. The current repository does not expose a Duck shell registrar or standalone game-window API. This is a validated host contract, not a claim that the OS has already registered or launched Potreby. The host must implement manifest consumption, window lifecycle, controller polling, rendering, audio playback and atomic activation/rollback. `.fmod` and `.fpal` are not registered before their safe importers exist.

## Remaining release gates

- Approved Ivan and Mora sprite art, animation frame data, atlas packing, LUT palettes and visual regression.
- Host animation/camera/audio consumption of procedural mood, rhythm and transition metadata, with screenshot regression.
- Production authored Hand/Leg/Guard/Footwork/Breath catalogues per fighter and the final AI decision policy.
- Actual Duck shell registrar and playable window host consuming the manifest.
- Jump/gravity, throws/parry and rollback networking against reviewed combat specifications.
- Full remote CI, 500 seeded soak rounds, allocation instrumentation and p99 frametime qualification on target hardware.
- Controller hotplug, resolution/focus transitions, audio playback and package update/rollback integration tests.
- Matchup and frame-data review of provisional v1 values.

## Playable browser host preview

A playable browser-host prototype is available at `apps/potreby/preview/playable-arena.html`. It reads the canonical fifteen-fighter roster, all fifteen 64-frame SVG atlases and the thirteen-arena Final Ray list. The current host provides CPU and local-versus matches, a fixed 60 Hz JavaScript loop, round timer, three attack classes, guard, combo/meter feedback, hitstop, round transitions, pause/restart and debug overlays.

Start a repository-root static server with `python3 -m http.server 8000` and open `/apps/potreby/preview/playable-arena.html`.

This is a playable presentation prototype, not the native DAK runtime and not yet frame-data-parity qualified against `dak_potreby_combat`. The browser loop is currently separate JavaScript. The native C17 simulation remains authoritative; a shared WebAssembly/native host adapter, runtime sprite dispatch, arena rendering in the native host, golden gameplay screenshots and browser/native deterministic parity remain release gates.

## Technique runtime and fighter-specific frame data

The browser host validates the complete forty-technique catalogue and each fighter's exact 40/40 inheritance. The in-game archive displays each technique family and the fighter's individual mastery. A bounded event layer connects the inherited systems to attack startup, defense, blocks, confirmed hits, whiffs and passive windows; per-technique cooldowns prevent repeated free procs.

The browser match reads startup/active/recovery frames, damage, hitstun, blockstun, hitstop, chip percentage, pushback and hitbox source geometry from the selected fighter's own `moves` array in `data/fighters.v1.json`. This unifies authored move data between the prototype and project catalogues. The JavaScript tick remains separate from the C17 deterministic core, so actual simulation parity still requires a shared WebAssembly/native adapter and snapshot comparison tests.

### Fighter selection and combat feedback

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## Reaper policy project

The input/move and procedural round policies are grouped under [`policy/reaper.project.json`](policy/reaper.project.json). See [the static validation contract](docs/reaper-policy-validation.md). This manifest is validated after Reaper PR #1126 provides the project-level checker.
