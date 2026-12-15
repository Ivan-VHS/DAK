# DAK — Operating System Architecture

## Product identity

**DAK** is an experimental operating-system foundation. Its bootable kernel currently has an x86-64 Stage-1 path; its architecture-neutral kernel core is being separated from per-ISA and per-platform implementations. Host-side desktop, browser reference shell and mobile PWA are distinct execution surfaces. A host application or browser preview is never evidence that the kernel already supports a native interactive session.

The portability target is a family of independently verified processor ports—not one binary that runs unchanged on every processor model. The authoritative matrix and acceptance gates are in [Processor Portability](docs/PROCESSOR_PORTABILITY.md) and the machine-readable processor matrix.

## Primary application

**Mora** is the principal DAK desktop shell and user-session centre. It owns the home screen, application catalogue, search, window/session presentation, settings and system overview. Native launch is enabled only for applications with a validated manifest, compatible runtime and explicit capability policy. The browser preview links to project repositories; it does not claim to launch their native binaries.

## Canonical architecture

    Mora — desktop shell and user-session centre
      ├─ First-party system applications
      ├─ Small utilities and diagnostic clients
      └─ Project workbenches through versioned manifests
    User-space services — session, IPC, files, settings, notifications and packages
    Application frameworks — UI components, lifecycle, localization and capability SDK
    DAK native contracts — ABI, runtime, device and service interfaces
    DAK kernel core — memory policy, scheduling, processes, VFS and authority enforcement
    DAK architecture HAL — CPU, MMU, interrupts, timers, context, atomics and SMP primitives
    DAK platform layer — firmware handoff, board discovery, buses and hardware profiles

## Component responsibilities

| Component | Responsibility |
|---|---|
| **DAKBoot** | Architecture/platform-specific boot handoff, validated boot information and early memory setup. |
| **DAKKernel** | Architecture-neutral memory policy, scheduler policy, process model, syscall semantics and kernel invariants. |
| **Architecture HAL** | Per-ISA CPU setup, page-table mechanics, interrupt/context frames, timers, atomics, TLB/cache maintenance and SMP operations. |
| **Platform layer** | Firmware, memory map, ACPI/Device Tree, interrupt-controller, timer, bus and board discovery. |
| **DABI64** | Stable 64-bit native application and system-call semantics with per-architecture calling convention and ELF backend. |
| **Capability Ledger** | Explicit authority grants and revocations; a handle never implies global privilege. |
| **Device Fabric** | Bus/device discovery and driver-binding contracts. |
| **Service Yard** | User-space service lifecycle and IPC. |
| **Mora** | Canonical desktop shell and native-session experience, gated by implemented kernel capabilities. |
| **DAKBridge** | Compatibility and launch boundary for supported foreign applications and games. |

## Processor portability

The current bootable kernel path is x86-64-specific and now reports its detected CPU profile through the shared descriptor during Stage-1 startup. The existing `foundation/page_table.*` remains the x86-64 four-level PML4 backend, not a universal page-table implementation. DAK is being structured as one common kernel core plus independently implemented ISA and platform ports. The first shared contracts are in `kernel/arch/common/cpu_model.h` and `arch_hal.h`; per-ISA backends populate CPU metadata and implement the versioned HAL operation groups. The first additional targets are AArch64, RISC-V 64 and LoongArch 64, followed by PowerPC 64, s390x and E2K. Legacy 32-bit families require explicit ABI profiles and are not implicit fallbacks.

CPU vendors and models are handled through runtime capability discovery. Each logical CPU has independent topology and feature data so heterogeneous systems can be scheduled safely. Optional SIMD, crypto and virtualization extensions are never assumed by common code. Page sizes, address widths, endianness, interrupt controllers and boot protocols are platform/architecture properties—not global constants.

See docs/PROCESSOR_PORTABILITY.md for the target matrix, source boundaries and release acceptance criteria. A planned target must not be described as supported until it builds, boots, initializes memory/interrupts/timers, verifies SMP where available, runs a native process/service and has hardware evidence appropriate to the support claim.

## Application families

Mora is the only desktop centre; it does not absorb domain logic from its applications. First-party system applications provide files, settings, device management, network, package management, monitoring, backup/recovery and security. Small utilities provide log inspection, process viewing, storage analysis, terminal access and diagnostics. Project workbenches stay in their own repositories and are discovered through versioned manifests.

## Visual system

Use the canonical design-system/ assets and Ivan-VHS black / white / yellow design language. UI consumes semantic tokens for page, surface, raised surface, text, muted text, border, focus, accent, warning and selection. Mora owns shared navigation, window chrome, dialogs, menus, icons, spacing, keyboard behavior and app lifecycle presentation. Every screen defines loading, empty, error, permission-denied, unavailable, offline and recovery states.

## Security and ownership boundaries

Kernel code owns privileged mechanisms and enforcement. User-space services own orchestration and presentation. Applications request capabilities from services; no application receives ambient kernel authority. Every privileged request validates caller identity, capability, parameters and resource bounds. Cross-repository integration uses versioned schemas and process/IPC contracts, never private source imports.

Reaper owns language and compiler semantics. Pytyliki provides optional source-attributed hardware evidence. OPlague owns supported host device/driver lifecycle. VentuSample owns audio and DSP. DAK owns the OS, kernel, system policy and integration boundary.

## First vertical slice

1. Reproduce one QEMU boot path and record toolchain and boot artifacts.
2. Verify DAKBoot handoff and early memory ownership.
3. Define the smallest implemented DABI64 syscall and user-entry contract.
4. Start one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that actually exist; label host-only panels.
6. Keep host unit tests, ABI conformance and QEMU boot/runtime tests separate.

## Invariants

- Product and user-facing OS name is **DAK**.
- No privileged action occurs without explicit capability enforcement.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host preview is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.
- Release readiness requires implementation, tests, documentation and target-specific evidence.
