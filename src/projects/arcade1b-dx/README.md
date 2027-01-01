# DAK Arcade Fusion · two native games

Arcade Fusion replaces three separate one-button games and a standalone orbital prototype with two games on one deterministic C11 simulation. This is not a menu containing the old modes: inertia, phase and rhythm now control one orbital system and affect the same evolving state.

## The games

| Game | Integrated gameplay loop | Win condition |
|---|---|---|
| **Aether Relay** | Holding winds tether torque. Releasing converts stored charge into an orbital slingshot. A beat-perfect pulse shifts Solid/Echo phase, strengthens that same trajectory and creates a short shield. Intercept cargo on its matching phase, then carry it through a moving synchronized extraction gate. | Deliver three cargo units without losing the hull. |
| **Rift Warden** | A dedicated arena boss fight. Tether charge shapes the attack path; release slingshots the player around the circular arena. Read the Warden's red telegraph, dodge the active lane, then counter during its exposed-core window with a beat-perfect, phase-matched orbital intercept. The boss escalates through Gravitic Sweep, Rift Core Rupture and Phase Hunt as its health falls. | Land six phase-locked counter-strikes before the hull is destroyed. |

## One fused mechanic, not three adjacent mechanics

- **Pendulum inertia becomes orbital physics.** Tether charge stores energy; release changes orbital speed and radius. It no longer launches a separate pendulum mini-game.
- **Phase shifting becomes a world-interaction rule.** Solid/Echo determines which cargo, gates and vulnerabilities are available. A brief phase slip consumes heat budget and has a cooldown.
- **Rhythm becomes a simulation control signal.** A successful pulse changes phase, extends the chain, strengthens the same orbital slingshot and extends resonant protection. A miss breaks the chain and adds heat.
- **Orbital movement becomes the shared decision space.** Position, speed and radius jointly determine cargo pickup, extraction, evasion and boss hits.

One physical input changes coupled variables in a single simulation instead of switching between legacy rule sets.

## Controls

- **Space / left mouse button** — one action: press, hold and release.
- **P** — pause / resume.
- **R** — restart.

A short tap inside the beat window emits a phase pulse. Holding accumulates tether charge; release converts it into orbital velocity. A sustained hold also triggers a brief phase slip and increases heat. Reaching the heat limit damages the hull and breaks the chain.

Rift Warden is an arena encounter with a 60 Hz deterministic attack schedule. Each boss strike is preceded by a 24-tick warning. Stage 1 cuts the outer orbit, stage 2 ruptures the inner lane, and stage 3 hunts the matching phase. A clean dodge opens a 60-tick counter window; a hit still requires beat timing, the Warden's current phase and a close orbital intercept. The encounter state, telegraph and counter window are simulation-owned, so host frame rate cannot change boss timing.

## Architecture

- src/arcade1b_fusion.c — one deterministic 60 Hz simulation using integer angle units, bounded resources and state validation.
- include/dak/arcade1b/fusion.h — versioned C ABI for both game scenarios.
- projects/arcade1b-dx/native/fused_game_host.cpp — shared native Qt 6 host with two visual configurations.
- tests/test_arcade1b_fusion.c — determinism, coupled-input, range and invalid-input regression tests.

The previous src/arcade1b.c and its public ABI remain available for compatibility. The three old standalone executables are no longer built as user-facing games. The C#/.NET ORBITAL BREACH copy is not claimed as part of the new runtime: its ideas and gameplay loop are being migrated into the native simulation, while the original project remains available as a historical source until separate migration parity is proven.

## Build and test

Requirements: CMake 3.21+, C11/C++17 compilers and Qt 6.4+ Widgets.

~~~sh
cmake -S projects/arcade1b-dx/native -B build/arcade-fusion -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/arcade-fusion --config Release --parallel
ctest --test-dir build/arcade-fusion -C Release --output-on-failure
~~~

Core-only verification without Qt:

~~~sh
cmake -S projects/arcade1b-dx/native -B build/arcade-fusion-core -DDAK_ARCADE1B_BUILD_APPS=OFF -DBUILD_TESTING=ON -DDAK_ARCADE1B_ENABLE_SANITIZERS=ON
cmake --build build/arcade-fusion-core --parallel
ctest --test-dir build/arcade-fusion-core --output-on-failure
~~~

Targets: aether_relay and rift_warden. Each host supports --self-test; the common simulation has its own test target. The RIFT WARDEN state ABI is version 2 and includes the boss stage, incoming attack sector, telegraph countdown, active impact and exposed-core window.

## Migration scope

**Potreby is fully excluded:** its catalogue entry, roster, rules, host and gameplay loop are outside this consolidation and remain untouched.

**Ponble is not considered a built-in DAK game:** its project and external host profile remain separate; there is no verified Illidia launch path. The built-in game library contains exactly two new games plus the excluded Potreby entry.

## Qualification status

Source addition and passing core tests do not establish release readiness. Windows host build, Qt runtime packaging, screenshot regression, real Illidia launch, target-hardware performance and failure recovery require separate gates. Until those gates pass, both games remain in_review and launchable: false.

## Rights and third-party components

No public reuse license is granted for original DAK content. Preserve repository notices. Qt is dynamically linked and remains subject to its own license and applicable notices.
