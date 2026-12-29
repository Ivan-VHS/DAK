# Potreby — текущий статус

Дата фиксации: 2026-12-18.

## Зафиксировано

- Каноническое расположение: `Ivan-VHS/DAK/projects/potreby/`.
- Продукт: файтинг для Duck; внутренний ID `potreby`.
- Ростер версии 0.4.0: 14 именованных бойцов — Иван, Мора, Курт, Вита, R-01, Блоп, Тень, Скеч, Вера, Лея, Марта, Ника, Борис и Макс. Первые восемь берутся из исходной пиксельной линейки, шесть последних — из явно подписанной NEW-линейки.
- Девять арен из игрового дизайн-комплекта.
- Целевая логика боя: Reaper `.rpr`, детерминированный шаг 60 Hz.
- Reaper modules: content tables, core simulation, CPU opponent, arcade route, public API, acceptance suite.
- Native tactical proof: C++20/X11; updated 14 fighter profiles, signature/comeback routes, 14 portrait tiles sourced from approved artwork, image-backed select/gallery/match HUD, per-fighter vector identifiers, menu/training/arcade/versus, profile and match log.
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
3. Полноразмерные боевые фигуры native-прототипа — stylized vector placeholders; 14 imported portraits are wired into select/gallery/match HUD, but they are not final frame-by-frame sprite sheets.
4. Portrait atlas imported and visually checked (14 × 64×64). Vera’s five-pose select-screen strip is preserved as concept reference only. Full-body pixel sprite atlases for every fighter, production frame-by-frame animations, camera rig, arena hazards and automated visual-regression capture pipeline are still outstanding.
5. В native host реализовано theme music playback через FFplay: шесть пользовательских MP3 назначены контекстам арен, планирование/бой/результат сохраняют одну тему, пауза останавливает декодирование, F10 включает/выключает музыку. Audio-production/DSP modules не добавляются; официальная CI-сборка пока не распространяет пользовательские MP3.
6. Сохранение кампании/прогресса Reaper, replay, spectator, online PvP и rollback не заявлены как реализованные.
7. Баланс-параметры всех 14 бойцов — initial test baselines, not final tournament values. Reaper action data and tests have been extended to all 14, but the Reaper runtime remains unavailable for execution.

## Следующая точка интеграции

Подключить Reaper reference runtime к host loop: фиксированный 60 Hz scheduler, edge-normalized input, snapshot/replay API, renderer adapter, затем заменить tactical mode как основной gameplay path. Перед включением этого пути в production обязательны Reaper tests и deterministic replay suite.


## Verification note — 2026-12-18
- The native window was launched under Xvfb and its rendered screen was inspected; this verifies the current X11 prototype path, not a native Duck desktop release.
- The final sprite sheets remain procedural placeholders. The visual standard is documented as the acceptance contract; final pixel-art assets and atlas automation are still open work.
- The Reaper reference runtime was unavailable in the local environment, so the Reaper `.rpr` acceptance tests are authored but not executed here.

## 0.4.0 implementation update

- Native fighter roster: 14 named entries with unique signature and comeback strings.
- Portrait atlas: 14 tiles, 4×4 grid, 64×64 tile size.
- Native UI: 14-slot selection grid, image-backed gallery and fighter portrait HUD.
- Reaper content tables and acceptance checks extended to 14; runtime acceptance remains authored-not-run until the Reaper runtime is available.
- Battle-stage full-body animated sprites remain a separate art-completion gate; current vectors are stylized placeholders. Six newly added portraits use the high-resolution labeled expansion strip.



## Music playback integration — 2026-12-25

- Added one-process FFplay playback with clean track replacement, loop-on-end, pause/resume and F10 mute toggle.
- Theme routing is deterministic across the title, select, planning, fight, result, training and gallery screens; arena themes are retained from planning through the result screen.
- Added a focused soundtrack-routing CTest target.
- Six user-selected original MP3 files are supplied through the Potreby audio overlay and verified against the existing SHA-256 source manifest. The identical duplicate is stored once.
- Local CMake installs include user-selected themes by default. Official CI package builds explicitly exclude these MP3 payloads pending separate redistribution-rights clearance.
- Runtime playback uses the system FFplay executable from FFmpeg; missing audio files/player do not block the game.
