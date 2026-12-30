# TRI//SHIFT

**One game. Three equal worlds. One button.**

TRI//SHIFT combines the full design pillars of ORBITAL RAGE, NEON OVERDRIVE and CIRKUS ZERO into one endless survival run. The player never selects a mode and never leaves the run. Every 18 seconds the world transforms to the next act; all three acts share the same score, three-hit health pool, combo and local best record.

| Act | Preserved gameplay | The one action |
|---|---|---|
| ORBIT | Auto-orbiting ship, radial volley, meteor waves and multi-hit boss cores | Pulse to destroy the incoming core before the ring closes |
| OVERDRIVE | Endless three-lane highway, automatic speed, traffic gates and drift bonus | Pulse to move one lane clockwise |
| CIRKUS | Circus canopy, high-wire hazards, rebounds and gravity physics | Pulse to invert gravity |

Each act is exactly 1,080 simulation ticks (18 seconds at 60 Hz). A full circuit is 54 seconds. The core action is always a rising button edge; holding the button never repeats the action.

## Architecture

- `../../../desktop-native/src/triad_arcade_rules.cpp` — deterministic native host implementation of the Reaper-authored rules.
- `triad_shift.rpr` — source-level canonical rule contract, state validator and Graphics Minimums scene contract.
- `../../../desktop-native/src/triad_arcade_window.cpp` — Qt 6 native presentation, input and fixed-tick host.
- `../../../catalogs/games.v1.json` — built-in Illidia catalogue entry.
- `../../../desktop-native/src/native_apps.cpp` — explicit, built-in-only launch route from DAK Gaming Center.

No browser surface, HTML/CSS/JavaScript runtime, network service or third-party executable is introduced. Best score stays in the local DAK desktop settings. The game does not collect telemetry or change host performance settings.

## Build and verify

The DAK desktop CMake target includes the native host and a deterministic rules test. Build the desktop as documented in `desktop-native/CMakeLists.txt`, then run CTest. Reaper reference runtime checks are also supplied in `tests/triad_shift_game.rpr`.

The current graphics are drawn procedurally by the native Qt painter. They are not pre-rendered screenshots or GPU shader claims. The native Qt host is the execution path; Reaper remains the source-language rules contract.
