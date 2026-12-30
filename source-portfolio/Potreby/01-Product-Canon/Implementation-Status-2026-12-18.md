# Potreby — текущий статус

Дата фиксации: 2026-12-18.

## Зафиксировано

- Каноническое расположение: `Ivan-VHS/DAK/projects/potreby/`.
- Продукт: файтинг для Duck; внутренний ID `potreby`.
- Ростер: Иван (`fighter_id=1`) и Мора (`fighter_id=2`) и только они.
- Девять арен из игрового дизайн-комплекта.
- Целевая логика боя: Reaper `.rpr`, детерминированный шаг 60 Hz.
- Reaper modules: content tables, core simulation, CPU opponent, arcade route, public API, acceptance suite.
- Native tactical proof: C++20/X11; обновлён ростер/имена/арены, реализованы пассивки и подписи бойцов, menu/gallery/training/arcade/versus, профиль и лог матча.
- Каталог native host app Duck будет регистрировать Potreby как `Games`; процесс запускается через существующий пакетный QProcess allowlist без shell/elevation.

## Локальная проверка

| Проверка | Результат |
|---|---|
| CMake configure для native target | PASS |
| C++20 build | PASS |
| `potreby.self-test` | PASS |
| `potreby.cli-help` | PASS |
| `potreby.cli-version` | PASS |
| Всего native CTest | **3/3 PASS** |
| Reaper `.rpr` tests | Подготовлены; не запускались: Reaper reference runtime отсутствует в локальном окружении |
| Native GUI визуальная проверка на реальном Duck desktop | Не подтверждена; окно зависит от X11 host |

## Реальные ограничения, которые не скрываются

1. Native tactical prototype работает по старой схеме 10 вводов / 8 разрешаемых клеток; это не real-time Reaper engine.
2. Reaper game core пока не подключён к native renderer и физическому input.
3. Процедурные фигуры native-прототипа — временные placeholder silhouettes, а не утверждённые final sprite sheets.
4. Пиксельные атласы, полноценные frame-by-frame анимации, camera rig, arena hazards и visual regression capture pipeline пока не поставлены как финальные игровые assets.
5. Реальной audio asset integration нет. Никакой audio production/generator/plugin subsystem в Potreby не добавляется.
6. Сохранение кампании/прогресса Reaper, replay, spectator, online PvP и rollback не заявлены как реализованные.
7. Баланс-параметры Ивана и Моры — начальные значения для тестирования, а не окончательные tournament values.

## Следующая точка интеграции

Подключить Reaper reference runtime к host loop: фиксированный 60 Hz scheduler, edge-normalized input, snapshot/replay API, renderer adapter, затем заменить tactical mode как основной gameplay path. Перед включением этого пути в production обязательны Reaper tests и deterministic replay suite.


## Verification note — 2026-12-18
- The native window was launched under Xvfb and its rendered screen was inspected; this verifies the current X11 prototype path, not a native Duck desktop release.
- The final sprite sheets remain procedural placeholders. The visual standard is documented as the acceptance contract; final pixel-art assets and atlas automation are still open work.
- The Reaper reference runtime was unavailable in the local environment, so the Reaper `.rpr` acceptance tests are authored but not executed here.
