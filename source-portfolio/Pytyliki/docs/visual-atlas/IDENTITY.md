# Pytyliki — Identity Profile

## Product truth
Pytyliki is a **C11 processor-diagnostics and repeatable-measurement toolkit**. It inspects host processor capabilities and runs bounded CPU, memory and numerical workloads. Its user surfaces are the native CLI and Pytyliki Workbench desktop UI.

## Visual identity: Silicon Instrument Lab
- **Metaphor:** a precision measurement bench; each output is an evidence-bearing instrument reading, not a universal score.
- **Palette:** Instrument Navy `#101A24`; Signal Lime `#B6F36B`; Probe Teal `#4CC9C0`; Warm Gauge `#F0E7D5`; Caution Amber `#FFB85C`.
- **Geometry:** concentric dials, radial ticks, calibration marks, plotted traces and bounded measurement windows.
- **Typography:** compact technical sans for labels; monospaced numerals and identifiers for commands and evidence. Use installed/system fonts only.
- **Graphic signature:** a calibrated gauge whose needle points to a trace, paired with a small evidence-receipt mark. No generic mascot.

## Verified product map
- **Measurement chain:** Host Snapshot → Capability Profile → Measurement Plan → Workload Run → Evidence Receipt.
- **Named surfaces:** Native CLI (`src/cli.c`), Benchmark CLI (`src/benchstats_cli.c`), Architecture Atlas (`src/architecture_atlas.c`), CPU Measurement Suite (`src/cpu_suite.c`), desktop UI (`desktop/pytyliki_desktop.py`).
- **Utilities named by the system control-center document:** `scripts/compare_benchmarks.py`, `scripts/security_audit.py`, `scripts/fuzz_smoke.py`.
- **Repository areas present:** `src/`, `desktop/`, `tests/`, `conformance/`, `fixtures/`, `tools/`, `scripts/`, `docs/`.
- **Workflow files present:** `.github/workflows/ci.yml`, `desktop-build.yml`, `codeql.yml`, `abi-conformance-v1.yml`, `completeness-check.yml`.

## Accuracy boundaries
- A workflow file existing is not evidence that its latest run passed.
- A test directory existing is not a coverage percentage; no coverage number is asserted here.
- Benchmark results are host- and run-specific, not universal rankings.
- Release instructions in the README describe tag-triggered Windows packaging; this atlas does not claim a release is currently published.

## Asset isolation
All Pytyliki artwork in this profile is authored for Pytyliki. Do not reuse its dial, palette, fonts, diagrams or hero artwork in another repository.

## Evidence reviewed
`README.md`, `ARCHITECTURE.md`, `CONTROL_CENTER.md`, repository tree on `main`, and the listed workflow paths. The default branch observed for this repository is `main`.
