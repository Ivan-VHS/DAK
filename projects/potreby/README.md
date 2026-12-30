# Potreby — deterministic combat module

Potreby is a DAK-owned fighting-game module. Its playable roster contains **exactly 15 independent fighters**. Every fighter inherits the same forty-source combat toolkit with personal mastery ratings, frame data, signature and counterplay. The forty archived source profiles are not selectable slots; there are no pair or duo characters. Canonical source location: `projects/potreby/`.

## Implemented in this increment

- C17 fixed-step 60 Hz combat runtime linked to the DAK Game Engine.
- Bounded input buffer, deterministic state transitions, hit/hurt/push geometry, hit/block handling and round adjudication.
- Seeded PCG32 random stream included in the deterministic state digest.
- Host-step counter and Q16.16 previous/current position interpolation; interpolated coordinates are presentation-only and never feed the simulation.
- Caller-owned `.rpl` recording and playback with input-event ordering, per-step state-digest comparison, versioned little-endian serialization and CRC32 corruption detection.
- Strict fifteen-fighter roster, shared forty-technique arsenal and asset/host manifests.
- Every one of the fifteen fighters inherits all forty techniques with character-specific mastery.
- Native roster enumeration (`potreby_fighter_count()` / `potreby_fighter_at()`). The active match still has two simultaneous player slots.
- CMake install rules and a `.pak` + SHA-256 package target.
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

## Assets and DAK integration

The asset manifest now contains 15 unique transparent pixel-art SVG atlases with **64 frames per fighter (4× the previous 16)**, for 960 frames total. Each 8×8 atlas contains seven clips: idle (8), walk (8), punch (12), kick (12), guard (8), hit reaction (8) and signature special (8). Per-fighter clip timing, movement/strike/guard style, palette and feet-centre pivot are registered in `assets/assets.v1.json`. Gameplay hitboxes remain independent. The SVGs and browser preview are ready as source assets; native host playback and frame-data visual regression remain integration gates.

The six-recording Chiptune Voice Pack v2 contains 159 one-shots across all 15 roster slots. The Qt host loads each fighter's WAV directory and randomly alternates clips without repeating the immediately previous take. Voice playback remains presentation-only: it never changes combat state, frame timing, PRNG state, or replay digests. Import the pack with `python projects/potreby/tools/import_chiptune_voice_pack.py --pack /path/to/Potreby_GameReady_16bit_Voices_v2.zip`. The importer validates PCM format and maps C01–C15 to canonical fighter IDs. See [Roster and Audio v2](docs/ROSTER_AUDIO_V1.md) and `data/fighters.v1.json`.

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

- Native renderer consumption of the new 15 SVG atlases, frame-by-frame screenshot regression, and additional hit-reaction / KO / intro / victory clips.
- Host animation/camera/audio consumption of procedural mood, rhythm and transition metadata, with screenshot regression.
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

The browser host validates the complete forty-technique catalogue and each fighter's exact 40/40 inheritance. The in-game archive displays each technique family and the fighter's individual mastery. A bounded event layer connects the inherited systems to attack startup, defense, blocks, confirmed hits, whiffs and passive windows; per-technique cooldowns prevent repeated free procs.

The browser match reads startup/active/recovery frames, damage, hitstun, blockstun, hitstop, chip percentage, pushback and hitbox source geometry from the selected fighter's own `moves` array in `data/fighters.v1.json`. This unifies authored move data between the prototype and project catalogues. The JavaScript tick remains separate from the C17 deterministic core, so actual simulation parity still requires a shared WebAssembly/native adapter and snapshot comparison tests.

### Fighter selection and combat feedback

The setup screen includes a portrait-backed gallery for the exact fifteen fighters, independent P1 and P2/CPU slots and a live arena preview. Match HUD portraits use the source atlas; locally synthesized WebAudio cues can be muted.

The browser host now resolves contact using a two-dimensional intersection between the selected move's authored hitbox and the opponent's hurtbox. Both players' guard intent is prepared before either fighter advances; KO and trade decisions happen after both fighter steps so committed attacks can trade on the same frame. Restart clears the round's hitstop, shake, flash and transient effects.

### Browser regression

CI includes a dedicated Playwright/Chromium smoke test. It serves the repository locally, verifies the fifteen-card selector and forty-technique archive, starts a local-versus match, checks pause and sound controls, and captures `build-artifacts/potreby-browser-match.png` as the `potreby-browser-match` workflow artifact. A configured test is not reported as passed until the corresponding workflow run returns a successful conclusion.

### Neon-dojo arena implementation

The Neon Dock concept is now a live arena renderer with a torii silhouette, central DAK sign, warm lanterns, sakura branches, frame-driven deterministic petals and reflective floor strips. It is selectable in the playable host rather than remaining a standalone concept image.


### Individual command inputs and offline browser host

The playable arena reads each fighter's own `signature_input` and `desperation_input` from the canonical roster. Command tokens are `P` (punch), `K` (kick) and `G` (guard), matched inside the roster's 12-frame input window. A signature consumes 60 meter; a desperation consumes the full 100 meter and is only accepted at 25% health or lower. The two command strings are unique per fighter profile and appear below each fighter's name in the match HUD.

A root-scoped service worker caches only the Potreby launcher, Fighter Lab, manifest/icon, canonical fighter/arena/arsenal/asset data and the fifteen SVG atlases. It does not cache or intercept unrelated DAK resources. A local HTTP(S) host is required for the first load and service-worker installation; after the cache is warm, the game can be relaunched offline on the same origin.

Potreby now consumes more than the HopeYouRise CPU policy: the native C17 HYR world runtime, fixed-step accumulator, generation-checked entities, Q16.16 transforms, AABB broad-phase, canonical world hash, ARGB software fallback renderer, nearest-neighbour sprite-atlas renderer and deterministic animation clip player.

The separate `dak_potreby_hyr_engine` target projects the two authoritative Potreby fighters into a HYR world for clock budgeting, diagnostics and rendering. Potreby remains the combat authority; HYR collision pairs are broad-phase evidence only and never confirm hits or apply damage.

See [HopeYouRise engine integration](docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md). Build and test both HYR targets with `dak_potreby_hyr_ai_tests` and `dak_potreby_hyr_engine_tests`.


## Gameplay RPR Pack v1

New Reaper policies for HopeYouRise action admission, AXIS-7/LOOM-3 semantic animation clips and local replay validation are documented in docs/GAMEPLAY_RPR_PACK_V1.md. Potreby remains the sole combat/world authority and remains offline-only.
