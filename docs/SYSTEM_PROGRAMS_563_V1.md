# Duck OS — 563 Reaper system programs v1

## Package contents

The package adds **563 separately importable Reaper (.rpr) system-program entrypoints** in 16 operational groups. IDs are stable and contiguous from 001 through 563. The machine-readable catalog is `catalogs/system-programs-563.v1.json`; the Reaper registry is `DAK/system/system_programs_563.rpr`.

| Group | Programs |
|---|---:|
| Boot and firmware | 35 |
| Process and scheduling | 35 |
| Memory and paging | 35 |
| Filesystem and storage | 35 |
| Network and sockets | 35 |
| Device and driver | 35 |
| Identity and security | 35 |
| Services and IPC | 35 |
| Diagnostics and observability | 35 |
| Packages, updates and recovery | 35 |
| Desktop and input | 35 |
| System configuration | 35 |
| Power and thermal | 35 |
| Backup, archive and volume | 35 |
| Developer and build diagnostics | 35 |
| Maintenance and miscellaneous | 38 |
| **Total** | **563** |

## Reaper interface

Each module exports:

- `manifest()` — stable ID, name, subsystem, read/manage capabilities, effect class and maturity.
- `admission_decision(request, capabilities, previous_sequence)` — delegates to the shared bounded policy runtime.

The request tuple is:

`[abi_version, program_id, principal_id, principal_generation, sequence, action, payload_bytes, dry_run, explicit_operator_consent]`.

Actions are `inspect`, `validate`, `prepare` and `apply`. The runtime checks descriptor shape, program identity, principal identity, sequence continuity, payload bounds and exact capability grants. `prepare` requires dry-run mode. `apply` requires a non-read-only effect, explicit operator consent and (for privileged/device/power effects) `system.admin`.

## Native execution boundary

The 563 modules are **Reaper policy entrypoints**, not 563 finished kernel services or hardware drivers. The repository's language profile assigns Reaper system policy and orchestration, while qualified native providers own privileged mechanisms. Accordingly, mutating requests stop with `native-provider-required`; the Reaper runtime never runs shell commands, mounts filesystems, loads drivers, changes power state or writes host configuration.

The C11 admission library in `src/system_program_policy.c` provides a deterministic pre-dispatch contract for a trusted native descriptor. It checks ABI version, program ID, principal generation, sequence, payload budget, capabilities, dry-run and consent gates. A `PROVIDER_DISPATCH_READY` result is only a decision for the caller; it does not dispatch a provider or perform an effect.

## Verification

The DAK Reaper system-platform workflow imports all 563 modules, compares every module manifest with the registry, runs the policy tests on the reference interpreter and VM, and checks the machine-readable catalog. CMake adds the C11 policy contract test `dak-system-program-policy-v1`.

Native provider qualification, real device access, durable service supervision, and end-to-end OS integration remain separate acceptance gates.
