# DAK architecture transition — verified boundaries

**Purpose:** move the current Stage 1 foundation toward one evidence-driven operating system without confusing host applications, reference policy and privileged kernel mechanisms.

## Current source-of-truth map

| Boundary | Canonical implementation | Current authority | Explicit non-goal |
|---|---|---|---|
| Boot and firmware handoff | `boot/`, `kernel/boot/` | Limine Stage 1 entry and validated Boot Info v1 | No process launch or user session |
| Hardware-facing mechanisms | `kernel/arch/x86_64/`, selected `foundation/` units | x86-64 GDT/TSS/IST, exception IDT, UART and frame bootstrap | Not a complete HAL or driver framework |
| Kernel core contracts | `kernel/core/`, `foundation/` | Range, accounting, wait-graph and allocator invariants | No scheduler, syscall ABI or address-space service |
| OS policy | `duckos/kernel/`, `duckos/services/`, `duckos/security/` | Reaper reference contracts | Not privileged enforcement |
| Native mechanism workbench | `projects/pytyliki/` (pinned submodule) | Independently versioned host tooling and ABI | Not an embedded Stage 1 runtime |
| Desktop surface | `mora/native/` | Qt 6 host-native application | Not a kernel compositor or DAK user session |
| Evidence and governance | `.architecture/`, `schemas/`, `tests/`, `.github/workflows/` | Versioned contracts, host tests and QEMU boot tests | A manifest is not proof of runtime capability |

The repository does not contain the proposed `src/hal/`, `src/policy/` or `src/desktop/` tree. The existing paths above are authoritative; creating parallel placeholder trees would increase coupling instead of reducing it.

## Dependency law

The allowed direction is:

`versioned contracts → policy decisions → explicit native interfaces → mechanism implementation`

The kernel must not depend on Qt, browser code, host Python or the Reaper reference runtime. Desktop code may consume versioned system-state contracts but must not reach into kernel implementation details. Pytyliki remains an independently versioned native workbench; its presence as a submodule does not make it a kernel module.

The CMake root now owns both host-test libraries and the freestanding x86-64 Stage 1 ELF. The ISO packager consumes that ELF instead of maintaining a second handwritten compiler/link command. Ninja is the canonical CI generator; the legacy `duckos-boot-iso` target remains as a compatibility alias while workflows migrate.

## Boot-to-host observability

Stage 1 emits two serial events after Boot Info validation and successful early-frame initialization:

- `DAK_KERNEL_READY stage=1` — stable readiness sentinel for automated boot tests.
- `DAK_STATE_V1 version=1 sequence=1 ...` — bounded key/value snapshot containing memory-region and early-frame accounting.

The event travels over the emulated UART and is captured by QEMU's serial log. This is a one-way boot telemetry contract, **not** a working desktop IPC channel, shared-memory transport, uptime service or live memory monitor. The current kernel has no user processes, scheduler, page-table service or capability-gated shared-memory mapping. A live desktop bridge must wait until those prerequisites exist or use an explicitly configured host serial endpoint.

The clock field is deliberately `unavailable`: Stage 1 has no monotonic timer service yet. A boot duration should be measured externally by the QEMU harness rather than fabricated by the kernel.

## Memory and input verification

- Boot Info v1 validates fixed-width fields, region count, sorted non-overlapping half-open ranges, overflow, reserved image coverage and framebuffer/MMIO coverage.
- The Limine adapter rejects null response pointers, excessive entry counts, null map entries and unsupported memory types before copying values into the bounded kernel-owned array.
- The frame allocator accepts only complete 4 KiB pages, accounts separately for usable and reserved RAM, and checks `free + allocated + reserved = managed`.
- These validators cannot prove that arbitrary firmware pointers are mapped and readable before the CPU dereferences them. The boot protocol remains the source of pointer validity; never present a macro around a raw pointer as a substitute for a mapped-span guarantee.

## Identifier and integrity policy

Kernel resource identity remains a fixed-width binary value (currently `uint64_t` where a native identifier is needed). A Kaskad/Vyunenko notation may be introduced as a display codec only after its alphabet, canonical form, range mapping and round-trip properties have executable conformance tests. Human-readable cascade strings must not replace ABI fields or alter PID/page identity.

The existing CRC-32 helper is suitable only for accidental-corruption detection. It is not authentication, tamper resistance or a substitute for a signature. Release signing must use a protected external signing key or CI secret; no private key belongs in the repository.

## CI and merge governance

The canonical local/CI entry point is `scripts/run_dak_ci.sh`:

1. Configure with the `dak-ci` CMake preset and Ninja.
2. Build the C11 host contracts and freestanding kernel ELF.
3. Run CTest, including bounds, allocator, GDT/TSS and IDT coverage.
4. Assemble the ISO through the CMake target.
5. Run QEMU BIOS boot validation and optional UEFI validation when both OVMF paths are supplied.

Auto-merge remains fail-closed. A green build is necessary but not sufficient: the existing policy requires approval by a non-author human reviewer on the exact current head and resolved review threads. Documentation-only exemptions must not weaken kernel, security or architecture gates.

## Deferred architecture gates

| Capability | Required prerequisite before implementation |
|---|---|
| Shared-memory IPC | Process/address-space model, page mapping, rights/capability enforcement, bounded queue semantics and concurrent producer/consumer tests |
| Live desktop telemetry | Stable host transport endpoint, authenticated source identity, versioned parser and reconnect/backpressure behavior |
| Scheduler and uptime | Monotonic hardware clock, interrupt-safe timer path, per-CPU state and scheduler tests |
| Pytyliki diagnostic integration | A versioned invocation/output contract plus an executable native adapter; do not shell out from privileged kernel code |
| Kaskad resource-ID codec | Canonical encoding specification, overflow behavior, uniqueness/range proof and cross-language round-trip tests |
| Artifact signatures | Protected offline or CI-held signing identity, verification policy and reproducible release provenance |

**Transition rule:** each new capability must have an owner, a versioned contract, a native implementation, positive and negative tests, CI evidence and an updated maturity statement. No layer may claim a capability that exists only in a diagram or reference policy.
