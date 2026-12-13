# DAK Policy and Native Enforcement Status

**Scope:** current Stage 1 kernel, Reaper reference contracts and native verification visible in this repository.  
**Rule:** Reaper execution proves reference-runtime behavior only. It does not prove a privileged or native kernel capability.

## Reaper contracts

| Contract / source | Status | Automated evidence | Enforcement boundary |
|---|---|---|---|
| Boot Info v1 handoff: `duckos/kernel/boot_info_contract.rpr` | `contract-tested` | Reaper tree-walk and VM runs in `.github/workflows/reaper-contracts.yml`; native Boot Info CTest; QEMU BIOS/UEFI Stage 1 | Native entry calls `duckos_boot_info_validate`; the Reaper contract remains a reference conformance layer |
| DABI64 policy: `duckos/kernel/dabi64.rpr` | `contract-tested` | Reaper reference-runtime execution in `.github/workflows/reaper-contracts.yml` | No claim of a complete native process/syscall runtime |
| Capability broker policy: `duckos/security/capability_broker.rpr` | `contract-tested` | Reaper reference-runtime execution in `.github/workflows/reaper-contracts.yml` | Does not independently enforce kernel address-space or device capabilities |
| Bounded IPC policy: system Reaper contracts | `contract-tested` | System contract suites executed by the Reaper workflow | Native IPC transport and kernel enforcement remain separate work |
| Early memory and virtual-memory policy: `duckos/kernel/memory.rpr` | `planned` | Syntax-checked as part of the Reaper source scan; no claim that the full policy is executed natively | Stage 1 contains only a monotonic early physical-frame allocator; page tables, reclaim and address-space isolation are absent |
| Page-table and address-space management | `planned` | No native paging acceptance test is registered | Requires page-table construction, permission validation and QEMU mapping/fault evidence |
| Recovery-point policy: `policy/specs/storage/recovery_point.rpr` | `policy-specification; CI pending` | Dedicated tree-walk and VM workflow added in `.github/workflows/recovery-point-contracts.yml`; run result pending | No native capture, durable storage, process/session quiescence or restore implementation; `admit-*-plan-only` is not enforcement |

| Five-layer software taxonomy: `duckos/system/software_taxonomy.rpr` | `contract-tested` | Reaper tree-walk and VM assertions in `system_platform_tests.rpr`; JSON Schema validation of `.architecture/software-taxonomy.v1.json` | Reference catalogue only; classification does not implement or enforce the listed subsystems |

## Native Stage 1 enforcement

| Native capability | Status | Source and tests | Evidence limit |
|---|---|---|---|
| Boot Info v1 validation | `kernel-enforced` | `foundation/boot_info.c`, `kernel/boot/entry.c`, `tests/test_boot_info.c` | Validates the current Limine handoff; not a complete boot-service ABI |
| Early 4 KiB physical-frame allocation | `kernel-enforced` | `foundation/frame_allocator.c`, `kernel/boot/entry.c`, `tests/test_frame_allocator.c` | Monotonic allocation only; no free/reclaim, heap or page tables |
| CPU exception IDT vectors 0–31 installation | `kernel-enforced` | `foundation/idt.c`, `kernel/arch/x86_64/interrupts.c`, `boot/test-qemu.sh` | QEMU confirms IDT installation; it does not inject all 32 exception vectors |
| Exception-dispatch fault coverage | `planned` | Handler and assembly entry sources exist; no complete fault-injection matrix | Add controlled QEMU tests for representative error-code and non-error-code exceptions before promoting coverage |

## Promotion requirements

1. `planned → contract-tested`: add a deterministic test, run it in CI and link the exact test target.
2. `contract-tested → kernel-enforced`: implement the same invariant in the native kernel path, test the native call path, and retain QEMU or hardware evidence when privilege/firmware behavior is involved.
3. Narrow the claim when evidence covers only a subset. Never promote a full subsystem from a syntax check, a policy-only Reaper run or a boot marker alone.

This registry is intentionally conservative. It describes evidence present in the repository, not the desired future architecture.
