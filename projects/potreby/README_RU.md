# Potreby — файтинг в DAK

**Сборка:** нативный офлайн-файтинг 1×1 на C17 + HopeYouRise + Qt 6.  
**Канон:** 15 выбираемых бойцов; два боевых слота на матч; девять записей арен.

Potreby — самостоятельная игра категории Games. DAK предоставляет среду приложения, а combat state, бойцы, матчи, арены, реплеи и игровые ресурсы принадлежат самой игре.

## Что работает в текущем игровом срезе

- Детерминированная C17 симуляция с тиком 60 Гц, вводом, боевыми состояниями, hit/hurt/push geometry, уроном, stun, hitstop и завершением раунда.
- Выбор из 15 канонических бойцов: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max, Shcherbaty.
- Матч 1×1: игрок против HopeYouRise CPU Duelist или локальный второй игрок на той же клавиатуре.
- Replay API с упорядоченными событиями, state digest и CRC32.
- HopeYouRise: fixed-step clock, проекция двух бойцов в world, broad-phase diagnostics и software renderer. HYR не подтверждает hits и не наносит damage.
- Reaper action/move/replay/animation-event policies; они валидируют контракты и не заменяют C17 combat authority.
- GDD compatibility profile на C17 включён в общий build/test/package graph отдельной библиотекой.
- Voice-bank events в host. Отдельный audio-production suite в игру не добавляется.

Девять записей арен находятся в data/arenas.v1.json, но законченного stage select и интерактивных hazards в текущем Qt host пока нет.

## Сборка и запуск

Требуются CMake 3.21+, C17/C++17 compiler, Qt 6.4 Widgets и Multimedia.

Из корня DAK:

~~~sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --parallel --target potreby_native potreby_gdd_combat_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core|potreby-native-smoke'
~~~

Single-config executable: build/potreby/projects/potreby/potreby. Пакет: build/potreby/projects/potreby/packages/Potreby-v1.pak. При POTREBY_BUILD_NATIVE=ON пакет включает bin/potreby, библиотеки и metadata. Qt runtime shared libraries должны быть доступны в системе; автоматического Qt deployment пока нет.

При POTREBY_BUILD_NATIVE=OFF получается библиотечный пакет, не standalone runnable game.

## Управление

**Выбор:** A/D или ←/→ — листать бойцов; Tab — переключить слот P1/P2; Enter — подтвердить; C — CPU для P2; Esc — сбросить выбор.

**P1:** A/D — движение, F — лёгкая атака, G — тяжёлая, H — способность, S — защита.  
**P2:** ←/→ — движение, J/K/L — атаки/способность, ↓ — защита.  
C — переключить CPU/local P2; P — пауза; R — перезапуск матча.

## Единые источники

- data/fighters.v1.json — канонический ростер и combat data.
- data/arsenal.v1.json — 40 документированных техник и 40 source profiles, доступных каждому из 15 бойцов по каталожной политике; это design/content contract, не означает, что все 40 механик реализованы в live C17 runtime.
- data/arenas.v1.json — девять записей арен.
- data/fighter-presentation.v1.json — отдельные visual profiles 15 бойцов, palettes, attack language, signature moves и art budget: 104 кадра на бойца / 1 560 суммарно.
- assets/assets.v1.json и schemas/assets.v1.schema.json — 15 SVG-атласов уже включены в проект: по 64 кадра на каждого бойца. Их исходный статус — source_atlas_committed; Qt-host пока не использует их в live renderer. Палитры остаются concept_profile_only.
- reaper/gameplay_*_pack.rpr — action, animation-event и replay policies.
- gdd-core/ — тестируемый C17 GDD compatibility profile, не live match authority.
- docs/gdd-source-map.md, docs/COMBAT_ARSENAL_V1_RU.md и docs/UNIFIED_GAME_BUILD_RU.md — карта источников, каталог техник, архитектура и release gates.

## Что ещё не готово

Нет production sprite atlases и их выбора в live renderer, полноценного stage select/hazards, полного набора jump/throw/parry/cancel/combo routes, online PvP/rollback, GPU backend qualification, shell registrar/atomic updater, controller QA и target-hardware p99 measurements. Наличие 960 исходных SVG-кадров не означает, что они уже отображаются в живом бою.

Arcade_Fighter_89x150_ModKit_Final_Art_Release.xlsx остаётся в Library; его provenance указан в assets/artwork/visual-modkit-release.v1.json. Это art-production workbook, не runtime atlas. Бинарные workbook-файлы не считаются загруженными в Git, пока их реальные байты не добавлены в репозиторий.

## Интеграция DAK

App manifest описывает контракт пользовательского приложения. Наличие manifest не означает, что системный shell registrar, launch lifecycle и atomic package updater уже развернуты.
