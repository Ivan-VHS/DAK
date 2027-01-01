# Карта консолидации игровых наработок

`projects/potreby/` — единственная точка сборки файтинга. Рабочие книги и production library используются как источники требований и референсов; шаблонные placeholder-значения не превращаются в игровой контент.

## `Fighting_Game_Design_48x272.xlsx` — 48 листов

| Темы | Сведение в Potreby |
|---|---|
| 01–06: pillars, simulation loop, real-time/state machine, input | `src/combat.c`, `include/potreby/combat.h`, `docs/product-canon.md` |
| 07–15: deformation, pixel pipeline, parts, palette, parallax, VFX, camera, hitstop, ragdoll | `docs/visual-standard.md`, `assets/assets.v1.json`; полные animation/atlas pipelines остаются gate |
| 16–22: roster, frame data, hit/hurt, combos, specials, unlocks | `src/combat.c`, `data/fighters.v1.json`, `tests/test_combat.c` |
| 23–31: arcade levels, AI, prediction, PvP, arenas, hazards, lighting | `src/hyr_ai.c`, `data/arenas.v1.json`; network/hazards/scene host ещё не завершены |
| 32–37: music/SFX/voice, HUD/menu/localization | только 15 game voice clips и host event adapter включены; music/audio-production suites не импортируются |
| 38–45: sprite import, naming, performance, telemetry, QA, regression, content queue | `docs/visual-standard.md`, `tests/`, workflow CI; art/runtime gates остаются |
| 46–48: save schema, mod hooks, release checklist | контракт и будущая работа, не объявлены готовыми |

## `Fighting_Game_Master_GDD_45x272.xlsx` — 45 листов

- 01–10: combat, frame data, collision boxes, input buffer, cancel/combo, movement, defense — сопоставлены с C17 combat API; throws/parry/advanced movement остаются backlog.
- 11–18: grappling/style, meter, archetypes, movesets, matchup, AI — roster and CPU foundations exist; full style kits and balance chart не завершены.
- 19–25: training, tutorial, ranked, stages, camera/game feel — stage data and renderer foundations exist; full interfaces/modes неполные.
- 26–35: art, sprites, VFX, lighting, HUD/menu/accessibility — visual standards exist; approved production animation assets отсутствуют.
- 36–45: soundtrack/voice, rollback, performance, replay/spectator, localization, QA/live ops — game voices and local replay primitives exist; music, online/rollback, spectator and live ops не входят в эту сборку.

## Правила качества импорта

1. Стабильный roster ID — единственный ключ персонажа.
2. Placeholder rows типа `Имя Бойца_001`, `Название Комбо_001` и произвольные numeric placeholders не считаются каноном.
3. Не назначать персонажей по безымянным портретным плиткам.
4. Статичный pose sheet или key art не является sprite animation atlas.
5. Числа из таблиц — design proposal до matchup review и regression.
6. Hit confirmation, health и round state принадлежат `src/combat.c`; renderer, AI и procedural director не могут обходить resolver.
