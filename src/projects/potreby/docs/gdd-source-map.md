# Карта игровых наработок

Potreby консолидирует два переданных GDD и Reaper-пакет. Рабочие книги сохранены в пользовательской библиотеке; исходные binary workbooks не заменяются этими сводками.

## Fighting_Game_Design_48x272.xlsx — 48 листов

| Темы | Сведение в Potreby |
|---|---|
| 01–06: pillars, simulation loop, real-time/state machine, input | `src/combat.c`, `include/potreby/combat.h`, `docs/product-canon.md` |
| 07–15: deformation, pixel pipeline, parts, palette, parallax, VFX, camera, hitstop, ragdoll | `docs/visual-standard.md`, `assets/assets.v1.json`; полные animation/atlas pipelines остаются gate |
| 16–22: roster, frame data, hit/hurt, combos, specials, unlocks | `src/combat.c`, `data/fighters.v1.json`, `tests/test_combat.c` |
| 23–31: arcade levels, AI, prediction, PvP, arenas, hazards, lighting | `src/hyr_ai.c`, `data/arenas.v1.json`; network/hazards/scene host ещё не завершены |
| 32–37: music/SFX/voice, HUD/menu/localization | только 15 game voice clips и host event adapter включены; music/audio-production suites не импортируются |
| 38–45: sprite import, naming, performance, telemetry, QA, regression, content queue | `docs/visual-standard.md`, `tests/`, workflow CI; art/runtime gates остаются |
| 46–48: save schema, mod hooks, release checklist | контракт и будущая работа, не объявлены готовыми |

## Fighting_Game_Master_GDD_45x272.xlsx — 45 листов

Секции сгруппированы так:

## Правила качества импорта

1. Стабильный roster ID — единственный ключ персонажа.
2. Placeholder rows типа `Имя Бойца_001`, `Название Комбо_001` и произвольные numeric placeholders не считаются каноном.
3. Не назначать персонажей по безымянным портретным плиткам.
4. Статичный pose sheet или key art не является sprite animation atlas.
5. Числа из таблиц — design proposal до matchup review и regression.
6. Hit confirmation, health и round state принадлежат `src/combat.c`; renderer, AI и procedural director не могут обходить resolver.
