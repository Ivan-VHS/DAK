# Potreby — файтинг Duck 0.5.0

Ростер открыт: **15 играбельных бойцов** — 14 именованных персонажей из библиотеки `/Potreby/Character Art` и сохранённый оригинальный боец Щербатый/GAPJACK. Все доступны в Character Select, Arcade, Training и Gallery. Девять арен и прежние механики Ивана и Моры сохранены.

## Что изменено

- Слоты выбора и галерея перестроены в сетку 5×3, вертикальная навигация и карточки соответствуют пятнадцати бойцам.
- ID 1–14 и 14 библиотечных портретов сохранены без перенумерации; Щербатый добавлен как ID 15 с отдельной процедурной графикой.
- Щербатый: Row Ledger крадёт следующую ячейку за повтор атаки в соседних ячейках; Pickpocket Guard отражает 12 урона на дистанции до 270; Lost Fruit (`KPGPK`) пробивает защиту и усиливает урон на 12%.
- В Reaper добавлены его профиль, стоимость суперприёма 48 meter, guard-break и кража до 8 meter при попадании.
- Native host использует PCG32 с фиксированным seed; seed попадает в запись матча.
- Валидация ростера, native self-test и Reaper acceptance tests расширены до 15 бойцов.

## Единый animation runtime

Potreby использует общий animation ABI DAK вместо собственного фиксированного списка клипов. C17-модуль описывает одноразовое, циклическое и ping-pong воспроизведение, независимые palette IDs, фазы удара, опорную точку стоп, визуальные offsets, root motion и составные кадры из нескольких asset IDs.

Каталог кадров и кэш остаются во владении игрового хоста: движок не ограничивает число клипов статической таблицей и не загружает весь архив в RAM. Предсказатель prefetch возвращает IDs следующих кадров в ограниченный буфер; асинхронная загрузка, eviction и GPU upload выполняет host asset service.

Для C++20-хоста добавлен адаптер в `integration/potreby_dak_animation_bridge.hpp`. Он принимает authoritative simulation ticks от Reaper/Potreby, а hitstop передаёт как нулевой world-time scale. Адаптер раскрывает составную animation pose в draw records и предоставляет `validateRenderCatalog`, которую host вызывает один раз при загрузке/смене версии атласного каталога. Боевые решения и hitbox data остаются на стороне Reaper, не выводятся из визуального кадра.

Сборка и проверки общего runtime:
```sh
cmake -S . -B build/game -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/game --target dak_game_engine_tests dak_game_animation_tests dak_game_render_tests potreby_animation_render_bridge_tests --parallel
ctest --test-dir build/game --output-on-failure -R 'dak-game-engine-core|dak-game-animation-stream|dak-game-live-sprite-rendering|potreby-animation-render-bridge'
```

В renderer-контуре добавлен backend-neutral API `dak/game/render.h`: оно раскрывает animation pose в draw records, разрешает atlas frame/page IDs, готовит GPU instance records, сохраняет layer order, группирует texture-array layers в batches, выбирает nearest для pixel art и PMA для прозрачных кадров, а при отсутствии резидентной страницы использует fallback asset. Полный каталог проверяется при загрузке/смене версии, а не в каждом кадре; runtime буферы принадлежат host и не требуют аллокаций в frame loop.

C++20 bridge умеет преобразовать pose в draw records, а C17 tests покрывают пакетирование, порядок слоёв, UV-границы, alpha/sampler contract и streaming fallback. Добавлены `advanceAndPrepareRenderFrame` и `prepareRenderFrame`: они соединяют authoritative ticks, animation pose, catalog resolution и GPU-ready instance/batch buffers. При `DAK_GAME_BUFFER_TOO_SMALL` хост может повторить подготовку текущего pose после увеличения буферов без повторного продвижения симуляции. Для прозрачных спрайтов действует far-to-near сортировка с устойчивым authored order внутри слоя; texture-set batching не переставляет прозрачные изображения. Но это пока packet builder, а не оконченное рисование: финальное подключение к render loop упакованного X11 host, GPU context/shaders/texture uploads, асинхронный streamer, реальные fighter sheets и GPU screenshot/performance gates остаются отдельной работой. Наличие API и тестов не выдаётся за завершённый GPU backend.

## Editable source tree

The v0.5.0 release bundle remains the checksum-verified source snapshot. The Potreby validation workflow now expands that exact archive into `unpacked-source-v0.5.0/` after package validation, so the native game implementation can be reviewed and maintained as ordinary files. The expanded tree is a faithful snapshot of v0.5.0, not a claim that the remaining renderer, artwork, rollback or online-play gates are complete.

## Сборка

Архив хранится в Git как текстовый Base64-файл, а CI декодирует его перед сборкой. Локальная распаковка:

```sh
base64 --decode projects/potreby/source-package-v0.5.0.tar.xz.b64 > projects/potreby/source-package-v0.5.0.tar.xz
tar -xJf projects/potreby/source-package-v0.5.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel 2
ctest --test-dir build/potreby --output-on-failure
projects/potreby/release/bin/potreby --self-test
```

Зависимости: CMake 3.20+, C++20, X11 и libpng development headers.

## Честные границы

Reaper combat simulation использует логический тик 60 Hz. Нативный X11 host остаётся отдельным tactical presentation/input adapter. PCG32 seed и native regression tests уже добавлены, но production rollback netcode, replay playback/rollback, zero-allocation hot loop, Reaper DSL bytecode compiler, полные анимационные spritesheets и Duck shell file associations/atomic updater остаются следующими release gates. Reaper acceptance tests написаны, но требуют Reaper reference runtime и пока не отмечаются как выполненные. Безымянные портреты с board «Roster 22» не повышаются до бойцов без подтверждённой идентичности.
