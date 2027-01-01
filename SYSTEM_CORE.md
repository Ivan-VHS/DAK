# Duck — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

The manifest contains the migrated 100-item architecture register as ten subsystem-owned requirement groups. Original acceptance, status and evidence data remain attached to their owning modules; this is traceability, not a completion score.

This repository is organized as a domain-owned modular monolith. The composition root coordinates the subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `boot-and-platform`

Boot contract, boot information and architecture-specific entry boundary.

Sources: `DAK/kernel/boot.rpr`, `DAK/kernel/boot_info.rpr`, `DAK/kernel/arch/x86_64.rpr`

Verification: `DAK/kernel/native_stack_contract_tests.rpr`
### `memory-and-process`

Physical/virtual memory, process address spaces and ownership.

Sources: `DAK/kernel/physical.rpr`, `DAK/kernel/memory.rpr`, `DAK/kernel/vm.rpr`, `DAK/kernel/process.rpr`

Verification: `DAK/system/application_core_tests.rpr`
### `execution-and-ipc`

Scheduling, threads, bounded IPC and syscall admission.

Sources: `DAK/kernel/scheduler.rpr`, `DAK/kernel/threads.rpr`, `DAK/kernel/ipc.rpr`, `DAK/kernel/syscall.rpr`

Verification: `DAK/kernel/native_stack_contract_tests.rpr`
### `system-services`

VFS, device services, compositor, supervisor and recovery integration.

Sources: `DAK/system/onecore.rpr`, `DAK/kernel/sovereign_kernel_v1.rpr`, `.architecture/kernel-subsystems.v1.json`

Verification: `DAK/system/onecore_tests.rpr`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.
