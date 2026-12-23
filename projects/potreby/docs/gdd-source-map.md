# Карта игровых наработок Potreby

Корневая точка интеграции: projects/potreby/. Эта карта связывает GDD, программные модули и исходный арт, но не повышает проектные идеи до статуса готовых функций.

## GDD-источники

**Fighting_Game_Design_48x272.xlsx (48 листов):** simulation loop, state machine и input — src/combat.c, include/potreby/combat.h, policy/combat_policy.rpr; visual pipeline — data/fighter-presentation.v1.json и assets/assets.v1.json; fighter data — data/fighters.v1.json; AI/stages — src/hyr_ai.c и data/arenas.v1.json; HUD/voice — host/qt/hyr_main.cpp и assets/audio/voice-bank.v1.json; QA — schemas/ и tests/.

**Fighting_Game_Master_GDD_45x272.xlsx (45 листов):** gameplay/combat/frame data, collision, input buffer, cancel/combo, martial arts styles, meter, fighter archetypes, movesets, AI, training, tutorial, stages, VFX, HUD, accessibility, sound, replay, networking, localization и QA. Используется как карта требований; placeholders вроде Имя Бойца_001 и случайные числовые значения не становятся canon/balance.

## Визуальные наработки

- Arcade_Fighter_89x150_ModKit_Final_Art_Release.xlsx — visual production workbook на 90 листов; provenance/hash зарегистрированы в assets/artwork/visual-modkit-release.v1.json. Бинарный файл находится в Library, не в Git source tree.
- data/fighter-presentation.v1.json — профиль 15 canonical IDs: body/rig, palette, атаки, signature move, motion notes.
- docs/FIGHTER_ART_PRODUCTION_V1_RU.md — 64 SVG frames per fighter, 960 roster frames, 64×64 cells in one 512×512 8×8 source atlas.
- assets/assets.v1.json — 15 SVG source atlases are committed (source_atlas_committed) but are not consumed by the live Qt host; palette records remain concept_profile_only.

## Боевые модули и роли

| Путь | Роль |
|---|---|
| src/combat.c, src/replay.c, src/round_director.c | Авторитетная C17 симуляция, локальные реплеи, round director |
| src/hyr_ai.c | CPU предлагает локальные команды; combat runtime проверяет их |
| src/hyr_engine.c и HopeYouRise | Clock, world projection, broad-phase diagnostics, software rendering |
| reaper/gameplay_rpr_pack.rpr | Action admission и move contract |
| reaper/gameplay_animation_pack.rpr | 60 Hz semantic animation events, presentation-only |
| reaper/gameplay_replay_pack.rpr | Проверка порядка локальных replay events |
| gdd-core/ | Отдельный C17 compatibility profile в общем build/test/package, не live match authority |

## Canon и правила переноса

- Ростер фиксирован: ivan, mora, kurt, vita, r01, blop, shadow, skech, vera, leya, marta, nika, boris, max, shcherbaty. В матче ровно два бойца.
- Каталог содержит девять arena records; полноценный stage select и интерактивные hazards ещё не в live Qt host.
- Не импортировать конфликтующие альтернативные 30-бойцовые ростеры и отдельные JS-симуляторы как вторую боевую authority.
- Не добавлять audio-production generators/plugins в игру; оставить game-event voice boundary.
- Workbook binaries в Library не являются Git blobs. Нельзя утверждать, что бинарная книга загружена в Git, если в репозитории её нет.
- Placeholder rows и незавершённые art rows не считаются готовым контентом.

