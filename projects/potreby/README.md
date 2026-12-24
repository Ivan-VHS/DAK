# Potreby — deterministic combat module

Potreby is a DAK-owned offline fighting-game module with a **15-fighter selectable roster** and two simultaneous match slots. Canonical source location: `projects/potreby/`.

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
cmake --build build --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package --parallel
ctest --test-dir build --output-on-failure -R "dak-game-engine-core|dak-potreby-combat|dak-potreby-round-director"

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

## Reaper eight-cell combat and BO3 reference loop

The Reaper source in `policy/match_cycle_v1.rpr` now provides a deterministic, executable match loop over two independently selected eight-cell plans. Each cell selects exactly one action: hand attack, leg attack or guard/footwork. The reference simulation runs at 60 Hz, moves both fighters continuously, performs authored hops with gravity, and confirms an attack only when the fighters' body rectangles overlap. A distant active strike cannot deal damage. Guard resolves a touching strike as a block with bounded chip damage.

The same module runs a timed round, resolves KO or timer expiry by remaining HP (equal HP is a draw), tracks current and best confirmed-hit streaks, and runs a maximum-three-round BO3 match. Draws consume a round but do not award a win; the match ends early when a fighter reaches two round wins. Match-best streaks and the round summaries are retained.

Replay payloads are versioned and contain both eight-cell plans, seed, timer, round summaries, match counters and a deterministic two-lane modular digest. `potreby_match_replay_verify()` re-simulates the match and rejects a modified summary or digest. This digest is an integrity/regression check, **not** a cryptographic signature or anti-cheat mechanism, and the Reaper replay payload is not the native serialized `.rpl` file format. Each round summary also exposes the remaining timer frames for the host HUD.

Run the acceptance tests in both Reaper execution engines:

```sh
PYTHONPATH=projects/reaper python -m reaper --check projects/potreby/policy/match_cycle_v1.rpr
PYTHONPATH=projects/reaper python -m reaper --steps 5000000 projects/potreby/policy/match_cycle_v1_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --steps 5000000 --engine vm projects/potreby/policy/match_cycle_v1_tests.rpr
```

Run the full 99-second-per-round demonstration and replay verification:

```sh
PYTHONPATH=projects/reaper python -m reaper --steps 40000000 projects/potreby/policy/match_demo.rpr
```

This `.rpr` module is the deterministic Reaper reference simulation and replay conformance layer. The native C17 host remains a separate runtime/presentation integration boundary; this change does not claim that the Qt renderer or native host input adapter has already been switched to the Reaper loop.

## Replay contract

The recorder uses caller-provided fixed-capacity storage. The host calls `potreby_replay_record_input()` after every accepted input sample, `potreby_replay_record_step()` after every successful host step (including hitstop), and `potreby_replay_record_round_transition()` immediately after a successful round transition. Playback replays the exact ordered input events and checks the deterministic digest after each step. The `.rpl` file is versioned, little-endian and CRC32 checked. CRC32 detects accidental corruption; it is not an authenticity mechanism. The match digest is regression evidence, not an anti-cheat signature.

The procedural director exposes a stable plan digest, but the `.rpl` v1 event format has not yet been extended with director-decision events. Hosts must not describe those events as recorded until that format extension is implemented.

## Roster, audio and assets

The canonical roster is Kade, Nyra, Blaise, Vexa, Axiom, Bront, Nox, Cipher, Sable, Lynx, Rhea, Kestrel, Grom, Jett and Rask. `POTREBY_ROSTER_COUNT` is 15; `POTREBY_FIGHTER_COUNT` remains 2 because a match still contains two fighters. The native host opens on a keyboard-driven 15-fighter select screen.

The uploaded `16-Bit Grunts.wav` source was split and pitch-shaped into 15 distinct short PCM-16 mono voice effects. The Qt host plays the selected fighter's voice when an attack becomes active and when that fighter enters hitstun, blockstun or KO. Sound playback is presentation-only and never changes combat state, frame timing or replay digests. See [Roster and Audio v1](docs/ROSTER_AUDIO_V1.md), `data/fighters.v1.json`, `data/fighter-art-index.v1.json` and `assets/audio/voice-bank.v1.json`.

The asset manifest declares all 15 logical sprite keys and the 2–4 px atlas-padding, feet-center pivot, and 16–32-color palette constraints. The roster artwork exists as concept references in the Library; production sprite atlases and animation frames are not yet bundled, so the 15 sprite entries remain `awaiting_source_art`.

The Duck app manifest declares the host module ABI, system/user-data locations, host capabilities, `.rpl` association, foreground scheduling hint and desired atomic-slot update metadata. The current repository does not expose a Duck shell registrar or standalone game-window API. This is a validated host contract, not a claim that the OS has already registered or launched Potreby. The host must implement manifest consumption, window lifecycle, controller polling, rendering, audio playback and atomic activation/rollback. `.fmod` and `.fpal` are not registered before their safe importers exist.

## Remaining release gates

- Approved 15-fighter sprite art, animation frame data, atlas packing, LUT palettes and visual regression.
- Host animation/camera consumption of procedural mood, rhythm and transition metadata, with screenshot regression.
- Production authored Hand/Leg/Guard/Footwork/Breath catalogues per fighter and the final AI decision policy.
- Actual Duck shell registrar and playable window host consuming the manifest.
- Jump/gravity, throws/parry and rollback networking against reviewed combat specifications.
- Full remote CI, 500 seeded soak rounds, allocation instrumentation and p99 frametime qualification on target hardware.
- Controller hotplug, resolution/focus transitions, audio playback and package update/rollback integration tests.
- Matchup and frame-data review of provisional v1 values.


## HopeYouRise engine stack

Potreby uses HopeYouRise as a native C17 game-engine technology stack, not only as a CPU decision policy. Integrated modules include the fixed-step clock, generation-checked entity world, Q16.16 transforms, layer-masked AABB broad-phase, canonical world hash, ARGB8888 software renderer, sprite-atlas renderer and deterministic animation clip/event player.

The separate `dak_potreby_hyr_engine` library synchronizes Potreby's two authoritative fighters into a HYR world for presentation and diagnostics. Potreby remains the sole owner of combat simulation and hit confirmation; HYR AABB pairs never confirm hits or apply damage.

The new `potreby_native` Qt 6 host uses the HYR tick budget, processes each due step through Potreby's combat runtime and displays the HYR software-rendered stage. Press **C** to switch player two between a local human and the HopeYouRise Duelist CPU. The game remains fully offline.

The sprite-atlas renderer and clip/event API are connected, but approved fighter atlases and host-side art selection are not yet packaged. No native GPU backend is claimed.

See [HopeYouRise engine integration](docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md).

To build the native host, install Qt 6 Widgets and a C++17 compiler, then run from the DAK repository root:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## C# impact presentation companion

A separate .NET 10 module is supplied in `projects/potreby/csharp/`. It turns impacts already confirmed by the native combat resolver into deterministic animation, VFX, camera, audio and haptics cue packets. C17/Reaper retain ownership of hit confirmation, damage, stun, hit-stop timing and replay state. The current Qt host still needs a native confirmed-impact event adapter and an `IPotrebyPresentationSink` implementation before these cues execute in the running game.

The source and 100-item requirement traceability are stored in the SHA-256-pinned archive `csharp/potreby-csharp-presentation-v1.tar.gz.b64`. The dedicated workflow verifies the archive, extracts it, builds with .NET 10 and runs the smoke tests. The 8192 px value is a source-texture ceiling, not a claim of an operational 8K framebuffer; the current HYR renderer remains a 2D software/pixel-art backend.
