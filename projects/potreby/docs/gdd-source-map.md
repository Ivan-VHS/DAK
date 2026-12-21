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

## Potreby_Full_GDD_66_Sheets-v2.xlsx — 66 листов

| Листы | Контракт из книги | Интеграция |
|---|---|---|
| 01–04 | Паспорт, столпы и цикл боя | Эта карта сохраняет назначение книги как design input; runtime 0.6.0 остаётся отдельным действующим профилем |
| 05–15 | Три действия P/K/G, анти-статика, матрица столкновений, приоритеты, парирование, mobility-комбо, 8/10 ячеек, 10 раундов, урон и контрудары | gdd-core/src/gdd_combat.c, gdd-core/include/potreby/gdd_combat.h, тесты и gdd-core/data/combat-profile.v1.json |
| 16–22 | 16-bit look, RED/оптика, parallax, lighting, adaptive UI, readability, damage sprites | Требования сохранены как арт/рендер-направление; эта C17-реализация не объявляет их готовыми |
| 23–44 | 22 procedural animation techniques | Будущие animation/render tasks; текущий модуль только выдаёт события и контракт мобильности |
| 45–53 | Девять концепций арен | Не заменяют девять утверждённых игровых арен из data/arenas.v1.json |
| 54–59 | Campaign, AI, PvP, character select, roster template и balance simulation | Существующие 15 бойцов и 9 арен не перезаписываются шаблонными строками книги; campaign/AI/PvP roadmap остаётся отдельной работой |
| 60 | Chip-tune/SFX | Звуковой event boundary остаётся у host; production-audio modules не добавляются |
| 61–62 | Разделение CoreCombat / ProcAnim / RenderFX / AudioEngine и sprite pipeline | gdd-core фиксирует самостоятельный CoreCombat profile; renderer, animation sheets and audio host remain separate |
| 63–66 | Milestones, QA, performance limits and KPI | Новые CTest проверки покрывают исполнимые combat rules; 60 FPS и визуальные KPI не заявляются без target-hardware evidence |

### Выполняемый профиль GDD

gdd-core/ реализует версионированный C17 compatibility simulation для P/K/G. В нём зафиксированы: G-блок с нулевым уроном, очередь на 8 ячеек и опциональные 10, лимит в 10 раундов, P=45/K=75, finisher ×1.5 в восьмой ячейке после четырёх подтверждённых попаданий, +5% fatigue с шестого раунда, static warning, guard break, perfect parry, clash и mobility-последовательности.

Это **не замена** активному 0.6.0 native host. В нём по-прежнему используются Attack / Maneuver / Mobile Guard; соответствие профиля: P → attack candidate, K → heavy/special candidate, G → mobile guard, а mobility выводится из истории действий и не добавляет четвёртую кнопку. Числовой cutoff ближней дистанции 96 единиц и целочисленное округление вниз задокументированы как реализации/предположения, а не как данные исходной книги.

## Качество исходных таблиц

В книгах присутствуют placeholder rows наподобие Имя Бойца_001, Название Комбо_001, Условие_001, а также произвольные числовые поля, которые нельзя трактовать как финальный balance/art contract. Канонический roster задаёт data/fighters.v1.json.

## Принятые границы

- Native C++20/X11 host — playable eight-cell live tactical ruleset.
- Reaper — отдельная deterministic 60 Hz ruleset; versioned adapter between the two execution paths is not yet connected.
- Do not turn anonymous selection-board portraits into fighters; legacy Ponble/PONDL artwork remains outside the Potreby canon.
- Do not add production-audio generator/plugin suites to Potreby; sound integration, when implemented, belongs behind the game-event host adapter.
- The 66-sheet workbook is design authority for the isolated GDD compatibility profile only where implemented and tested; it does not silently override accepted 0.6.0 content or runtime contracts.
