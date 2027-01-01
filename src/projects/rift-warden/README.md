# RIFT WARDEN — The Last Duel at the Rift

RIFT WARDEN is a fixed-arena 3D boss duel developed as a DAK game, using the HopeYouRise engine and Reaper gameplay policy.

> Stand Your Ground. Master the Timing. Break the Warden.

## Current implementation status

The first committed slice contains the deterministic 120 Hz Fixed Duel combat core, locked root anchors, bounded three-frame input buffering, body-motion pose channels, defense timing, three boss phases, multi-hit sequences, adaptive timing, rage, combo startup and state hashing.

The DAK project currently has headless combat code and tests. A production-quality 3D desktop renderer, production character/arena assets, full animation rigs, audio content integration, cinematic camera implementation, menus and release packages are separate milestones and are not claimed as complete.

## Architecture

- **DAK** owns the game application, host lifecycle, input devices, platform integration, rendering presentation and packaging.
- **HopeYouRise** supplies reusable deterministic runtime primitives, combat/AI/animation/event systems, 3D geometry and rasterization. The game owns its boss, attack data and damage rules.
- **Reaper** validates configuration, attack windows and action-admission rules. It is not the authority for damage or simulation outcomes.
- **VentuSample** owns original audio production and processed source assets. No other repository receives an audio engine or DSP module.

## Fixed Duel invariants

| Property | Value |
| --- | --- |
| Player root | (0, 0, 0) m |
| Boss root | (0, 0, -4.5) m |
| Simulation | 120 Hz |
| Input queue | 3 frames |
| Perfect parry | 140 ms |
| Normal parry | 220 ms |
| Perfect shift | 150 ms |
| Counter window | 450–650 ms after perfect defense |
| Character translation | Disabled |
| Dodge | Torso, shoulders, head and weight-shift pose channels |

WASD adjusts a bounded stance/spacing bias only. It never changes either world-space root. Mouse defaults are primary Strike and secondary Parry; Shift performs the contextual Shift action. Space is deliberately left unbound until the control feel test.

## Build and test the headless combat slice

Requirements: CMake 3.20+, C17 compiler, Git, and network access for the pinned HopeYouRise checkout.

From the DAK repository root:

~~~sh
cmake -S src/projects/rift-warden -B build/rift-warden -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/rift-warden --parallel
ctest --test-dir build/rift-warden --output-on-failure
~~~

To build the duel core without fetching HopeYouRise:

~~~sh
cmake -S src/projects/rift-warden -B build/rift-warden-core -DRW_FETCH_HOPE_YOU_RISE=OFF -DBUILD_TESTING=ON
cmake --build build/rift-warden-core --parallel
ctest --test-dir build/rift-warden-core --output-on-failure
~~~

## Data profiles

- data/combat-profile.v1.json — simulation invariants, timings and action priorities.
- data/boss-attacks.v1.json — phase and attack design data.
- data/arena.v1.json — Court of Unfinished Stories layout and atmosphere.
- data/input-profile.v1.json — default mouse/keyboard bindings and reserved Space key.

The current C core has the canonical timing defaults compiled in; loading and schema-validating the external JSON profiles is the next integration step.

## Design pillars

1. Readable tells always precede attack resolution.
2. Boss damage is applied only by the game combat authority, never by presentation effects.
3. Camera, animation, audio and VFX consume confirmed events; they cannot alter simulation state.
4. Perfect defense must create a fair, reachable counter opportunity.
5. Deterministic tick simulation is independent of rendering frame rate.
