# Карта игровых наработок

Potreby консолидирует два переданных GDD и Reaper-пакет. Рабочие книги сохранены в пользовательской библиотеке; исходные binary workbooks не заменяются этими сводками.

## Fighting_Game_Design_48x272.xlsx — 48 листов

| Диапазон | Интеграция в Potreby |
|---|---|
| 01–06: overview, pillars, simulation loop, turn/realtime, state machine, input map | unpacked-source-v0.5.0/reaper/source/potreby_engine.rpr; native eight-cell resolver in unpacked-source-v0.5.0/source/main.cpp |
| 07–15: procedural deformation, pixel pipeline, sprite parts, palette, parallax, VFX, camera, hitstop, ragdoll | docs/visual-standard.md, unpacked-source-v0.5.0/assets/README.md; full animation sheets/GPU renderer remain unfinished |
| 16–22: fighter roster, frame data, hitboxes/hurtboxes, combos, specials, unlocks | data/fighters.v1.json; unpacked-source-v0.5.0/reaper/source/potreby_data.rpr; 15 confirmed fighters |
| 23–31: arcade levels, difficulty, AI, prediction, PvP, campaign, arenas, hazards, lighting | unpacked-source-v0.5.0/reaper/source/potreby_arcade.rpr and potreby_ai.rpr; native CPU also adapts to choice patterns; online PvP remains a gate |
| 32–37: music/SFX/voice, HUD, menu, localization | host event boundary documented; separate audio-production modules are not introduced |
| 38–45: sprite auto-import, naming, performance, telemetry, QA, regression, content roadmap, sprite queue | docs/visual-standard.md, docs/roadmap.md; additional screenshot/performance CI gates remain |
| 46–48: save schema, mod hooks, release checklist | reserved integration boundary; not presented as complete |

## Fighting_Game_Master_GDD_45x272.xlsx — 45 листов

Секции сгруппированы так:

- 01–10: dashboard, gameplay loop, combat mechanics, frame data, collision boxes, input buffer, cancel routes, combo scaling, movement, defense/parry/guard.
- 11–18: throws/grappling and martial arts style references, meter economy, roster archetypes, movesets, matchup chart, AI behaviour.
- 19–25: training tools, tutorial, ranked matchmaking, stages, transitions, camera and game feel.
- 26–35: art direction, 2D assets, shaders, VFX, lighting, HUD/menu/typography/accessibility.
- 36–45: sound/music/voice concepts, rollback netcode, performance, replay/spectator, localization, QA, balance patches and live operations.

## Качество исходных таблиц

В книгах присутствуют placeholder rows наподобие Имя Бойца_001, Название Комбо_001, Условие_001, а также произвольные числовые поля, которые нельзя трактовать как финальный balance/art contract. Канонический roster задаёт data/fighters.v1.json.

## Принятые границы

- Native C++20/X11 host — playable eight-cell live tactical ruleset.
- Reaper — отдельная deterministic 60 Hz ruleset; versioned adapter between the two execution paths is not yet connected.
- Do not turn anonymous selection-board portraits into fighters; legacy Ponble/PONDL artwork remains outside the Potreby canon.
- Do not add production-audio generator/plugin suites to Potreby; sound integration, when implemented, belongs behind the game-event host adapter.
