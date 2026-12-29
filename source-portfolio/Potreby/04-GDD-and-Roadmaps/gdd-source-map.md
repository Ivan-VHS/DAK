# Карта игровых наработок

Potreby консолидирует два переданных GDD и Reaper-пакет. Рабочие книги сохранены в пользовательской библиотеке; исходные binary workbooks не заменяются этими сводками.

## `Fighting_Game_Design_48x272.xlsx` — 48 листов

| Диапазон | Интеграция в Potreby |
|---|---|
| 01–06: обзор, pillars, simulation loop, turn/realtime, state machine, input map | `reaper/source/potreby_engine.rpr`, `reaper/source/potreby.rpr` |
| 07–15: procedural deformation, pixel pipeline, sprite parts, palette, parallax, VFX, camera, hitstop, ragdoll | `docs/visual-standard.md`, `assets/README.md`; финальный art pipeline ещё не завершён |
| 16–22: fighter roster, frame data, hitboxes/hurtboxes, combos, specials, unlocks | `data/fighters.v1.json`, `reaper/source/potreby_data.rpr`; только Иван и Мора |
| 23–31: 9 arcade levels, difficulty, AI, prediction, PvP, campaign, arenas, hazards, lighting | `reaper/source/potreby_arcade.rpr`, `reaper/source/potreby_ai.rpr`, `data/arenas.v1.json`; сеть/аренные hazard effects остаются задачами |
| 32–37: music/SFX/voice, HUD, menu, localization | host event boundary описан; отдельные audio-production modules в игре не создаются |
| 38–45: sprite auto-import, naming, performance, telemetry, QA, regression, content roadmap, sprite queue | `docs/visual-standard.md`, `docs/roadmap.md`; CI checks предстоит расширять |
| 46–48: save schema, mod hooks, release checklist | не заявлены как готовые; остаются release gates |

## `Fighting_Game_Master_GDD_45x272.xlsx` — 45 листов

Секции сгруппированы так:

- 01–10: dashboard, gameplay loop, combat mechanics, frame data, collision boxes, input buffer, cancel routes, combo scaling, movement, defense/parry/guard.
- 11–18: throws/grappling and martial arts style references, meter economy, roster archetypes, movesets, matchup chart, AI behaviour.
- 19–25: training tools, tutorial, ranked matchmaking, stages, transitions, camera and game feel.
- 26–35: art direction, 3D/2D assets, shaders, VFX, lighting, HUD/menu/typography/accessibility.
- 36–45: sound/music/voice concepts, rollback netcode, performance, replay/spectator, localization, QA, balance patches and live operations.

В проект переносится архитектура систем и конкретные названия арен/состояния, а не автоматически все числовые значения или имена, полученные шаблонной генерацией.

## Качество исходных таблиц

В книгах присутствуют placeholder rows наподобие `Имя Бойца_001`, `Название Комбо_001`, `Условие_001`, а также произвольные числовые поля, которые нельзя трактовать как финальный balance/art contract. Канонический roster задаёт `data/fighters.v1.json`.

## Принятые границы

- Основной gameplay core — Reaper `.rpr`.
- Native C++ tactical prototype — compatibility/playable presentation track, пока не подключён к Reaper runtime.
- Не переносить устаревший 8/16-геройный ростер и старую Ponble-идентичность.
- Не добавлять в Potreby отдельный production-audio generator/plugin suite; звуковая интеграция возможна только как game-event host adapter.


## Engine and HYR integration

- [Potreby Game Engine & HopeYouRise Integration v1](POTREBY_GAME_ENGINE_AND_HYR_INTEGRATION_V1.md) — records the existing HYR clock/render projection, Potreby's authoritative combat state, pinned source provenance, current maturity and verification gates.
- The Reaper Game Engine roadmap workbook is already stored in this folder. Keep the binary workbook as source material; the integration document is its readable implementation map.
