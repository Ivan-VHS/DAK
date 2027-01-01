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

- Native C++20/X11 host: живой восьмиячеечный тактический combat path.
- Reaper: отдельная deterministic 60 Hz combat simulation и adaptive CPU.
- Versioned host adapter между native host и Reaper authority не подключён.
- Shared DAK animation/render packet API не равен законченному GPU backend.
- Full-body fighter sprite sheets, async asset streaming, screenshot visual regression, measured p50/p95/p99 and zero-allocation hot loop remain unqualified.
- Production rollback/replay, online PvP и Duck shell updater остаются отдельными gates.

## Presentation increment

- Updated the active native renderer's title, fighter-select, tactical-setup, arena, fight HUD, result, training and gallery screens.
- Added restrained layered surfaces, stronger typographic hierarchy, yellow system identity and fighter-specific accent colors.
- Arena presentation now includes layered sky gradients, skyline depth, perspective floor lines and additional per-arena lighting motifs.
- Combat HUD now exposes fighter identity, health, segmented meter, round/cell state and the eight-cell action sequence.
- Existing fighter-atlas and procedural fallback rendering paths remain in use; no unapproved full-body art has been fabricated or claimed as production content.
- Combat resolution, move definitions, deterministic fixtures and the embedded gameplay self-test were left unchanged.

The dedicated Potreby native arcade presentation workflow builds this exact C++20/X11 source tree and runs CTest plus --self-test. Its result must be read from the workflow run for the current PR head; no PASS is inferred from workflow creation alone.
