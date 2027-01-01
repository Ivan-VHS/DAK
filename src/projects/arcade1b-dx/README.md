# DAK Arcade Fusion · two native games

DAK Arcade Fusion delivers two native games through one build, test and packaging pipeline. Aether Relay keeps its deterministic orbital C11 simulation. RIFT WARDEN is a separate medieval-fantasy arena boss fight with its own deterministic melee-combat core; the games do not share combat rules or simulation state.

## The games

| Game | Integrated gameplay loop | Win condition |
|---|---|---|
| **Aether Relay** | Holding winds tether torque. Releasing converts stored charge into an orbital slingshot. A beat-perfect pulse shifts Solid/Echo phase, strengthens that same trajectory and creates a short shield. Intercept cargo on its matching phase, then carry it through a moving synchronized extraction gate. | Deliver three cargo units without losing the hull. |
| **Rift Warden** | A medieval-fantasy arena boss fight built around close-quarters steel. Choose a longsword, war axe, mace or spear; manage stamina across light and heavy attacks, guard, timed parries and evasive rolls. Read the Warden's weapon telegraphs, break its posture and punish the recovery. Three escalating forms — the Gatekeeper, Ashen Knight and Riftbound — change attack pace and pressure. The tonal coordinates are Fable-like storybook adventure, the user's «Драк» reference and wry Pratchett-like fantasy humour, without borrowing characters or plots. | Defeat the Warden through measured melee combat before your vigour is gone. |

## Separate mechanics, shared delivery

- **Aether Relay** retains its orbital one-button loop: tether charge, release velocity, Solid/Echo phase, pulse rhythm, cargo interception and extraction.
- **RIFT WARDEN** has an independent melee ruleset: weapon profiles, attack wind-up/active/recovery, facing and range checks, stamina economy, guard, parry timing, dodge invulnerability, posture break and boss recovery windows.
- The two simulations have separate public C ABIs and state digests. The native build and release pipeline is shared; gameplay state is not.
- The retired orbital RIFT WARDEN branch is no longer a selectable game or supported runtime path.

## Controls

**Aether Relay**
- **Space / left mouse button** — press, hold and release to pulse and sling.
- **P** — pause / resume.
- **R** — restart.

**RIFT WARDEN**
- **WASD** — move around the arena.
- **J / K** — light / heavy melee attack.
- **L** — hold guard; **I** — timed parry.
- **Space** — evasive roll.
- **1 / 2 / 3 / 4** — longsword / war axe / mace / spear.
- **P / R** — pause / restart.

The Warden's red telegraph is a readable wind-up, not a rhythm prompt. Parry during the active window, roll clear of the weapon lane or hold guard if stamina permits. Clean defence and posture breaks expose the boss for a punish; taking a hit does not grant a free counter.

## Architecture

- `src/arcade1b_fusion.c` — deterministic 60 Hz Aether Relay simulation.
- `include/dak/arcade1b/fusion.h` — versioned Aether Relay ABI; the old RIFT enum value is reserved.
- `src/rift_warden.c` — independent deterministic 60 Hz medieval melee simulation.
- `include/dak/rift_warden/rift_warden.h` — RIFT WARDEN weapon, input, boss-stage and combat-state ABI.
- `projects/arcade1b-dx/native/fused_game_host.cpp` — Aether Relay Qt 6 host.
- `projects/arcade1b-dx/native/rift_warden_host.cpp` — RIFT WARDEN's own Qt 6 arena host.
- `tests/test_arcade1b_fusion.c` and `tests/test_rift_warden.c` — independent regression suites.

The old public `src/arcade1b.c` ABI remains available for compatibility. RIFT WARDEN no longer runs on the orbital fusion state or displays the Aether Relay host.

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

Targets: `aether_relay` and `rift_warden`. Both hosts support `--self-test`. Aether Relay fusion and RIFT WARDEN melee have separate CTest targets; the latter checks weapon profiles, parry, guard, dodge, boss telegraphs and three-stage progression.

## Migration scope

**Potreby is fully excluded:** its catalogue entry, roster, rules, host and gameplay loop are outside this consolidation and remain untouched.

**Ponble is not considered a built-in DAK game:** its project and external host profile remain separate; there is no verified Illidia launch path. The built-in game library contains exactly two new games plus the excluded Potreby entry.

## Qualification status

Source addition and passing core tests do not establish release readiness. Windows host build, Qt runtime packaging, screenshot regression, real Illidia launch, target-hardware performance and failure recovery require separate gates. Until those gates pass, both games remain in_review and launchable: false.

## Rights and third-party components

No public reuse license is granted for original DAK content. Preserve repository notices. Qt is dynamically linked and remains subject to its own license and applicable notices.
