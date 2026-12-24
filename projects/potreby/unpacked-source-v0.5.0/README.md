# Potreby — файтинг Duck

Potreby 0.6.0 — тактический 2D-файтинг Duck с 15 бойцами, девятью аренами и новым live-round runtime. Игрок до старта заполняет восемь тактических ячеек, выбирая в каждой Attack, Maneuver или Mobile Guard. Во время боя бойцы непрерывно работают ногами, меняют дистанцию, уклоняются, давят, отступают и подстраиваются под ситуацию.

Канонический проект: projects/potreby/ в Ivan-VHS/DAK. Активный нативный исходник: projects/potreby/unpacked-source-v0.5.0/.

## Боевой цикл 0.6.0

- 8 обязательных ячеек; 3 варианта действия на каждую.
- Attack: атака с проверкой дальности, промахом вне радиуса, meter и фирменными приёмами.
- Maneuver: сближение, отход, смена угла, уклонение от угрозы, окно контратаки и финт против близкой защиты.
- Mobile Guard: защита с продолжающимся footwork, управлением дистанцией и meter.
- Адаптивный CPU реагирует на повторные атаки, защиту, движение, дистанцию, скорость архетипа и состояние здоровья.
- Непрерывный frame-loop движения, динамические позы, hitstop, slow motion, частицы, вспышки, shake и wall-splat.

## Ростер 0.6.0

Все 15 бойцов и девять арен сохранены. Стабильные fighter IDs не меняются.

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

## Честная граница runtime

Native C++20/X11 host реализует обновлённый восьмиячеечный live-round ruleset. Reaper сохраняет отдельную детерминированную симуляцию с логическим тиком 60 Hz и получил контекстный CPU/footwork. Versioned adapter, объединяющий эти два execution paths в одну authoritative simulation, пока не подключён. Общий DAK animation/render API уже существует, но его GPU backend, асинхронный streaming и полные fighter animation sheets ещё не квалифицированы.

## Build and test

    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/potreby --parallel 2
    ctest --test-dir build/potreby --output-on-failure
    projects/potreby/unpacked-source-v0.5.0/release/bin/potreby --self-test

## Presentation refresh

The native renderer now uses a cohesive premium-arcade visual language across the title screen, fighter selection, eight-cell tactical setup, arenas, live combat HUD, match results, Training Dojo and fighter gallery.

- Dark layered surfaces, restrained yellow system accents and fighter-specific colors.
- Deeper arena gradients, skyline depth, perspective floor geometry and arena-specific lighting motifs.
- Fighter grounding/shadow rings and action-state visual accents that retain the existing sprite-atlas and procedural fallback paths.
- A clearer combat HUD with fighter identity, health, segmented meter, round/cell status and an eight-beat sequence strip.
- Improved contrast and consistent card/timeline treatments across navigation and match screens.

The refresh changes presentation only. It does not claim new production sprite sheets, a completed GPU backend, screenshot visual regression or online rollback support; those remain separate release gates.
