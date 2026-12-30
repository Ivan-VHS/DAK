# Potreby — нативный файтинг DAK

**Ростер:** ровно 15 самостоятельных бойцов · **общий арсенал:** 40 боевых систем, доступных каждому · **ядро:** C17 / CMake / Linux x86-64.

Potreby — самостоятельное игровое приложение категории **Games** в настольной среде DAK/Mora. Это файтинг: игровая логика, бойцы, арены, сохранения и будущие игровые ресурсы принадлежат Potreby; DAK/Mora отвечает за обнаружение приложения, установку его пакета и явный запуск пользовательского процесса.

## Что реально включено в рабочую основу

- ровно 15 бойцов без пар, дуэтов и дополнительных слотов;
- каждый из 15 получает все 40 боевых наработок с индивидуальным весом мастерства и собственной специализацией;
- 15 индивидуальных спрайт-атласов по 64 кадра: по 960 кадров на весь ростер; семь клипов на бойца — idle, walk, punch, kick, guard, hit и special;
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


## Подключение HopeYouRise v1

В Potreby добавлен нативный C17-адаптер \`dak_potreby_hyr_presentation\` и
закреплённый CPU-рендерер HopeYouRise v1 из Reaper. Адаптер читает
\`PotrebyMatchSnapshot\` и выбирает одну из семи анимаций: idle, walk, light,
heavy, special, guard или hit reaction.

Единственным источником истины для боя остаётся C17-ядро Potreby: 60-Hz
симуляция, положение, ввод, hitbox, урон, раунды и replay. HopeYouRise отвечает
только за тайминг клипов и пиксельную отрисовку. Анимация синхронизирована с
\`frame_index\`, поэтому hitstop останавливает её автоматически. Отдельный
боевой мир HopeYouRise не создаётся.

Рендерер принимает уже декодированные ARGB8888-атласы и буфер кадра,
предоставленные вызывающей стороной. Интеграция не добавляет сеть, серверы,
матчмейкинг, доступ к аудио или устройствам. Пакет Potreby содержит статическую
библиотеку и манифест версии интеграции.

**Что ещё не подключено:** существующий оконный host Potreby пока не декодирует
SVG-атласы в ARGB8888 и не вызывает этот адаптер в живом render loop. Поэтому
полноценная отрисовка в окне, screenshot-регрессия на реальных атласах и
маршрутизатор кадровых эффектов остаются отдельными задачами. До появления
маршрутизатора адаптер отклоняет клипы с event-флагами, а не теряет эффекты.

Рендерер спрайтов и clip/event API подключены, но утверждённые атласы бойцов и выбор art clips в host ещё не поставлены. GPU backend не заявляется.

Подробности: [Полная интеграция HopeYouRise Engine](docs/HOPE_YOU_RISE_ENGINE_INTEGRATION_RU.md).

Для native host установите Qt 6 Widgets и C++17 compiler, затем из корня DAK:

```sh
cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF -DPOTREBY_BUILD_NATIVE=ON
cmake --build build/potreby --target dak_game_engine_tests dak_potreby_combat_tests dak_potreby_round_director_tests dak_potreby_hyr_ai_tests dak_potreby_hyr_engine_tests potreby_native potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby|dak-game-engine-core|potreby-native-smoke"
```


## Игровой аудиодвижок v1

Potreby использует общий игровой аудиослой: Reaper задаёт контракт событий, приоритеты и маршрутизацию; DAK предоставляет нативный PCM16-микшер; Qt 6 Multimedia выводит стереопоток. Звуковые события отправляются после завершения боевого шага и не вмешиваются в combat resolver, replay или детерминированное состояние.

В пакет входят 15 голосовых клипов — по одному на каждого бойца — и три варианта удара: classic arcade, neo-digital и heavyweight cinematic. Банки находятся в `assets/audio/`, профиль событий — в `data/audio.v1.json`. Все клипы подготовлены как 48 kHz mono PCM16.

Звук запускается fail-silent: отсутствие устройства или ошибка загрузки не блокируют офлайн-матч. Вся длинная музыка пока не встроена в PCM-пакет; для `Pixel Showdown (Remastered).wav` требуется отдельный потоковый декодер, чтобы не загружать весь soundtrack в память.
