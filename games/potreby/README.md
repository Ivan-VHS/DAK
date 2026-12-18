# Potreby — combat core v1

Potreby is a DAK-owned 2D fighting-game module. The initial selectable roster is intentionally limited to **Ivan** and **Mora**.

## Implemented

- Deterministic 60 Hz simulation with integer frame counters.
- Explicit `Idle`, `Startup`, `Active`, `Recovery`, `Hitstun`, `Blockstun` and `KO` fighter states.
- Separate hurtbox, pushbox and hitbox geometry; facing-aware hitbox mirroring and deterministic pushbox separation.
- Light, heavy and special move definitions for Ivan and Mora.
- A bounded 16-entry input buffer with a 12-frame expiry window and monotonic input sequence checks.
- Hit/block resolution, chip damage that cannot KO, hitstop, combo proration, pushback, health, round timer, best-of-three score and double-KO/time-over adjudication.
- Render-snapshot publication through the existing DAK Game Engine Core. The host supplies opaque sprite asset IDs; this module does not treat paths or pointers as resource identities.
- A deterministic non-cryptographic state digest for repeatability tests. It is not an anti-cheat or integrity proof.

## Build and test

From the DAK repository root:

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_potreby_combat_tests --parallel
ctest --test-dir build --output-on-failure -R dak-potreby-combat
```

Roster/schema check:

```sh
python -m unittest tests.test_potreby_roster -v
```

Reaper policy checks:

```sh
PYTHONPATH=projects/reaper python -m reaper --check games/potreby/policy/combat_policy.rpr
PYTHONPATH=projects/reaper python -m reaper --check games/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper games/potreby/policy/combat_policy_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm games/potreby/policy/combat_policy_tests.rpr
```

## Host integration boundary

The module owns simulation and combat rules, not a kernel service, GPU backend, audio device path or anti-cheat. A host creates two caller-owned `DakGameEntity` instances and calls `potreby_match_publish_render_snapshot()` after each simulation step. It supplies the opaque asset IDs resolved from `sprite_key` values in `data/fighters.v1.json`.

No fighter artwork or sprite atlas was included with this code increment. The manifest reserves logical sprite keys; the renderer must resolve them to licensed/owned assets. The numeric balance values in v1 are an initial playable baseline and remain subject to frame-data and matchup review.

## Current limits

No animation graph, jump/gravity, throws, parry, rollback networking, replay recorder, audio playback, packaged asset loader or standalone window is claimed by this increment. These are separate gates, not silently simulated capabilities.
