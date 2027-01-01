# DAK Arcade Fusion · two native games

Arcade Fusion replaces three separate one-button games and a standalone orbital prototype with two games on one deterministic C11 simulation. This is not a menu containing the old modes: inertia, phase and rhythm now control one orbital system and affect the same evolving state.

## The games

| Game | Integrated gameplay loop | Win condition |
|---|---|---|
| **Aether Relay** | Holding winds tether torque. Releasing converts stored charge into an orbital slingshot. A beat-perfect pulse shifts Solid/Echo phase, strengthens that same trajectory and creates a short shield. Intercept cargo on its matching phase, then carry it through a moving synchronized extraction gate. | Deliver three cargo units without losing the hull. |
| **Rift Warden** | Tether charge shapes the attack path. Releasing slingshots the player around the arena; a beat-perfect tap changes phase and binds the pulse to a resonant shield. The Warden takes damage only when beat, phase and orbital angle align. The same trajectory also determines how to evade its attacks. | Land six phase-locked pulse strikes before the hull is destroyed. |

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

## Architecture

- src/arcade1b_fusion.c — one deterministic 60 Hz simulation using integer angle units, bounded resources and state validation.
- include/dak/arcade1b/fusion.h — versioned C ABI for both game scenarios.
- src/projects/arcade1b-dx/native/fused_game_host.cpp — shared native Qt 6 host with two visual configurations.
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

Targets: aether_relay and rift_warden. Each host supports --self-test; the common simulation has its own test target.


## Rift Warden presentation and encounter states

The Rift Warden host uses the same deterministic simulation and the same one-action control contract as Aether Relay. Its visual language is a separate presentation layer:

- A weathered Gothic arena combines warm practical lantern light, wet flagstones, distant arches, rust and verdigris.
- The Warden's six seals unfold as three visual masks: Hogfather (first two seals), Swamp Golem (middle two) and Clockwork Executioner (final two). These are successive forms of one boss, not separate games or altered combat rules.
- Solid and Echo phases keep their gameplay meaning. Amber and rift-violet light identify the active resonance without making the phase ambiguous.
- The next orbital strike is telegraphed on its deterministic impact angle. The warning reads the same attack seed and 36-tick cadence used by the simulation; it does not introduce a second, cosmetic attack schedule.
- The player's orbit trail, tether charge, shield and six seal markers make the coupled movement/rhythm system legible at a glance.

The art direction follows the supplied visual brief: umber, charcoal, bone, oxidized green, forge amber and rift violet; tactile iron and stone; practical firelight against cold atmospheric depth. The Aether Relay palette remains separate from the Warden's mask treatment.

## DAK desktop integration

The native desktop CMake project includes this C11 core and builds `rift_warden` and `aether_relay` beside `dak-desktop`. Illidia resolves only those bundled executable names from the desktop runtime directory and starts them through `QProcess` with an explicit executable path; it does not invoke a shell or elevate privileges. The game catalog remains `launchable: false` until the runtime/package qualification gates below are completed.

From the repository root:

```sh
cmake -S src/desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --target dak-desktop rift_warden aether_relay --parallel
ctest --test-dir build/desktop --output-on-failure
```

A core-only run without Qt remains available:

```sh
cmake -S src/projects/arcade1b-dx/native -B build/arcade-fusion-core -DDAK_ARCADE1B_BUILD_APPS=OFF -DBUILD_TESTING=ON -DDAK_ARCADE1B_ENABLE_SANITIZERS=ON
cmake --build build/arcade-fusion-core --parallel
ctest --test-dir build/arcade-fusion-core --output-on-failure
```

## Migration scope

**Potreby is fully excluded:** its catalogue entry, roster, rules, host and gameplay loop are outside this consolidation and remain untouched.

**Ponble is not considered a built-in DAK game:** its project and external host profile remain separate; there is no verified Illidia launch path. The built-in game library contains exactly two new games plus the excluded Potreby entry.

## Qualification status

Source addition and passing core tests do not establish release readiness. Windows host build, Qt runtime packaging, screenshot regression, real Illidia launch, target-hardware performance and failure recovery require separate gates. Until those gates pass, both games remain in_review and launchable: false.

## Rights and third-party components

No public reuse license is granted for original DAK content. Preserve repository notices. Qt is dynamically linked and remains subject to its own license and applicable notices.
