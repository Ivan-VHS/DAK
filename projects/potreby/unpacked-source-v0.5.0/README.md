# Potreby — файтинг для DAK

Potreby 0.7.0 — тактический 2D-файтинг для DAK с 30 бойцами, девятью аренами и новым live-round runtime. Игрок до старта заполняет восемь тактических ячеек, выбирая в каждой Attack, Maneuver или Mobile Guard. Во время боя бойцы непрерывно работают ногами, меняют дистанцию, уклоняются, давят, отступают и подстраиваются под ситуацию.

Канонический проект: projects/potreby/ в Ivan-VHS/DAK. Активный нативный исходник: projects/potreby/unpacked-source-v0.5.0/.

## Боевой цикл 0.7.0

- 8 обязательных ячеек; 3 варианта действия на каждую.
- Attack: атака с проверкой дальности, промахом вне радиуса, meter и фирменными приёмами.
- Maneuver: сближение, отход, смена угла, уклонение от угрозы, окно контратаки и финт против близкой защиты.
- Mobile Guard: защита с продолжающимся footwork, управлением дистанцией и meter.
- Адаптивный CPU реагирует на повторные атаки, защиту, движение, дистанцию, скорость архетипа и состояние здоровья.
- Непрерывный frame-loop движения, динамические позы, hitstop, slow motion, частицы, вспышки, shake и wall-splat.

## Ростер 0.7.0

Все 30 бойцов и девять арен сохранены. Стабильные ID — 1–30. Стабильные fighter IDs не меняются.

| # | Боец | Архетип | Фирменный приём |
|---:|---|---|---|
| 1 | Иван (Ivan) | контр-боксёр / давление | Yellow Line |
| 2 | Мора (Mora) | уклонение / контроль | Mora Shift |
| 3 | Курт (Kurt) | технический / финты | Glass Break |
| 4 | Вита (Vita) | броня / контр-защита | Blue Sentinel |
| 5 | R-01 | тяжёлый / механический зонер | Iron Pulse |
| 6 | Блоп (Blop) | сила / brawler | Gold Rush |
| 7 | Тень (Shadow) | уклонение / засада | Void Step |
| 8 | Скеч (Skech) | трюк / нарушение дистанции | Ink Trap |
| 9 | Вера (Vera) | контр / Just Guard | Clean Answer |
| 10 | Лея (Leia) | мобильность / смена угла | Sidewind |
| 11 | Марта (Marta) | давление / комбо | Red Circuit |
| 12 | Ника (Nika) | средняя дистанция / наказание промахов | Silent Edge |
| 13 | Борис (Boris) | тяжёлый / выносливость | Last Sip |
| 14 | Макс (Max) | rushdown / mix-up | Pink Mirage |
| 15 | Щербатый (Shcherbaty / GAPJACK) | контр-вор / ловушка | Lost Fruit |
| 16 | Кайро (Kairo) | технический / смена стойки | Flow Break |
| 17 | Сури (Suri) | парирование / перенаправление | Open Horizon |
| 18 | Рифф (Riff) | rushdown / темповая серия | Offbeat Overdrive |
| 19 | Бракка (Brakka) | берсерк / ближний захват | Ember Lock |
| 20 | Мастер Ро (Master Ro) | традиционный / дисциплинированный контр | Still Water |
| 21 | Веспер (Vesper) | уклонение / теневой контр | Dark Tide |
| 22 | Райот (Riot) | mix-up / финты / rushdown | Static Riot |
| 23 | Квилл (Quill) | ловушки / контроль дистанции | Ink Vector |
| 24 | Рэндзи (Renji) | традиционный / многоударные серии | Five Cuts |
| 25 | Титан (Titan) | броня / тяжёлый якорь | Load Bearing |
| 26 | Зури (Zuri) | мобильность / смена угла | Crosswind |
| 27 | Восс (Voss) | точность / контроль темпа | Cold Read |
| 28 | Пип (Pip) | низкая стойка / наказание промахов | Button Break |
| 29 | Сефу (Sefu) | концентрация / экономия meter | Calm Breath |
| 30 | Рейз (Raze) | анти-защита / срыв давления | Lock Crack |

## Честная граница runtime

Native C++20/X11 host реализует обновлённый восьмиячеечный live-round ruleset и содержит 30 бойцов. Отдельное C17/Reaper combat core сейчас имеет только два проверенных профиля — Ivan и Mora — и собственную детерминированную симуляцию 60 Hz. Это два разных runtime, не один сквозной бой. Versioned adapter, объединяющий эти два execution paths в одну authoritative simulation, пока не подключён. Общий DAK animation/render API уже существует, но его GPU backend, асинхронный streaming и полные fighter animation sheets ещё не квалифицированы.

## Assets, install and release gates

- В репозитории поставляется портретный атлас 256×256 и индекс портретов. Полноразмерные атласы бойцов и их sprite index пока **отсутствуют**; 30 записей ссылаются на ожидаемые файлы, но нативный host использует процедурный fallback. Это явно отражено в `project.json`, и релиз не заявляет наличие финальных full-body sprites.
- Установка теперь переносимая: сначала ищется `POTREBY_ASSET_DIR`, затем каталог `../share/potreby/fighters` относительно исполняемого файла, затем source-tree fallback. Портретный атлас и JSON-данные устанавливаются через GNUInstallDirs.
- GUI-сборка использует C++20, X11 и libpng. CTest проверяет self-test, help и версию; CI дополнительно запускает окно под Xvfb и проверяет установленный пакет вне каталога исходников.
- Отдельное ядро Reaper/C17 остаётся самостоятельной детерминированной симуляцией. Пока не подключён versioned adapter, нельзя считать его authoritative runtime для текущего X11 match loop.

**Production release остаётся заблокирован**, пока не пройдены: полная связка Reaper ↔ host, утверждённые 30 full-body art/animation sheets, квалифицированный renderer/asset streaming и screenshot regression, а также rollback/replay, controller и target-platform tests. Локальный versus и текущий Linux/X11 host не подтверждают online PvP или Windows/macOS support.

## Build and test

    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/potreby --parallel 2
    ctest --test-dir build/potreby --output-on-failure
    cmake --install build/potreby --prefix build/potreby-install
    build/potreby/bin/potreby --self-test

Sanitizer configuration:

    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby-asan -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DPOTREBY_ENABLE_SANITIZERS=ON
    cmake --build build/potreby-asan --parallel 2
    ctest --test-dir build/potreby-asan --output-on-failure
