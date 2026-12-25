# Duck system programs — 563 Reaper applets

## Package contents

This package registers **563 unique system command entry points across 24 categories** in a single Reaper multi-call userland module.

- Reaper source: `DAK/userland/system_programs.rpr`
- Versioned catalogue: `catalogs/system-programs.v1.json`
- JSON Schema: `schemas/system-programs.v1.schema.json`
- Installed image manifest: `rootfs/usr/share/duck/system-programs.v1.json`
- Reaper contract tests: `tests/reaper/system_program_catalog_tests.rpr`

The module exposes catalogue enumeration, lookup by command name, category filtering, descriptor validation, bounded argument-vector validation, capability checks and a single `run(name, argv, grants, caller_state)` dispatcher.

## Category allocation

| Category | Applets |
| --- | ---: |
| shell | 23 |
| text | 28 |
| filesystem | 40 |
| identity | 25 |
| process | 25 |
| memory | 20 |
| devices | 28 |
| storage | 25 |
| network | 40 |
| diagnostics | 33 |
| packages | 24 |
| services | 25 |
| backup | 18 |
| archive | 20 |
| security | 24 |
| sessions | 20 |
| time | 18 |
| locale | 16 |
| devtools | 20 |
| containers | 20 |
| virtualization | 16 |
| telemetry | 20 |
| power | 13 |
| boot | 22 |
| **Total** | **563** |

## Execution boundary

Four commands are implemented directly in Reaper: `true`, `false`, `help` and `version`.

The other entries are registered brokered applets. Once their capability and caller-state checks pass, Reaper returns a structured request containing the command name, exact argument vector and required capability. It does not run a host shell or imply that a backend exists. Privileged entries are marked in the catalogue and return `service-approval-required`; they need separately reviewed trusted services.

A catalogue entry is not evidence of a finished kernel syscall, driver or native executable. This implementation deliberately keeps that distinction explicit.

## Checks

```sh
python tools/validate_system_program_catalog.py
PYTHONPATH=projects/reaper python -m reaper --check DAK/userland/system_programs.rpr
PYTHONPATH=projects/reaper python -m reaper tests/reaper/system_program_catalog_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm tests/reaper/system_program_catalog_tests.rpr
```

The validator checks the exact count, unique IDs and command names, category totals, JSON Schema, Reaper-source parity and the rootfs manifest copy.
