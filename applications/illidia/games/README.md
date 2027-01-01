# TRI//SHIFT

**One game. Three equal mechanics. One simultaneous pulse.**

TRI//SHIFT is not a rotation of three separate modes. It is one fused survival arena in which **Orbit, Overdrive and Circus remain active together on every 120-tick gate** (2 seconds at 60 Hz).

One rising-edge PULSE performs all three original actions at once:

| World | Preserved mechanic | What every pulse does |
|---|---|---|
| ORBIT | Auto-orbiting ship, radial weapon, meteor targets and three-hit boss cores | Fires the radial shot and damages the current core |
| OVERDRIVE | Endless three-lane highway, traffic gates, drift timing and automatic forward motion | Moves the car one lane clockwise and opens a short drift window |
| CIRKUS | Circus canopy, aerial hoops, high/low gates and gravity physics | Reverses gravity and launches the acrobat |

All three hazards spawn together. At each shared gate the game evaluates the orbit target, road lane and circus altitude independently. Each clean system contributes to the same score and tri-combo; any missed system resets the combo and costs one shared life, with at most one life lost per checkpoint. Boss cores appear on every fifth gate and require three radial hits. Clean road gates charge automatic nitro; the racer accelerates every five seconds and records distance. Perfect three-system gates grant a shared shield that can absorb one failed checkpoint.

The player has one shared score, one combo, three lives and one locally saved best. There are no mode-select screens, no separate level transitions and no loadouts. The highway, orbit ring and circus stage are drawn together as one panoramic arena for the full run.

## Controls

- **Mouse click / Space / Enter:** one PULSE = radial fire + lane shift + gravity flip.
- **Escape:** pause or resume.
- Holding the control does not repeat the pulse; a new press edge is required.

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
