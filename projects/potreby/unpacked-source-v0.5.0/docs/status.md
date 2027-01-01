# Potreby status — 0.6.0

## Реализовано в исходниках

- Сохранены 15 бойцов, стабильные ID и 9 арен.
- Tactical setup: ровно 8 ячеек, в каждой один выбор из Attack / Maneuver / Mobile Guard; Enter начинает раунд только после заполнения всех ячеек.
- Native combat movement в frame-loop: подход, retreat, контроль дистанции, footwork и смена боковой линии.
- Range-aware strikes: промах при выходе за радиус; mobile guard с отступлением; maneuver с уклонением, окном контратаки и close-range feint против защиты.
- Meter за успешный контакт, защиту и уклонение; фирменные приёмы доступны при накоплении meter.
- CPU адаптирует действия к повторным атакам/защите, движению, дистанции, скорости бойца и низкому HP.
- Native renderer добавляет action poses для удара/уклонения/защиты и сохраняет частицы, hitstop, slow motion, flash, shake и wall-splat.
- Reaper CPU стал контекстным; Reaper step_fighter сохраняет осевое движение во время атаки и мобильной защиты.
- Добавлены native self-test assertions для mapping трёх вариантов, восьми ячеек, движения, адаптации CPU и существующих уникальных механик бойцов.

## Verification

Новая версия ожидает Release build, CTest и --self-test через .github/workflows/potreby-check.yml. До появления результата для нового commit CI status не маркируется PASS. Reaper acceptance suite написан, но для исполнения всё ещё требует Reaper reference runtime.

## Integration boundaries

## Content and runtime boundary

- The 22-stage data and campaign manifests are packaged with the native host.
- Fourteen portrait crops are loaded from the portrait atlas; Shcherbaty has its authored native presentation. The 64-frame SVG animation atlases are used by the browser host, not yet by this X11 renderer.
- The 15 extra native fighter records remain archive content and are not selectable in matches.
- C++20/X11 tactical combat, the browser JavaScript combat loop and Reaper/C17 combat library remain separate execution paths. A shared authoritative state adapter and cross-host replay parity are pending.
- Confirmed target: Linux/X11. Online PvP, Windows/macOS support and rollback netcode are not claimed.
- Audio resources and Qt Multimedia dependencies are not part of this host.
