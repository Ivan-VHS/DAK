# Potreby status — 0.6.0

## Current playable native host

- 15 бойцов, stable fighter IDs 1–15 и девять арен сохранены.
- Перед раундом игрок заполняет восемь тактических ячеек. Каждая принимает ровно один из трёх вариантов: Attack, Maneuver, Mobile Guard.
- Enter запускает раунд только после заполнения всех восьми ячеек.
- Native C++20/X11 combat loop продолжает движение и footwork на протяжении каждого тактического окна: сближение, отход, управление дистанцией, боковая линия и динамические action poses.
- Удары проверяют дальность и могут промахнуться. Манёвр может уклониться от угрожающей атаки и создать окно контратаки. Защита остаётся мобильной и накапливает meter.
- CPU учитывает повтор атак/защиты, манёвры, дистанцию, скорость бойца и здоровье. Сложность меняет глубину реакции.
- Maneuver при близкой защите может сыграть финт и сорвать следующую ячейку соперника.
- Meter за попадания, блок и уклонение открывает фирменные атаки бойцов.
- Визуальные эффекты используют существующий X11 renderer: action-pose overlays, частицы, hitstop, slow motion, flash, shake и wall-splat.

## Fighter content

- 14 подтверждённых Library fighters остаются в ID 1–14; Щербатый/GAPJACK остаётся оригинальным fighter ID 15.
- Сохранены уникальные сигнатуры, Иванов rhythm/last-stand, Морин phase shift/guard reflection, Row Ledger, Pickpocket Guard и Lost Fruit.
- Вне подтверждённого списка ростер не расширяется.

## Verification

CMake/CTest и native self-test для 0.6.0 должны выполняться из editable source tree через .github/workflows/potreby-check.yml. Сам факт изменения исходника или отправки commit не является PASS. Reaper acceptance tests требуют отдельного Reaper reference runtime и не отмечаются выполненными без него.

## Runtime boundaries

- Native C++20/X11 host реализует playable eight-cell live tactical round.
- Reaper сохраняет отдельную deterministic 60 Hz simulation; его CPU и step_fighter получили контекстное движение во время атаки и защиты.
- Versioned adapter между Reaper authority и native host ещё не подключён; эти runtime не выдаются за единую end-to-end authoritative simulation.
- DAK shared animation ABI и sprite packet builder существуют, но полноценный GPU render backend, async texture streaming и full-body fighter sheets не завершены.
- Rollback/replay, online PvP, zero-allocation combat hot path, визуальные screenshot regressions и performance qualification остаются release gates.

## Source maintenance

- source-package-v0.5.0.tar.xz.b64 остаётся checksum-verified историческим baseline.
- Активный исходник 0.6.0 находится в unpacked-source-v0.5.0/. Папка сохранена для совместимости со ссылками прежнего snapshot; CMake VERSION и project.json задают реальную версию 0.6.0.
- CI проверяет исторический archive checksum, но собирает и тестирует активный editable source. Архив больше не распаковывается поверх актуального кода.


## Reaper deterministic core — source and CI increment

- The Reaper world contract is extended with a deterministic match PRNG state; the 60 Hz step advances it once per tick, including hitstop ticks. Hitstop itself decrements on simulation ticks and freezes fighter/timer progression.
- Added integer Q16.16/Q24.8 primitives, canonical 38-field snapshots, stable state enums and deterministic state fingerprints.
- Replaced floating damage coefficients with integer-ratio formulas.
- Added raw/resolved input validation, cancel masks, RTT+jitter rollback sizing, a bounded snapshot ring, versioned input-log replay and hash-verified dirty deltas.
- Added tick/sample timecode conversion, fixed-point presentation interpolation and sample-aligned audio-cue validation.
- Added ABI-pinned mod-kit manifest validation, size/texture limits, override/dependency conflict checks, deterministic mod ordering and training-only hot reload.
- Reaper acceptance suite is now part of Potreby GitHub Actions. Native X11 host embedding, transport, cryptographic signatures, driver probes, GPU backend and real-time DSP remain unqualified integration gates.
