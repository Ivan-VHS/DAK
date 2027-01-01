# Potreby — единая сборка и границы систем

## Архитектура

| Слой | Основной код | Ответственность |
|---|---|---|
| Combat authority | dak_potreby_combat (C17) | 60 Hz match state, hit confirmation, damage, stun, rounds, replay digest |
| Presentation/runtime | dak_potreby_hyr_engine (C17) | Fixed-step budget, fighter projection, world hash, AABB broad-phase, software rendering |
| Desktop host | potreby_native (Qt 6) | Окно, клавиатура, CPU/local P2, HUD, voice events |
| Policy contracts | Reaper .rpr | Проверка action, move tuples, replay order, animation markers и round policy |
| GDD compatibility | gdd-core/ | Отдельная тестируемая C17 библиотека; не live match step |
| Content | data/*.json, assets/*.json | Canonical roster, arena records, combat, audio keys, visual profiles |

Potreby остаётся единственной боевой authority. HopeYouRise broad-phase не подтверждает попадание. Reaper и gdd-core не заводят второй боевой мир. Animation markers только presentation metadata.

## Канон

15 selectable fighters: ivan, mora, kurt, vita, r01, blop, shadow, skech, vera, leya, marta, nika, boris, max, shcherbaty. Match size всегда два fighter slots. Stage catalog содержит девять записей, но полноценного stage select/hazards в Qt host ещё нет. Текущий рабочий host — offline CPU Duelist или local second player, 60 Hz.

## Что включено

- Input, move validation, hit/hurt/push geometry, attack/guard, damage/stun, rounds, replay digest.
- CPU, local two-player, fixed-step window/input/HUD, HopeYouRise software-render path.
- Reaper action mapping, semantic animation clip/event validation, local replay sequence policy.
- Machine-readable art bible: 15 индивидуальных visual profiles, 15 palettes, 15 sprite slots, 64 SVG source frames per fighter (960 committed source frames total); live-renderer integration remains open.
- GDD profile included in the same CMake/test/package graph.
- Package target now copies the runnable Qt host to bin/potreby when POTREBY_BUILD_NATIVE=ON.

## Source workbook registry

| Source | Integration | Status |
|---|---|---|
| Fighting_Game_Design_48x272.xlsx (48 sheets) | Combat, input, visual pipeline, roster, stages, QA map | Requirements map; incomplete features remain release gates |
| Fighting_Game_Master_GDD_45x272.xlsx (45 sheets) | Combat, frame data, archetypes, AI, training, stages, UX, audio, replay, networking | Requirements map; placeholder rows excluded from canon |
| Arcade_Fighter_89x150_ModKit_Final_Art_Release.xlsx (90 sheets) | Visual production checklist; provenance in assets/artwork/visual-modkit-release.v1.json | Library binary, not currently a Git blob |
| assets/fighters/*.svg | 15 canonical vector animation atlases | Present in Git; not yet consumed by live Qt renderer |
| data/fighter-presentation.v1.json | Machine-readable art bible | Present in Git; aligned to 64-frame source atlases |
| reaper/gameplay_*_pack.rpr | Action, animation-event, replay policy | Present in Git and CI |

A Library filename or text extraction is not a binary repository upload. Git upload is claimed only for files present as actual blobs.

## Build

~~~sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --parallel --target potreby_native potreby_gdd_combat_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core|potreby-native-smoke'
PYTHONPATH=projects/reaper python3 -m reaper --check projects/potreby/tests/gameplay_rpr_pack_tests.rpr
PYTHONPATH=projects/reaper python3 -m reaper --engine vm projects/potreby/tests/gameplay_rpr_pack_tests.rpr
~~~

Qt shared libraries remain system runtime dependencies; the package does not silently embed a Qt deployment.

## Controls

- Fighter select: A/D or arrows, Tab slot switch, Enter confirm, C CPU toggle, Esc reset.
- P1: A/D move, F light, G heavy, H ability, S guard.
- P2: ←/→ move, J light, K heavy, L ability, ↓ guard.
- C toggles CPU/local P2; P pauses; R restarts.

## Remaining release gates

SVG atlas import and render-loop clip selection; visual screenshot regression; finished stage select, scene transitions and hazards; extended jump/throw/grapple/parry/cancel/combo and balance coverage; replay file UX; controller hotplug and platform deployment; audio endpoint QA; Duck shell registrar and atomic updates; sanitizer/soak/frametime tests on target hardware. Online rollback/netcode is out of current offline scope.

This document states the integrated working base and the remaining gates, not a completed production release.
