# Duck OS — 563 Reaper system programs

**Contract:** `duck.system-program-catalog.v1`  
**Source:** `policy/specs/system/system_program_catalog_563.rpr`  
**Tests:** `policy/tests/system_program_catalog_563_tests.rpr`  
**Status:** catalogued policy entry points; native execution is provider-dependent.

## Included program domains

The registry defines exactly 563 named system-program entry points across fourteen Duck domains. Each entry includes a stable ID, command name, individual exported Reaper entry point, purpose, required capability, effect class, provider contract, argument bound, output bound and explicit `policy-only` maturity marker.

| Domain | Programs |
|---|---:|
| System health and inventory (`system.health`) | 35 |
| Processes, threads and scheduling (`processes`) | 41 |
| Filesystems, volumes and files (`filesystem.storage`) | 58 |
| Memory and virtual memory (`memory.virtual`) | 35 |
| Network and connectivity (`network`) | 48 |
| Devices and hardware inventory (`devices`) | 40 |
| Security, privacy and audit (`security`) | 44 |
| Services, IPC and task scheduling (`services.ipc`) | 42 |
| Packages and system updates (`packages.updates`) | 38 |
| Boot and kernel diagnostics (`boot.kernel`) | 38 |
| Logs, tracing and telemetry (`logs.telemetry`) | 38 |
| Mora desktop and user sessions (`desktop.session`) | 38 |
| Developer and build diagnostics (`developer.tools`) | 34 |
| Backup, snapshots and recovery (`recovery.backup`) | 34 |
| **Total** | **563** |

## Dispatch and safety model

The Reaper module exposes 563 individually addressable `export craft` entry points plus catalog lookup, per-domain enumeration, descriptor validation, uniqueness checks, bounded argv validation, exact capability matching and bounded provider-request envelope construction. It never uses shell parsing, spawns a process, accesses a device, changes a filesystem, starts or stops a service, installs a package, changes boot state or invokes a privileged operation.

- `read-only` entries require their exact declared capability.
- `user-write` and `system-change` entries also require explicit user consent.
- `privileged` entries require a reviewed trusted-service boundary; user-space grants do not execute them.
- Native providers must independently re-check caller identity, target scope, object generation, capability, resource reservation, ABI and provider readiness before any effect.
- Missing or unimplemented providers must fail closed. Catalog presence is not provider presence.

## Loading boundary

This change adds the Reaper policy source and conformance suite to the DAK repository and wires the test into the Reaper system-platform CI workflow. The entries are discoverable and testable as policy; they are **not** 563 native ELF executables installed into a bootable Duck image. Native execution requires provider implementations, packaging, target builds and hardware/emulator evidence.

## Verification

The system-platform workflow checks the new source and test file, runs the conformance suite with both the Reaper reference runtime and VM, and requires the exact marker `DUCK_SYSTEM_PROGRAM_CATALOG_563:PASS` from both engines.
