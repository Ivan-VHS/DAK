# Duck OS — 563 Reaper system programs

This package adds **563 stable Reaper policy entrypoints** to `DAK/system/programs_563.rpr`.

## Coverage

| Domain | Programs |
|---|---:|
| Boot and recovery | 31 |
| Process and scheduler | 37 |
| Memory and performance | 31 |
| Storage and filesystems | 44 |
| Devices and hardware | 35 |
| Networking and connectivity | 41 |
| Security and identity | 41 |
| Packages and updates | 31 |
| Monitoring, telemetry and logs | 34 |
| Power and thermal management | 23 |
| Users and sessions | 26 |
| Desktop and display | 31 |
| Virtualization and containers | 24 |
| Backup and restoration | 24 |
| Developer and diagnostic tools | 37 |
| Automation and scheduling | 23 |
| Configuration and localization | 31 |
| Interprocess communication | 19 |
| **Total** | **563** |

## Files

- `DAK/system/programs_563.rpr` — catalogue, common admission policy and 563 individually exported `craft` entrypoints.
- `catalogs/system-programs-563.v1.json` — stable IDs, capabilities, risk levels, limits and maturity records.
- `schemas/system-programs-563.v1.schema.json` — versioned JSON Schema contract.
- `tools/validate_system_programs_563.py` — standard-library parity and integrity validator.
- `.github/workflows/system-programs-563.yml` — CI gate for every change to the package.
- `DAK/system/composition_root.rpr` — imports the module and validates its catalogue as part of system composition.

## Admission contract

Every entrypoint accepts the same bounded interface:

```text
(request, grants, caller_state, explicit_approval, adapter_verified)
```

It validates the descriptor, argument-list bound, running caller state, required capability, adapter verification, and explicit approval for mutating operations. It returns a `DUCK_SYSTEM_PROGRAM_PLAN_V1` record for a trusted native broker. Unknown IDs and failed checks are denied.

## Execution maturity

The 563 entrypoints are implemented as Reaper policy and planning functions. They do **not** claim to be 563 completed native binaries or drivers. No direct syscalls, process creation, device writes, filesystem mutation or network operations are performed by this policy module. The native broker must independently validate the plan, enforce OS-level permissions, and provide the actual hardware/kernel implementation before a program can execute a system action.

## Validation

Run locally:

```sh
python tools/validate_system_programs_563.py
```

The validator checks exact cardinality, uniqueness, contiguous ordinals, category totals, schema envelope, Reaper catalogue parity, all 563 wrapper bodies, and composition-root integration.
