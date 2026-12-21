# Potreby source map — 0.5.0

- `source/main.cpp` — native host, unlocked 15-fighter select/gallery, tactical resolver, procedural Shcherbaty art, PCG32 and native regression self-test.
- `data/fighters.v1.json` — all 15 stable fighter IDs and combat/profile data; slots 1–14 map to the Library atlas and slot 15 is procedural.
- `data/arenas.v1.json` — nine canonical arenas.
- `assets/fighters/fighters_atlas.png` and `fighter-art-index.json` — 14 named Library portraits; no anonymous board tiles are promoted to characters.
- `reaper/source/potreby_data.rpr` — 15 Reaper fighter definitions and move data.
- `reaper/source/potreby_engine.rpr` — deterministic 60 Hz combat, hit/block/meter and Shcherbaty signature/guard behavior.
- `reaper/source/potreby_arcade.rpr` — nine-stage arcade rotation across 15 fighters.
- `reaper/tests/test_potreby.rpr` — runtime acceptance suite (requires Reaper reference runtime).
- `docs/roadmap.md` — verified follow-on gates for rollback, arenas, DSL bytecode, art and Duck host integration.
