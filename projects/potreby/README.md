# Potreby

**Potreby is the local-versus fighting game for Duck, integrated into Ivan-VHS/DAK.** The canonical project path is `projects/potreby/`. The current combat runtime admits **Ivan** and **Mora**; the visual roster now contains seven identities, with five new concept-only slots pending deterministic combat data.

## Implementation stack

| Layer | Language / tool | Responsibility |
|---|---|---|
| Deterministic combat core | C17 | Fixed 60 Hz simulation, Q16.16 positions, bounded move tables, hit detection, blocking and state digest |
| Host renderer | C++17 / Qt 6 Widgets | Pixel-grid presentation, keyboard input, HUD and local-versus window |
| Gameplay contract | Reaper `.rpr` | Human-authored numeric match rules and versioned contract |
| Fighter content | JSON | Fighter stats, moves, hitboxes and palette data outside the C/C++ source |
| Build and tests | CMake / CTest, Bash and PowerShell-compatible CMake commands | Native build and deterministic regression tests |

Python is not a Potreby dependency. No Python scripts, runtime, asset packer or tests are added under this project.

The Reaper file records the numeric match contract. The current Reaper compiler still has a limited native lowering surface; Potreby therefore does not invoke the Python reference runtime or claim that this `.rpr` file is compiled into the game binary. The tested C17 combat core is the executable runtime contract for this increment.

## Current vertical slice

- The executable combat baseline still admits `ivan` and `mora` in canonical player order. The seven-entry visual roster is documented in `data/roster.v1.json`; its five new concepts are not yet admitted by the C17 runtime.
- The simulation advances one fixed tick per call at 60 Hz.
- Simulation state uses signed Q16.16 integers; no floating-point arithmetic or dynamic allocation occurs in the combat hot path.
- Move timing, damage, hurtbox dimensions and hitbox geometry are loaded from fighter JSON by the Qt host, not hard-coded in the combat core.
- Inputs support left, right, attack and block. A completed hit is registered once per move.
- Simultaneous hit checks are resolved before damage is applied, so player iteration order does not silently suppress a trade.
- A stable FNV-1a state digest is available for replay and determinism checks.
- The game is local/offline. No networking, rollback transport, mod execution, audio subsystem or kernel privilege is claimed.

## Controls

| Player | Move | Attack | Block |
|---|---|---|---|
| Ivan | A / D | F | G |
| Mora | Left / Right | K | Down |

Press **R** to reset the match. The host renderer polls at a short interval but advances simulation only in whole 60 Hz ticks; rendering cadence never changes combat time.

## Data layout

```text
projects/potreby/
├── CMakeLists.txt
├── README.md
├── include/potreby/combat.h
├── src/combat.c
├── tests/test_combat.c
├── host/qt/main.cpp
├── data/roster.v1.json
├── data/creature-identities.v1.json
├── assets/fighters/ (seven nonhuman vector sources)
├── assets/lineup.v1.svg
├── data/fighters/
│   ├── ivan/{fighter,moves,hitboxes,palette}.json
│   └── mora/{fighter,moves,hitboxes,palette}.json
├── reaper/round_contract.rpr
└── integration/app.manifest.json
```

## Build and verify

From the DAK repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build --target potreby_combat_tests --parallel
ctest --test-dir build --output-on-failure -R potreby
# Optional host window and Mora launcher (requires Qt 6 Widgets):
cmake --build build --target potreby_native dak_mora_native --parallel
```

The C17 combat test target is available without Qt. The native game window and Mora launch integration are built only when Qt 6 Widgets is found. The first host renderer uses geometric pixel-grid stand-ins; importing final fighter sprite sheets, frame animation, arena art and golden-frame visual regression is a separate asset pass. The build uses DAK's Qt 6 / C++17 toolchain; no Python interpreter, package or test runner is added to Potreby.

## Integration boundary

Mora registers Potreby in its application catalogue. In the native Qt host shell, opening the Potreby entry requires a user confirmation and launches the build-tree executable through `QProcess` without a command shell. The standalone Duck app manifest is included for packaging work.

This is a host-native user-space application. It is not a kernel process, privileged service or claim that the Duck kernel already provides a complete desktop runtime. Installation into a protected system-app directory, signed `.pak` updates and atomic OS deployment remain separate release gates.
