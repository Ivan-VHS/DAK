# Potreby — deterministic combat module

Potreby is a DAK-owned offline fighting game with a **15-fighter selectable roster** and exactly two active match slots. Canonical source location: `projects/potreby/`. See [UNIFIED_GAME_BUILD_RU.md](docs/UNIFIED_GAME_BUILD_RU.md) for the integration map and release gates.

## Implemented in this increment

- C17 fixed-step 60 Hz combat runtime linked to the DAK Game Engine.
- Bounded input buffer, deterministic state transitions, hit/hurt/push geometry, hit/block handling and round adjudication.
- Seeded PCG32 random stream included in the deterministic state digest.
- Host-step counter and Q16.16 previous/current position interpolation; interpolated coordinates are presentation-only and never feed the simulation.
- Caller-owned `.rpl` recording and playback with input-event ordering, per-step state-digest comparison, versioned little-endian serialization and CRC32 corruption detection.
- Strict fighter/asset/host manifests and Reaper input/replay policy.
- CMake install rules and a `.pak` + SHA-256 package target. With `POTREBY_BUILD_NATIVE=ON`, the package contains the Qt executable at `bin/potreby` and the separately tested GDD compatibility library.
- **Deterministic procedural round director v1:** seeded Park–Miller selection, 3–8 beat phrases on an eight-slot rhythm grid, five authored action categories, contextual integer weights, anti-repeat history, eight mood tags, syncopated/rubato timing, transition/momentum metadata and AI-only playback into the existing input queue with per-beat revalidation.

The director never overrides human input and never decides collision, hit confirmation, hitboxes, damage or recovery. See [Procedural Rounds v1](docs/PROCEDURAL_ROUNDS_V1.md) and the [versioned profile](data/procedural-rounds.v1.json).

## Build and test

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package --parallel
ctest --test-dir build --output-on-failure -R "dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director"
python -m unittest tests.test_potreby_roster tests.test_potreby_runtime_contract tests.test_potreby_sprite_assets -v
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

## Runtime authority and roster parity

The C17 library is the sole authority for movement, hit confirmation, damage, stun, rounds and replay state. HopeYouRise supplies the fixed-step/presentation bridge; it does not decide hits or apply damage. Reaper `.rpr` files validate input, replay and procedural-director contracts; they are not a second combat engine.

The Reaper input policy accepts the same 15 stable IDs as `data/fighters.v1.json`. Replay recording and decoding resolve fighter IDs through the native canonical roster lookup, so every selectable fighter can be recorded and played back. CI checks ID parity across the JSON manifest, compiled C registry and Reaper policy.

## Replay contract

The recorder uses caller-provided fixed-capacity storage. The host calls `potreby_replay_record_input()` after every accepted input sample, `potreby_replay_record_step()` after every successful host step (including hitstop), and `potreby_replay_record_round_transition()` immediately after a successful round transition. Playback replays the exact ordered input events and checks the deterministic digest after each step. The `.rpl` file is versioned, little-endian and CRC32 checked. CRC32 detects accidental corruption; it is not an authenticity mechanism. The match digest is regression evidence, not an anti-cheat signature.

The procedural director exposes a stable plan digest, but the `.rpl` v1 event format has not yet been extended with director-decision events. Hosts must not describe those events as recorded until that format extension is implemented.

## Assets and DAK integration

The asset manifest now contains 15 unique transparent pixel-art SVG atlases with **64 frames per fighter (4× the previous 16)**, for 960 frames total. Each 8×8 atlas contains seven clips: idle (8), walk (8), punch (12), kick (12), guard (8), hit reaction (8) and signature special (8). Per-fighter clip timing, movement/strike/guard style, palette and feet-centre pivot are registered in `assets/assets.v1.json`. Gameplay hitboxes remain independent. The SVGs and browser preview are ready as source assets; native host playback and frame-data visual regression remain integration gates.

The six-recording Chiptune Voice Pack v2 contains 159 one-shots across all 15 roster slots. The Qt host loads each fighter's WAV directory and randomly alternates clips without repeating the immediately previous take. Voice playback remains presentation-only: it never changes combat state, frame timing, PRNG state, or replay digests. Import the pack with `python projects/potreby/tools/import_chiptune_voice_pack.py --pack /path/to/Potreby_GameReady_16bit_Voices_v2.zip`. The importer validates PCM format and maps C01–C15 to canonical fighter IDs. See [Roster and Audio v2](docs/ROSTER_AUDIO_V1.md) and `data/fighters.v1.json`.

The asset manifest now points to 15 committed SVG source atlases: one per canonical fighter, each 512×512 with an 8×8 grid of 64×64 frames. They are packaged as source art; the live Qt host still does not consume them, and the manifest marks `renderer_status` as `not_consumed_by_qt_host`.

The Duck app manifest declares the host module ABI, system/user-data locations, host capabilities, `.rpl` association, foreground scheduling hint and desired atomic-slot update metadata. The current repository does not expose a Duck shell registrar or standalone game-window API. This is a validated host contract, not a claim that the OS has already registered or launched Potreby. The host must implement manifest consumption, window lifecycle, controller polling, rendering, audio playback and atomic activation/rollback. `.fmod` and `.fpal` are not registered before their safe importers exist.

## Remaining release gates

- SVG-to-runtime atlas import, clip selection in the Qt render loop, palette/LUT qualification and screenshot regression.
- Host animation/camera consumption of procedural mood, rhythm and transition metadata, with screenshot regression.
- Production authored Hand/Leg/Guard/Footwork/Breath catalogues per fighter and the final AI decision policy.
- Actual DAK shell registrar and playable window host consuming the manifest.
- Jump/gravity, throws/parry and rollback networking against reviewed combat specifications.
- Full remote CI, 500 seeded soak rounds, allocation instrumentation and p99 frametime qualification on target hardware.
- Controller hotplug, resolution/focus transitions, audio playback and package update/rollback integration tests.
- Matchup and frame-data review of provisional v1 values.

## Playable browser host preview

A playable browser-host prototype is available at `apps/potreby/preview/playable-arena.html`. It reads the canonical fifteen-fighter roster, all fifteen 64-frame SVG atlases and the nine-arena list. The current host provides CPU and local-versus matches, a fixed 60 Hz JavaScript loop, round timer, three attack classes, guard, combo/meter feedback, hitstop, round transitions, pause/restart and debug overlays.

Start a repository-root static server with `python3 -m http.server 8000` and open `/apps/potreby/preview/playable-arena.html`.

This is a playable presentation prototype, not the native DAK runtime and not yet frame-data-parity qualified against `dak_potreby_combat`. The browser loop is currently separate JavaScript. The native C17 simulation remains authoritative; a shared WebAssembly/native host adapter, runtime sprite dispatch, arena rendering in the native host, golden gameplay screenshots and browser/native deterministic parity remain release gates.

## Technique runtime and fighter-specific frame data

The sprite-atlas renderer and clip/event API are present in HopeYouRise. Fifteen SVG source atlases are now packaged, but Qt-host SVG loading and sprite selection are not yet connected. No native GPU backend is claimed.

The browser match reads startup/active/recovery frames, damage, hitstun, blockstun, hitstop, chip percentage, pushback and hitbox source geometry from the selected fighter's own `moves` array in `data/fighters.v1.json`. This unifies authored move data between the prototype and project catalogues. The JavaScript tick remains separate from the C17 deterministic core, so actual simulation parity still requires a shared WebAssembly/native adapter and snapshot comparison tests.

### Fighter selection and combat feedback

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## Visual contract

The 15-fighter art bible is machine-readable in `data/fighter-presentation.v1.json`. All 15 source atlases are committed (64 frames each, 960 total), but their live-renderer status remains `not_consumed_by_qt_host`; palette references remain `concept_profile_only`. Reaper policy packs do not implement a second combat world.
