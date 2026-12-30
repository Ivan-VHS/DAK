# DAK Dual Game Fusion Audit — 2026-12-30

## Decision

Consolidate the built-in arcade portfolio into exactly two new titles:

1. **Aether Relay** — orbital extraction built from coupled momentum, tether charge, phase and beat timing.
2. **Rift Warden** — orbital boss combat using the same coupled simulation, with phase-locked attacks and trajectory-based evasion.

**Potreby is explicitly excluded.** Its catalogue entry, fighter roster, combat policy, source, host, art pipeline and gameplay remain separate and are not migrated by this work.

This is a source and integration change, not a release-readiness claim. Both new catalogue entries remain in_review and launchable: false until the host, visual, launcher and hardware gates pass.

## Inventory and classification

The existing built-in catalogue had six entries:

| Existing entry | Evidence in the DAK tree | Disposition |
|---|---|---|
| Potreby | Dedicated game project, native C++ host, separate Reaper combat rules and its own preview/assets | Explicitly excluded; untouched |
| Pendulum Latch DX | C11 Arcade1B mode and one-button Qt host | Its inertia/charge/brake behavior is absorbed into the shared orbital model |
| Phase Shift DX | C11 Arcade1B mode and one-button Qt host | Solid/Echo switching, ghost phase and resonance protection become world rules shared by both new titles |
| Pulse Vault DX | C11 Arcade1B mode and one-button Qt host | Beat windows, chain, lockout and Master Lock concepts become the shared pulse/phase control |
| ORBITAL BREACH | Standalone C#/.NET 10 simulation, eight-slot action plan, orbit/tether/shield/cargo/extraction and OBR1 replay | Its orbital movement, tether, heat, cargo, extraction and boss loop are re-expressed in the new C11 simulation |
| Ponble | Project README and Linux X11 host profile; no verified DAK/Illidia launch path. A Reaper source snapshot also contains a pure combat-policy module (P/K/G/F/D/R, stamina, Perfect Guard, anti-spam, Overdrive, finisher and Desperation predicates), but it is policy data rather than the native game/runtime. | Remains an external project; its unverified combat policy is not presented as a playable DAK subsystem or silently attributed to either new title |

The three Arcade1B games already shared a C11 deterministic core, but were still emitted as three separate applications with independent hazard/presentation clocks. ORBITAL BREACH lived in a separate managed simulation. Combining catalogue rows alone would not produce the requested gameplay fusion.

The Reaper snapshot also contains HopeYouRise gameplay/engine sources and DAK has a HYR host bridge. The inspected game catalogue does not identify HYR as a separate built-in title; it is an engine/bridge workload, while the vendor copy under Potreby is excluded with Potreby. The DAK Game Engine Core remains a separate, partial user-space substrate. This change does not claim a complete kernel game runtime, GPU backend, process/session manager, package installer or compatibility runtime. Reuse the existing engine and host boundaries rather than adding another ECS, renderer or scheduler.

## Fused design

### Aether Relay

Aether Relay turns the original actions into one chain of cause and effect:

1. Holding the action charges tether torque and adds thermal load.
2. Releasing converts the stored charge into orbital speed and changes the flight radius. The old pendulum inertia is now the motion model for the same player and world.
3. A beat-perfect press extends the pulse chain, toggles Solid/Echo phase, strengthens the same trajectory and extends a short resonant shield.
4. The phase now determines whether the player can intercept a cargo body and whether an extraction gate is currently receptive.
5. Cargo delivery consumes part of the pulse chain. Missing a beat breaks the chain and raises heat; collision risk comes from the same orbital state.

The objective is to deliver three cargo units while managing orbit, phase, chain, heat and hull integrity. There is no separate pendulum stage, phase-switch stage or rhythm-lock mini-game.

### Rift Warden

Rift Warden uses the same physical and input model, but makes its state space adversarial:

1. Tether charge shapes an attack trajectory; release launches the player along that trajectory.
2. Beat-perfect pulses change phase and build the same resonance chain/shield used by Aether Relay.
3. The Warden moves around the orbit and changes its vulnerable phase.
4. Damage is accepted only when the pulse window, player phase and angular intercept coincide.
5. The same orbit is also the player's evasive route; heat overload damages the hull and breaks the chain.

The objective is to land six phase-locked strikes before the hull fails. This is not a boss arena with three old arcade modes attached: timing changes the physical path and the path controls both attack and defence.

## Shared simulation contract

- **Owner:** DAK.
- **Implementation:** C11, native user-space library.
- **Tick:** fixed 60 Hz; every step accepts exactly one tick.
- **Input:** one action with explicit pressed-edge and held state; host gathers device edges and releases.
- **State:** caller-owned fixed-size structure with ABI version, seeded starting state, monotonic tick, bounded heat/charge/hull, phase, shield, pulse chain, objective state and orbital parameters.
- **Determinism:** integer angle units, seeded event placement and canonical state digest; no wall clock or host rendering state enters the simulation.
- **Failure behavior:** invalid input, non-unit tick, reserved bits, ABI mismatch and invalid state are rejected at the simulation boundary.
- **Presentation:** one shared native Qt 6 host source, with two data-selected game identities and different objectives/visual cues.
- **Compatibility:** existing dak_arcade1b_* ABI and src/arcade1b.c remain intact for known consumers. The old three standalone applications are no longer the user-facing build targets.

The simulation is intentionally small and bounded. It does not claim production physics, a full collision solver, GPU rendering, online multiplayer, anti-cheat or a kernel-resident game loop.

## Changes in this consolidation

- Added include/dak/arcade1b/fusion.h and src/arcade1b_fusion.c.
- Added tests/test_arcade1b_fusion.c for deterministic seeded runs, shared input coupling, range invariants, ABI rejection and invalid tick/input cases.
- Added projects/arcade1b-dx/native/fused_game_host.cpp.
- Updated the Arcade1B CMake project to build aether_relay and rift_warden; retained the previous C11 library/ABI targets.
- Updated projects/arcade1b-dx/release/quick-games.v1.json to list only the two fused titles.
- Updated the built-in catalogs/games.v1.json to keep Potreby unchanged and replace the other built-in entries with Aether Relay and Rift Warden. Ponble remains outside the built-in catalogue.
- Updated the native catalogue regression test to require Potreby plus exactly two fused entries, and reject stale standalone IDs.
- Updated the Windows workflow to build, smoke-test and package two native targets.
- Updated the Russian and English Arcade Fusion documentation.

## Verification status and release gates

Source, schema and tests are added, but this audit does not mark them as locally compiled or passed. A container-side build was not possible because the runtime could not resolve github.com, and the editing environment does not have Qt or the .NET SDK installed. The branch workflow is the intended executable verification path.

Required gates before either catalogue entry can become launchable:

1. C11 core tests and sanitizer runs (ASan/UBSan) pass on the exact branch head.
2. Native Qt 6 Windows builds and both offscreen host smoke tests pass.
3. Two release bundles contain their Qt runtime, README, third-party notices and SHA-256 sidecar.
4. Gameplay screenshot baselines cover title, active play, pulse hit/miss, heat overload, pause, win and loss across supported viewport scales.
5. Input focus loss/recovery, keyboard and pointer edge handling, pause/restart and deterministic replay fixtures are verified.
6. Illidia integration has a real, consented launch adapter, process lifecycle and result reporting. A catalogue entry alone is not a launch path.
7. Target hardware frame-time, memory use, failure recovery and package rollback evidence is recorded.

Until those gates pass, both new games stay in_review with launchable: false.

## Explicit non-goals

- No changes to Potreby.
- No claim that Ponble has been absorbed; its native game source remains an external artifact, and the available Reaper combat module is a policy-only snapshot rather than a qualified native runtime. No Ponble-specific stamina or character values are invented or folded into these two games.
- No separate HopeYouRise game is added: the inspected DAK evidence is an engine/bridge integration, not a qualified built-in game, and Potreby's vendored copy is excluded.
- No deletion of original C# ORBITAL BREACH source during this step. It remains a migration reference until parity evidence justifies a separately reviewed retirement.
- No merge of these changes into main without review and green gates.
