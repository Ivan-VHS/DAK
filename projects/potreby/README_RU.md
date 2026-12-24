# Potreby — нативный файтинг DAK

**Рабочая основа:** 0.2.0-recovered · **цель развития:** документированная версия 0.5.0-alpha и дальнейшая программа · **стек:** C++20 / X11 / CMake / Linux x86-64.

Potreby — самостоятельное игровое приложение категории **Games** в настольной среде DAK/Mora. Это файтинг: игровая логика, бойцы, арены, сохранения и будущие игровые ресурсы принадлежат Potreby; DAK/Mora отвечает за обнаружение приложения, установку его пакета и явный запуск пользовательского процесса.

## Что реально включено в рабочую основу

- 16 бойцов с индивидуальными параметрами, сигнатурными атаками и пассивными особенностями;
- 9 арен с процедурной 2D-отрисовкой;
- Arcade/Story, Local Versus, Training Dojo и Fighter Gallery;
- планирование до 10 входов с разрешением в 8 тактических ячеек;
- детерминированный combat resolver и встроенный `--self-test`;
- профиль побед/поражений и журнал последнего матча;
- перенос старого `ponble/profile.dat` в новый каталог Potreby без удаления старого файла и без перезаписи существующего профиля.

Это запускаемая игровая основа, собранная из доступного полного исходного снимка 0.2.0. Полного исходного дерева 0.5.0-alpha в подключённых материалах не оказалось. Поэтому Dodge/Parry, Stamina/Momentum/Overdrive, Perfect Guard, Clash, hazards, Inkbound sprites, музыкальные треки и SFX не выдаются за функции текущей сборки.

## Сборка

Требуются CMake 3.20+, компилятор C++20 и X11 development headers/libraries.

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build/potreby --parallel --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby-package
ctest --test-dir build/potreby --output-on-failure -R 'dak-potreby|dak-game-engine-core'
```

CMake проверяет SHA-256 исходного архива, распаковывает его в каталог сборки и создаёт исполняемый файл:

```text
projects/potreby/release/bin/potreby
```

Бинарный файл не хранится в Git — его создаёт сборка на целевой системе.

## Запуск

```sh
projects/potreby/release/bin/potreby
```

Диагностика: `--help`, `--version`, `--self-test`.

## Управление

**Главное меню:** `1` — Arcade/Story, `2` — Local Versus, `3` — Training, `4` — Fighter Gallery. `Enter` подтверждает выбор, `Esc` возвращает назад или завершает приложение.

**Выбор бойцов:** игрок 1 — `A`/`D`, игрок 2 — `J`/`L`; арена — `W`/`S`; `1`–`3` задают уровень CPU; `Tab` меняет Day/Night.

**Планирование боя:** игрок 1 — `Z` Punch, `X` Kick, `C` Guard, `Space` Fake-Out. В Local Versus игрок 2 — `N` Punch, `M` Kick, `,` Guard, `.` Fake-Out. `Backspace` удаляет последний вход, `Enter` запускает разрешение плана, `Esc` возвращает к выбору.

## Интеграция в DAK/Mora

- ID приложения: `potreby`; раздел: `Games`.
- Mora запускает игровой процесс только по явному действию пользователя.
- Исполняемый файл и рабочий каталог должны находиться внутри пакета приложения.
- Запуск идёт через QProcess с фиксированными аргументами; без shell, повышения привилегий и установки драйверов.
- Для этой восстановленной версии поддерживается Linux/X11.
- До сборки Mora показывает `needs-build`; после появления бинарного файла по package path и успешной проверки границ — `ready`.
- Potreby работает как пользовательское приложение. Это не означает, что графика, звук, GPU или ввод уже реализованы в ядре DAK.

Подробности: [DAK_INTEGRATION.md](DAK_INTEGRATION.md).

## Данные пользователя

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
