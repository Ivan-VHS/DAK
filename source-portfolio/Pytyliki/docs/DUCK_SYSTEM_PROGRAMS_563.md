# Duck system programs — Pytyliki source package v1

**Canonical owner:** `Ivan-VHS/Pytyliki`  
**Target OS:** **Duck**  
**Language:** **Pytyliki**  
**Catalogue size:** 563 unique system-program contracts

## What is delivered

- A versioned catalogue of exactly 563 distinct system utilities across 20 system domains.
- A 16-function Pytyliki Core v1 foundation module covering checked arithmetic, bit operations, bounded memory views, UTF-8/text inspection, explicit I/O handles, atomics and telemetry.
- A JSON Schema for the catalogue.
- A CMake/CTest source-check target and a negative fixture proving that a missing I/O effect is rejected.
- A DAK-side ID projection and versioned integration contract.

## Maturity — read this before enabling anything

The current Pytyliki Core v1 frontend is a bounded parser and type/effect checker. It verifies source declarations and intrinsic calls. It **does not** generate machine code, link an executable, execute a source function or provide a runtime adapter for these 563 utilities.

Accordingly, all 563 entries are marked `contract_only`, with `runtime_adapter=not_connected`, `native_emission=not_available` and `execution_policy=deny`. The foundation module is source-checked, not an executable system library. DAK registers the catalogue only; it does not install 563 binaries or expose them as runnable commands.

The target records x86_64 / DABI64 as the intended integration profile. DABI64 compatibility is not yet qualified for this Pytyliki source surface.

## Safety boundary

All host interaction must arrive through explicit capability handles. Catalogue membership is not authority. The default policy is deny. The current source module has no ambient filesystem, process, network, device or kernel authority.

MMIO writes, DMA mapping, firmware writes, kernel-module loading, unattended package installation, automatic filesystem repair and unattended reboot remain forbidden. Read-only inventory and planning are the first integration stage; any future mutation requires a separately granted capability, target-specific evidence, an audit trail and a recovery plan.

## Domains and counts

| Domain | Programs |
|---|---:|
| boot-recovery | 24 |
| process-job-control | 32 |
| memory-management | 28 |
| storage-filesystem | 38 |
| package-management | 22 |
| security-identity | 34 |
| networking | 36 |
| hardware-device | 36 |
| system-diagnostics | 36 |
| configuration-environment | 28 |
| user-session | 22 |
| desktop-input | 24 |
| text-data | 32 |
| backup-integrity | 20 |
| developer-build | 32 |
| resource-power | 28 |
| virtualization-isolation | 22 |
| service-ipc | 26 |
| archive-compression | 20 |
| system-management | 23 |
| **Total** | **563** |

## Build and verify

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target pytyliki-source-check
ctest --test-dir build --output-on-failure -R duck-system-foundation
```

The positive test checks all 16 function definitions. The negative fixture is expected to fail because it calls `io.read` without declaring `io_read`. A passing source check is not evidence of code generation or runtime behavior.

## Required next implementation gates

1. Version and implement bounded control flow, local data structures, imports/modules, ownership and result/error propagation in the Pytyliki language contract.
2. Define the capability-handle ABI and host adapters for each OS service family; preserve deny-by-default and bounded resource contracts.
3. Implement typed IR, independent verification, deterministic x86_64/DABI64 lowering and object/linker integration.
4. Execute reference semantics and native conformance tests for every promoted utility, including malformed input, overflow, cancellation, deadlines, restart and rollback cases.
5. Connect the DAK service manager, capability broker, package database and sandbox only after target-specific CI and boot-path evidence pass.

Promotion is per program and per target. Catalogue count alone never promotes maturity.
