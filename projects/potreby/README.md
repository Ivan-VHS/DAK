# Potreby — файтинг Duck 0.5.0

Ростер открыт: **15 играбельных бойцов** — 14 именованных персонажей из библиотеки `/Potreby/Character Art` и сохранённый оригинальный боец Щербатый/GAPJACK. Все доступны в Character Select, Arcade, Training и Gallery. Девять арен и прежние механики Ивана и Моры сохранены.

## Что изменено

- Слоты выбора и галерея перестроены в сетку 5×3, вертикальная навигация и карточки соответствуют пятнадцати бойцам.
- ID 1–14 и 14 библиотечных портретов сохранены без перенумерации; Щербатый добавлен как ID 15 с отдельной процедурной графикой.
- Щербатый: Row Ledger крадёт следующую ячейку за повтор атаки в соседних ячейках; Pickpocket Guard отражает 12 урона на дистанции до 270; Lost Fruit (`KPGPK`) пробивает защиту и усиливает урон на 12%.
- В Reaper добавлены его профиль, стоимость суперприёма 48 meter, guard-break и кража до 8 meter при попадании.
- Native host использует PCG32 с фиксированным seed; seed попадает в запись матча.
- Валидация ростера, native self-test и Reaper acceptance tests расширены до 15 бойцов.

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
