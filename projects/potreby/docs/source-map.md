# Source map

The complete source bundle is stored at `source-package-v0.3.0.tar.xz` (extract into this directory). Its 28 source/document files include:

- `source/main.cpp` — native C++20/X11 tactical prototype.
- `CMakeLists.txt` — native build and CTest setup.
- `data/fighters.v1.json` — exactly two approved fighters with separate native/Reaper stats.
- `data/arenas.v1.json` — nine canonical arenas.
- `reaper/source/potreby_data.rpr` — fighter/stage data and arcade progression.
- `reaper/source/potreby_engine.rpr` — deterministic combat simulation.
- `reaper/source/potreby_ai.rpr` — CPU decision logic.
- `reaper/source/potreby_arcade.rpr` — nine-stage arcade flow.
- `reaper/tests/test_potreby.rpr` — Reaper acceptance tests.
- `docs/` — controls, status, visual standard, integration, provenance, roadmap and GDD traceability.

The legacy C++/X11 game prototype and Reaper simulation are distinct implementations. The old Ponble/16-character roster and unrelated placeholder fighter names are not canonical. The two approved playable characters remain Ivan and Mora.
