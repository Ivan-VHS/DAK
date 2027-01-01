# Potreby source map — 0.6.0

- unpacked-source-v0.5.0/source/main.cpp — active C++20/X11 host: eight cells, three tactical choices, adaptive CPU, real-time footwork, range checks, evasion/counter, mobile guard, action-pose rendering and native self-tests.
- data/fighters.v1.json — all 15 stable fighter IDs and combat/profile data; slots 1–14 map to the Library atlas and slot 15 is procedural.
- data/arenas.v1.json — nine canonical arenas.
- unpacked-source-v0.5.0/assets/fighters/fighters_atlas.png and fighter-art-index.json — 14 named Library portraits; no anonymous board tiles are promoted to characters.
- unpacked-source-v0.5.0/reaper/source/potreby_data.rpr — 15 Reaper fighter definitions and move data.
- unpacked-source-v0.5.0/reaper/source/potreby_engine.rpr — deterministic 60 Hz combat, hit/block/meter, movement during attack/guard and Shcherbaty signature/guard behavior.
- unpacked-source-v0.5.0/reaper/source/potreby_ai.rpr — adaptive CPU response to distance, state and opponent movement.
- unpacked-source-v0.5.0/reaper/source/potreby_arcade.rpr — nine-stage arcade rotation across 15 fighters.
- unpacked-source-v0.5.0/reaper/tests/test_potreby.rpr — runtime acceptance suite (requires Reaper reference runtime).
- docs/roadmap.md — follow-on gates for Reaper authority integration, rollback, visual assets, GPU rendering, DSL bytecode and Duck host integration.
