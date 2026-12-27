# Potreby repository map

This map distinguishes the active native product from preserved research code, adapters and source references.

## Active product

| Path | Responsibility |
|---|---|
| 02-Current-Source/v0.4.0/ | Canonical native tactical game, roster data, source assets and active product documentation |
| 02-Current-Source/v0.4.0/source/ | Native C++20/X11 application |
| 02-Current-Source/v0.4.0/data/ | Versioned fighter and arena records |
| 02-Current-Source/v0.4.0/reaper/ | Reaper source contracts and authored acceptance suite; runtime execution remains external |
| 03-DAK-Integration/ | DAK host adapter contracts and integration evidence |
| Potreby/ | Historical C++0.1.0 core prototype; built and tested separately in CI |

## Preserved reference material (not in the default build graph)

| Path | Responsibility |
|---|---|
| include/potreby/ | Fixed-point, simulation, runtime, presentation and replay research contracts |
| src/ | Integer simulation, pixel presentation, replay serialization and smoke-runner source |
| tests/ | Historical/reference combat, runtime, snapshot/rollback and replay acceptance tests |
| tools/replay_diff.cpp | First-difference replay comparison source |
| tools/replay_to_json.cpp | Human-readable replay JSON export source |
| src/replay_verify.cpp | Replay verifier command-line source |
| tools/tournament_runner.cpp | Deterministic headless CPU-vs-CPU batch-runner source |

These root-level C++ files are preserved engineering material. The current root CMake graph does not compile them or register their tests; they are not part of the native game package and must not be described as CI-qualified until an explicit build/test target is restored. Potreby/ is a separate historical C++0.1.0 project and is not linked into the active game.

## Engineering and validation

| Path | Responsibility |
|---|---|
| .github/workflows/ | Build, test, sanitizer, release and Reaper-contract workflows |
| tools/validate_data.py | Canonical fighter/arena/project-data validation |
| tools/validate_assets.py | Asset manifest and reference validation |
| tools/validate_ecosystem_calibration.py | Eight-peer revision and ownership-boundary validation |
| tools/release_quality.py | Version, TGZ, CLI, provenance and checksum qualification |
| tools/verify_release.py | Independent ELF, archive-inventory and executable-parity verification |
| tools/repository_audit.py | Read-only hygiene, history, large-file, duplicate and conflict audit |
| docs/ | Architecture, contributor rules, controls, roadmap, audit and release documentation |
| ecosystem/ | Catalogue linking peer source audits and module-weight profiles |
| design-system/ | UI and visual-system references |
| web-surfaces/ | Web-facing composition and Reaper semantic sources |

Art/, Manifests/, Project-Source-Snapshots/, 01-Product-Canon/, dated folders, archives and artwork are preserved for provenance or design reference. Their presence does not make them runtime inputs or grant redistribution rights.

## Build entry points

The root CMake graph builds the active native game and registers Python release, archive, ecosystem and repository-audit suites when Python is available. CI installs Python, so those test gates cannot silently disappear.

The historical Potreby/ project is built and tested in a separate job. It is excluded from the root CPack package.
