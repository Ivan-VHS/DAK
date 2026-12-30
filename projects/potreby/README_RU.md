# Potreby — нативный файтинг DAK

Potreby — единая офлайн-игра 1×1, собранная вокруг одного авторитетного боевого runtime. Исходники находятся в `projects/potreby/`; исполняемый файл создаётся сборкой.

## Текущее ядро

- C17 combat runtime с фиксированным шагом 60 Гц и двумя участниками матча.
- 15 выбираемых бойцов: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max и Shcherbaty.
- Startup / active / recovery, hitbox и hurtbox, block, hitstun, blockstun, hitstop, pushback, combo counter, input buffer, таймер и раунды best-of-three.
- Seeded RNG и детерминированный digest состояния.
- Отдельные API реплея, procedural round director и CPU-политики. Наличие API не означает готового меню просмотра реплеев или всех тренировочных режимов.
- HopeYouRise HYR: fixed-step clock, projection двух бойцов, AABB broad-phase для диагностики, canonical world hash и программный ARGB8888 renderer.
- Qt 6 host: экран выбора 5×3, offline 1P vs CPU или local 2P, HUD, пауза и перезапуск.
- 15 индивидуальных коротких voice clips: PCM16 mono, 48 kHz; playback идёт через presentation events и не влияет на симуляцию.
- В `data/arenas.v1.json` есть девять записей арен. Выбор между ними и уникальные stage render sets пока не подключены к Qt host.

## Сборка

Требуются CMake 3.20+, Ninja, компиляторы C17/C++17 и Qt 6.4 с модулями Widgets и Multimedia.

Из корня репозитория:

```sh
cmake -S . -B build/potreby -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON \
  -DDAK_BUILD_NATIVE_MORA=OFF \
  -DPOTREBY_BUILD_NATIVE=ON

cmake --build build/potreby --parallel 2 --target \
  dak_game_engine_tests dak_potreby_combat_tests \
  dak_potreby_round_director_tests dak_potreby_hyr_ai_tests \
  dak_potreby_hyr_engine_tests potreby_native potreby-package

ctest --test-dir build/potreby --output-on-failure \
  -R 'dak-potreby|dak-game-engine-core|potreby-native-smoke'
```

## Управление

**Выбор бойцов:** A/D или ←/→ — выбрать; Tab — переключить игрока; Enter — подтвердить; C — переключить CPU/local 2P; Esc — сбросить выбор.

**Бой:**
- Игрок 1: A/D — движение; F — лёгкая атака; G — тяжёлая; H — специальная; S — защита. Space — дополнительная клавиша лёгкой атаки.
- Игрок 2: ←/→ — движение; J — лёгкая атака; K — тяжёлая; L — специальная; ↓ — защита.
- C — переключить CPU и local 2P; P — пауза; R — перезапуск матча.

## Единая архитектура

`src/combat.c` — единственный владелец результата столкновений, урона, stun и раундов. `src/hyr_engine.c` синхронизирует состояние для presentation и diagnostics; AABB-пары HYR не подтверждают попадание и не наносят урон. `src/hyr_ai.c` выбирает обычные команды ввода и не обходит боевой resolver.

`src/replay.c` реализует versioned deterministic replay API с проверкой digest и CRC32. `src/round_director.c` создаёт ограниченные тактические последовательности для AI. Их интеграция в отдельный интерфейс воспроизведения/тренировки остаётся следующим этапом.

## Границы готовности

- Нет полного утверждённого покадрового sprite atlas для всех 15 бойцов. Концепт-листы со статичными позами не являются анимациями.
- Программный renderer подключён; production GPU backend и полное потребление игровых animation clips в host не заявляются.
- Нет online PvP, rollback netcode, рейтингового matchmaking, облачных сохранений или spectator UI.
- Каталог содержит девять арен, но полноценная сцено-специфичная отрисовка и переключение арен ещё не закончены.
- Manifest DAK/Mora описывает контракт приложения; фактический registrar/launcher и системный lifecycle игры ещё требуют интеграции.

Статус сборки и оставшиеся release gates ведутся в `docs/status.md` и `docs/roadmap.md`.
