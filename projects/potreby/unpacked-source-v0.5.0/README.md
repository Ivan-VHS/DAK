# Potreby — файтинг для DAK

Potreby 0.6.1 — тактический 2D-файтинг для DAK: 15 утверждённых бойцов, 15 дополнительных библиотечных концептов, 22 арены и офлайн-дуэли 1×1 с новым live-round runtime. Игрок до старта заполняет восемь тактических ячеек, выбирая в каждой Attack, Maneuver или Mobile Guard. Во время боя бойцы непрерывно работают ногами, меняют дистанцию, уклоняются, давят, отступают и подстраиваются под ситуацию.

Канонический проект: projects/potreby/ в Ivan-VHS/DAK. Активный нативный исходник: projects/potreby/unpacked-source-v0.5.0/.

## Боевой цикл 0.6.0

- 8 обязательных ячеек; 3 варианта действия на каждую.
- Attack: атака с проверкой дальности, промахом вне радиуса, meter и фирменными приёмами.
- Maneuver: сближение, отход, смена угла, уклонение от угрозы, окно контратаки и финт против близкой защиты.
- Mobile Guard: защита с продолжающимся footwork, управлением дистанцией и meter.
- Адаптивный CPU реагирует на повторные атаки, защиту, движение, дистанцию, скорость архетипа и состояние здоровья.
- Непрерывный frame-loop движения, динамические позы, hitstop, slow motion, частицы, вспышки, shake и wall-splat.

## Ростер 0.6.0

15 утверждённых бойцов сохраняют стабильные fighter IDs. Ещё 15 библиотечных концептов доступны в native selector как исследовательские записи и не повышают канонический ростер до IP-проверки.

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


## Final Ray Zone — 13 additional 1v1 arenas

The native offline 1v1 build now keeps the original nine arenas and appends a separate thirteen-stage Final Ray Zone. The complete route contains 22 arenas; the new stages are selectable from Fighter Select with the existing bracket keys and are appended to the single-player Arcade route.

1. Potreby — Suburb Zero
2. Market District
3. Factory Halt
4. Railway End
5. River Freeze
6. Museum of Time
7. TV Tower
8. Archive 404
9. Sleeping City
10. Mirror Zone
11. Memory Plant
12. The Final Block
13. The Last Ray

Each stage has a distinct procedural backdrop, palette, landmark silhouette and stage finisher. Arenas remain presentation-only: they do not add random damage, hazards or network dependencies to the local duel. The 13-arena poster is stored as a concept reference, not as a gameplay screenshot.

The imported 5×3 fighter atlases are loaded by the native host for character presentation. Each 256×288 cell is a single full-body pose source, not a frame-complete animation sheet; combat state and timing remain controlled by the existing gameplay runtime.
