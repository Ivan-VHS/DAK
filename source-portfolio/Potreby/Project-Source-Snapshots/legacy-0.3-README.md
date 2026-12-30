# ПОТРЕБЫ — Reaper Fighting Prototype

Canonical Reaper combat-simulation layer for Potreby, the Duck fighting game. The playable roster is exactly Ivan and Mora. The implementation follows the 48-sheet game-design workbook where its entries are concrete; placeholder rows are not treated as approved content.

## What is implemented

- 2 canonical fighters: Ivan (counter-boxing / rhythm pressure) and Mora (trickster / phase-shift control).
- 3-button combat: light, heavy and archetype special. Directional movement is separate; guard is a held defensive input.
- Frame-based move data: startup, active, recovery, damage, hitstun, blockstun, range, stamina cost, meter cost, knockback and guard-break behavior.
- Deterministic 60 Hz combat simulation, round timer, first-to-two rounds, hitstop, hit confirmation, combo scaling and resource regeneration.
- CPU opponent with three difficulty levels.
- 9-stage arcade route using the arena names from the workbook.
- Reaper acceptance tests for roster, stages, movement, hit resolution, guard, AI packet shape and arcade launch.

## Project layout

```text
source/
  potreby.rpr            # public game API / composition root
  potreby_data.rpr       # roster, moves, arenas, arcade route
  potreby_engine.rpr     # fighter state machine and deterministic combat tick
  potreby_ai.rpr         # CPU decision policy
  potreby_arcade.rpr     # campaign progression and stage launch
tests/
  test_potreby.rpr       # Reaper acceptance tests
docs/
  workbook_traceability.md
  host_adapter_contract.md
```

## Run with Reaper

Run from the project directory using the reference runtime installed with the Reaper repository:

```sh
python -m reaper tests/test_potreby.rpr
```

The command above launches the Reaper runtime; the game implementation itself is `.rpr`, not Python. For a scripted CPU demo run `python -m reaper source/play_demo.rpr`. This project uses the implemented Reaper v1 surface: `import`, `export craft`, `make`, `vary`, `change`, `yield`, `when`, `otherwise`, `each`, `loop while`, arrays, indexing, assertions and `::`-selected calls.

## Input adapter contract

The host sends one packet for each simulation tick:

```text
[horizontal_axis, guard_held, button_edge]
```

| Field | Values | Meaning |
|---|---|---|
| `horizontal_axis` | `-1`, `0`, `1` | Move left, neutral, move right |
| `guard_held` | `false`, `true` | Hold back/guard |
| `button_edge` | `0`, `1`, `2`, `3` | None, light, heavy, special |

`button_edge` is an edge event, not a repeated held state. The host should send the button number on the press tick and `0` on following ticks until another button is pressed. The engine is deterministic for identical world state and input packets.

## Runtime boundary

The Reaper module is the deterministic combat source. The current native X11 presentation prototype is a separate tactical-mode track and does not yet call the Reaper runtime; the host bridge is not complete. The workbook specifies a pixel-art pipeline, sprite-part assembly, palettes, parallax, VFX, camera, sound, UI, save data, mod hooks and online PvP; those need host-side renderer/audio/input/network adapters and actual assets. The `.rpr` core deliberately exposes deterministic simulation data so those adapters can be added without putting rendering or device I/O inside the gameplay rules.

The workbook contains many generated placeholders (for example `Имя Бойца_001`, `Условие_001` and `Модуль 2D пиксель-пайплайна #1`). Those rows were not treated as approved character names, frame data or balance decisions. Ivan and Mora are the only approved fighter identities. Numeric tuning is a playtest baseline to revise from deterministic match data.
