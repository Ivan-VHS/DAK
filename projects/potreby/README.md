# Potreby — файтинг Duck 0.6.0

Potreby 0.6.0 превращает старый пошаговый ввод в **живой тактический раунд**: перед стартом игрок заполняет восемь ячеек, выбирая в каждой один из трёх вариантов — Attack, Maneuver или Mobile Guard. В исполнении бойцы непрерывно перемещаются, меняют дистанцию, реагируют на действия соперника и разыгрывают контратаки.

Ростер сохранён: **15 играбельных бойцов**, включая Ивана, Мору и Щербатого/GAPJACK; доступны девять арен. Все прежние идентификаторы, профили и уникальные приёмы остаются на месте.

## Новый боевой цикл

1. Выбери бойца и арену.
2. Заполни **8 ячеек**. Для каждой выбери Attack, Maneuver или Mobile Guard.
3. Нажми Enter — начнётся раунд.
4. Восемь действий исполняются в реальном времени. Между разрешениями ячеек симуляция продолжает движение и footwork.

**Attack** сближает бойца и наносит удар с проверкой дальности. Если соперник вне радиуса — будет промах, а не условное попадание. При накопленном meter и подходящей ячейке обычная атака превращается в фирменный приём.

**Maneuver** меняет угол и дистанцию, отступает от близкой атаки и при успешном уклонении открывает окно усиленной контратаки. Против близкой Mobile Guard этот же выбор может сыграть финт и сорвать следующую ячейку соперника.

**Mobile Guard** не превращает бойца в неподвижную стену: он продолжает работать ногами, отходит под давлением, сохраняет дистанцию и накапливает meter.

CPU анализирует выбранный игроком рисунок действий: серию атак, повтор защиты, манёвры, расстояние между бойцами, скорость архетипа и критический уровень здоровья. Вдобавок на границе каждой из восьми ячеек CPU пересматривает ещё не исполненный ответ по фактической дистанции и только что произошедшему обмену. Уровень сложности меняет глубину адаптации и готовность использовать фирменный приём.

## Движок боя и визуальная подача

Нативный C++20/X11 host ведёт непрерывный frame-loop движения, плавные изменения дистанции и боковой линии, боевые позы для атаки/уклонения/защиты, частицы контакта, hitstop, slow motion, вспышки и screen shake. Проверка дальности, мобильная защита, уклонение, контратаки, wall-splat и meter участвуют в разрешении действий, а не являются только визуальными эффектами.

В Reaper сохранён отдельный детерминированный ruleset с логическим тиком 60 Hz. Он получил адаптивный CPU и движение по оси во время атаки и защиты. При этом **versioned adapter между Reaper authority и native C++ host ещё не подключён**: эти два исполнения пока не объявляются единой доказанной симуляцией.

## Ростер и существующие механики

- 15 именных бойцов и 9 арен; ID 1–14 и ID 15 Щербатого сохранены.
- Иван сохраняет rhythm/last-stand механику; Мора — phase shift и отражение защиты.
- Щербатый сохраняет Row Ledger, Pickpocket Guard и guard-break Lost Fruit.
- PCG32 и фиксируемый seed сохраняют воспроизводимость native match trace.

## Управление

- P1: A/D или стрелки — выбор ячейки; 1/2/3 либо Z/X/C — Attack / Maneuver / Mobile Guard.
- P2 в Local Versus: J/L — выбор ячейки; N/M/, — вариант.
- Enter — старт после заполнения всех восьми ячеек; Backspace и Delete — очистить текущую ячейку; Esc — назад/пауза.

Подробности: unpacked-source-v0.5.0/docs/controls.md.

## Сборка и тесты

Активный исходный код находится в projects/potreby/unpacked-source-v0.5.0/. Архив 0.5.0 остаётся проверяемым историческим snapshot, не перезаписывает текущую реализацию.

    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/potreby --parallel 2
    ctest --test-dir build/potreby --output-on-failure
    projects/potreby/unpacked-source-v0.5.0/release/bin/potreby --self-test

Нужны CMake 3.20+, C++20, X11 и libpng. Reaper acceptance tests остаются авторитетными контрактными проверками, но для их исполнения необходим Reaper reference runtime.

## Границы релиза

Обновлённый X11 host пока использует процедурные силуэты и action-pose overlays; полные кадровые листы бойцов, production GPU backend/streaming, frame-by-frame visual regression и p50/p95/p99 qualification не заявляются готовыми. Также отдельными gates остаются подключение Reaper authority через версионированный host adapter, rollback/replay и online PvP. CI должен подтвердить Release build, CTest и native self-test на текущем исходнике перед признанием этого инкремента проверенным.


## Reaper deterministic simulation increment

The Reaper rules now include integer Q16.16/Q24.8 helpers, a match-seeded xorshift32
stream, a canonical 38-field numeric snapshot and deterministic state fingerprints.
The Reaper host contracts cover raw/resolved input separation, cancel masks,
RTT+jitter rollback sizing, bounded snapshots, versioned input-log replay,
hash-checked dirty-state deltas, 60 Hz tick/sample mapping and presentation-only
fixed-point interpolation.

Reaper move damage scaling no longer uses fractional IEEE-754 multipliers. Mod-kit
manifests are ABI-pinned, budget-checked and resolved in deterministic priority order;
hot reload is restricted to training mode.

These are Reaper source contracts and CI acceptance tests. The native X11 combat host
is still a separate execution until a versioned host authority adapter is connected.
Sockets, public-key signature verification, GPU submission, device probes and DSP
callbacks remain native integration work.
