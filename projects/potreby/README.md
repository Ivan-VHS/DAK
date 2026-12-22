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

## Assets and DAK integration

The asset manifest declares the two logical sprite keys and the 2–4 px atlas-padding, feet-center pivot, and 16–32-color palette constraints. No approved Ivan/Mora sprite sources were present, so both entries remain `awaiting_source_art`; no artwork has been fabricated.

The DAK app manifest declares the host module ABI, system/user-data locations, host capabilities, `.rpl` association, foreground scheduling hint and desired atomic-slot update metadata. The current repository does not expose a DAK shell registrar or standalone game-window API. This is a validated host contract, not a claim that the OS has already registered or launched Potreby. The host must implement manifest consumption, window lifecycle, controller polling, rendering, audio playback and atomic activation/rollback. `.fmod` and `.fpal` are not registered before their safe importers exist.

## HopeYouRise presentation bridge v1

Potreby vendors the pinned HopeYouRise v1 CPU sprite renderer from Reaper and
connects it through \`dak_potreby_hyr_presentation\`. The bridge consumes
\`PotrebyMatchSnapshot\` values and maps the existing Potreby states to seven
animation slots: idle, walk, light, heavy, special, guard and hit reaction.

The Potreby C17 match remains the sole authority for its 60 Hz frame clock,
position, input, hitboxes, damage, rounds and replay. The adapter interpolates
only for drawing; it does not write back to combat state or create a second
HopeYouRise combat world. Animation advances from \`frame_index\`, so Potreby's
hitstop also freezes animation.

The renderer accepts caller-owned straight-alpha ARGB8888 atlases and a
caller-owned destination surface. It performs bounded CPU pixel rendering and
does not access the filesystem, network, audio devices or window system.
Potreby's offline package includes the static presentation library and the
versioned integration manifest. Build and test it with:

\`\`\`sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DBUILD_TESTING=ON
cmake --build build --target dak_potreby_combat_tests dak_potreby_hyr_presentation_tests potreby-package
ctest --test-dir build --output-on-failure -R "dak-potreby-combat|dak-potreby-hyr-presentation"
\`\`\`

**Integration boundary:** the adapter and CPU renderer are present and have a
dedicated native regression target. The existing Potreby application host does
not yet decode the shipped SVG atlases into ARGB8888 or invoke this bridge in
its live window render loop. Native screenshot parity, authored frame catalogs,
and an effect/audio event router remain separate release gates. The v1 bridge
therefore rejects animation clips containing frame-event flags rather than
silently dropping their effects. The runtime is fully offline; no online mode,
matchmaking or server dependency is added.

Source pin and ownership details: [integration/UPSTREAM.md](integration/UPSTREAM.md).

## Remaining release gates

- Approved Ivan and Mora sprite art, animation frame data, atlas packing, LUT palettes and visual regression.
- Host animation/camera/audio consumption of procedural mood, rhythm and transition metadata, with screenshot regression.
- Production authored Hand/Leg/Guard/Footwork/Breath catalogues per fighter and the final AI decision policy.
- Actual DAK shell registrar and playable window host consuming the manifest.
- Jump/gravity, throws/parry and rollback networking against reviewed combat specifications.
- Full remote CI, 500 seeded soak rounds, allocation instrumentation and p99 frametime qualification on target hardware.
- Controller hotplug, resolution/focus transitions, audio playback and package update/rollback integration tests.
- Matchup and frame-data review of provisional v1 values.
