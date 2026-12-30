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

Профиль хранится в `$XDG_DATA_HOME/potreby`, либо в `$HOME/.local/share/potreby`, если XDG_DATA_HOME не задан. При первом старте приложение копирует старый профиль из известного каталога Ponble только при отсутствии нового профиля. Старые файлы не удаляются.

## Поддержка платформ

В этом recovered baseline поддерживается Linux/X11. Windows и macOS не объявляются поддержанными: описанный ранее Windows build kit ещё не прошёл фактическую сборку и runtime-проверку.


## Ключевой арт и визуальный модкит

Для Potreby подготовлен отдельный статичный key art и рабочий визуальный модкит. Модкит содержит 90 листов: восемь художественных профилей (Boxer, Nerd, Sailor, Cadet, Robot, Afro, Glitch, BatGirl), а также правила пиксельной сетки, палитр, контуров, освещения, анимационных состояний, VFX, HUD и visual QA.

Файлы выдачи: `Arcade_Fighter_Final_Key_Art.png` (1672×941), `Arcade_Fighter_89x150_ModKit_Final_Art_Release.xlsx` (90 листов) и `Arcade_Fighter_Final_Art_Package.zip`. Их SHA-256 и состав записаны в `assets/artwork/visual-modkit-release.v1.json`; полноразмерные файлы передаются отдельно, в этот исходный коммит бинарники не добавлены.

**Граница готовности:** key art — статичная композиция, а не игровой скриншот или sprite atlas. Оно не заменяет покадровые анимации, pivot, hitbox/hurtbox, frame data и игровые данные бойцов.

В восстановленной версии 0.2.0 сохраняется исторический ростер из 16 бойцов. Иван и Мора зафиксированы как целевые кастомные бойцы следующего этапа; они не объявляются доступными в исполняемом файле до подготовки индивидуальных атласов, анимаций, параметров, боевой интеграции и регрессионных тестов.



## HopeYouRise как технологии Potreby

Potreby использует HopeYouRise как игровой C17 engine stack, а не только как CPU-политику. Подключены fixed-step clock, generation-checked entity world, Q16.16 transforms, AABB broad-phase, canonical state hash, ARGB8888 software renderer, sprite-atlas renderer и детерминированные animation clips/events.

Отдельная библиотека `dak_potreby_hyr_engine` синхронизирует двух бойцов Potreby в HYR world для рендеринга и диагностики. Потrебy остаётся единственным владельцем боевой симуляции и подтверждения попаданий; HYR AABB-пары не наносят урон и не заменяют hitbox-проверку.

Добавлен native host `potreby_native` на Qt 6. Он использует HYR fixed-step accumulator, выполняет каждый рассчитанный тик через Potreby и рисует арену через HYR software renderer. Клавиша **C** переключает второго бойца между локальным игроком и CPU HopeYouRise Duelist. Режим полностью офлайн.

Рендерер спрайтов и clip/event API подключены, но утверждённые атласы бойцов и выбор art clips в host ещё не поставлены. GPU backend не заявляется.

Подробности: [Полная интеграция HopeYouRise Engine](docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md).

Для native host установите Qt 6 Widgets и C++17 compiler, затем из корня DAK:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## C# runtime импакта и презентации

В `projects/potreby/csharp/` добавлен отдельный managed-модуль на .NET 10. Он преобразует уже подтверждённые боевым ядром попадания в детерминированные команды для анимации, VFX, камеры, звука и haptics. Подтверждение попадания, урон, stun, hit-stop timing и replay state остаются за C17/Reaper. Существующему Qt host ещё нужен адаптер событий и реализация `IPotrebyPresentationSink`, прежде чем cue начнут исполняться в самой игре.

Исходники и трассировка всех 100 требований включены в hash-pinned архив `csharp/potreby-csharp-presentation-v1.tar.gz.b64`. Workflow `.github/workflows/potreby-csharp-presentation.yml` проверяет SHA-256, распаковывает архив, собирает проект и запускает smoke-тест на .NET 10.

`8192 px` — предел исходного ресурса, не обещание готового 8K framebuffer. Текущий HYR renderer остаётся 2D software/pixel-art; Nanite и ray/path tracing не заявляются. Полное описание границ — в `csharp/README_RU.md` и `csharp/FEATURE_COVERAGE.md`.
