# Source map

The delivered source snapshot carries the complete current source tree:

- `source/main.cpp` — native C++20/X11 tactical prototype.
- `CMakeLists.txt` — native build and CTest setup.
- `data/fighters.v1.json` — two approved fighters with separate native/Reaper stats.
- `data/arenas.v1.json` — the nine canonical arenas.
- `reaper/source/potreby_data.rpr` — fighter/stage data and arcade progression.
- `reaper/source/potreby_engine.rpr` — deterministic combat simulation.
- `reaper/source/potreby_ai.rpr` — CPU decision logic.
- `reaper/source/potreby_arcade.rpr` — nine-stage arcade flow.
- `reaper/tests/test_potreby.rpr` — Reaper acceptance tests.
- `docs/` — status, visual standard, integration, provenance, controls and roadmap.

Original recovered C++/X11 game prototype and Reaper simulation were distinct implementations. The old Ponble/16-character roster and old eight-fighter Reaper roster were removed from canonical data. Workbook placeholder fighter names are not promoted into game canon.
