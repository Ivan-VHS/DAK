# Potreby — карта исходников

## Runtime
- `include/potreby/combat.h` / `src/combat.c` — ABI, 15 fighter definitions, authoritative 60 Hz combat.
- `include/potreby/replay.h` / `src/replay.c` — deterministic recording/playback primitives and CRC32.
- `include/potreby/round_director.h` / `src/round_director.c` — seeded AI phrase director.
- `include/potreby/hyr_ai.h` / `src/hyr_ai.c` — CPU adapter through ordinary input masks.
- `include/potreby/hyr_engine.h` / `src/hyr_engine.c` — HYR projection, fixed-step reports and software rendering.
- `vendor/hope_you_rise/` — pinned C17 presentation/runtime sources and provenance.
- `host/qt/hyr_main.cpp` — native Qt host, roster selection, input, HUD, CPU toggle, pause/restart and voice events.
- `host/qt/potreby_audio.qrc` — embedded fighter voice WAVs.
- `tests/` — combat, replay, director, AI and engine regression coverage.

## Content and packaging
- `data/fighters.v1.json` — fighter metadata mirror; executable combat definitions remain in `src/combat.c`.
- `data/arenas.v1.json` — nine arena records; not all are wired to selectable rendered scenes.
- `data/audio.v1.json`, `assets/audio/voice-bank.v1.json`, `assets/audio/fighters/*.wav` — voice source manifest and playback assets.
- `assets/assets.v1.json` — roster-aligned asset contract.
- `os/app.manifest.v1.json` — intended application package contract.
- `cmake/package.cmake` — .pak and SHA-256 package creation.
- `project.json` — canonical project registry entry.

## Reaper boundary

`policy/combat_policy.rpr` is a limited input-policy prototype, not the combat runtime. It currently accepts only a subset of the roster; the C17 core remains the only canonical execution path. Do not treat the policy as a 15-fighter source until it is expanded, tested and deliberately wired.
