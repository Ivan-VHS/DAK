# Duck — Operating System Architecture

## Canonical product name

The operating system is named **Duck**. This repository's historical GitHub slug is `DAK`; that slug is not the product name and must not appear as the OS brand in user-facing UI, documentation or package metadata.

**Duck is an experimental x86_64 operating-system foundation**, with a strict distinction between bootable kernel capabilities and host-side development surfaces.

## New organizing idea: Nest

Duck is organized as **Nest**, a capability-first system in which every privileged operation has an explicit owner, authority and audit boundary.

`DuckBoot → DuckKernel → Platform Services → Native Session → Mora`

## Canonical component names

| Name | Responsibility |
|---|---|
| **DuckBoot** | Boot protocol handoff, validated boot information and early memory setup. |
| **DuckKernel** | CPU setup, memory, interrupts, scheduler, process model, syscall dispatch and kernel invariants. |
| **DABI64** | Stable 64-bit native application and system-call ABI. |
| **Capability Ledger** | Authority grants and revocations; possession of a handle is not an implicit global privilege. |
| **Device Fabric** | Bus/device discovery and driver binding contracts. |
| **Service Yard** | User-space service lifecycle and IPC. |
| **Mora** | The canonical Duck desktop shell and user session. |
| **DuckBridge** | Compatibility and launch boundary for supported foreign applications and games. |

## Architectural boundaries

A host-side Qt shell, browser mockup or PWA is a development surface, not proof that Duck's own kernel can run a full desktop session. Documentation and release names must label these surfaces precisely. Mora becomes a native Duck session only when the kernel, graphics stack, input routing, process model and service contracts actually support it.

Kernel code owns privileged policy and mechanisms. User-space services own orchestration and presentation. Reaper owns source-language and compiler semantics; Duck owns its ABI and target runtime. Pytyliki supplies optional hardware evidence for development and diagnostics, not a privileged dependency. OPlague owns supported host driver lifecycle operations, not Duck's kernel driver policy.

## State and event model

Do not create one process-global `SystemNexus`. Kernel subsystems receive explicit references to the narrow capability or context they need. Kernel event records are fixed-size, bounded and safe for early boot; high-frequency telemetry must not allocate or block in interrupt context. IPC is for process boundaries, not a mandatory wrapper around in-process kernel calls.

All external inputs are validated at the boundary: boot metadata, device descriptors, ELF files, syscall arguments, IPC frames and manifests. Failure paths must remain safe before the allocator, scheduler or filesystem is available.

## First vertical slice

1. Establish one reproducible QEMU boot path and record its exact toolchain and boot artifacts.
2. Verify DuckBoot handoff and early memory ownership.
3. Define the smallest DABI64 syscall and user-entry contract that is genuinely implemented.
4. Bring up one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that exist; visibly label host-only panels.
6. Keep tests split into host unit tests, ABI conformance tests and QEMU boot/runtime tests.

## Invariants

- Product name is always Duck.
- No privileged action without an explicit capability check.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host demo is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.
