# DAK — System Core

**DAK** is an experimental x86_64 operating system. **Mora** is its single desktop shell and session centre. Kernel, native contracts, user-space services and host interfaces are separate execution layers; a browser or host desktop preview is never proof of a native kernel session.

**DAK** is an experimental operating-system foundation. Its bootable kernel currently has an x86-64 Stage-1 path; its architecture-neutral kernel core is being separated from per-ISA and per-platform implementations. Host-side desktop, browser reference shell and mobile PWA are distinct execution surfaces. A host application or browser preview is never evidence that the kernel already supports a native interactive session.

The portability target is a family of independently verified processor ports—not one binary that runs unchanged on every processor model. The authoritative matrix and acceptance gates are in [Processor Portability](docs/PROCESSOR_PORTABILITY.md) and the machine-readable processor matrix.

**DAK is an experimental x86_64 operating-system foundation**, with a strict distinction between bootable kernel capabilities and host-side development surfaces.

**Mora** is the principal DAK desktop shell and user-session centre. It owns the home screen, application catalogue, search, window/session presentation, settings and system overview. Native launch is enabled only for applications with a validated manifest, compatible runtime and explicit capability policy. The browser preview links to project repositories; it does not claim to launch their native binaries.

DAK is organized as **Nest**, a capability-first system in which every privileged operation has an explicit owner, authority and audit boundary.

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

## 128-Level Logical Address Fabric and Runtime VM

DAK's logical address namespace is a path-compressed radix-512 tree with 128 nine-bit components plus a 12-bit page offset (1,164 bits total). It is a structured logical key, not a pointer or an integer that can be cast to `uintptr_t`. The C11 resolver is in `foundation/dak_address_fabric.*`; branches occur only where full 128-component keys diverge, so a single mapping uses one leaf metadata node.

The active x86-64 address-space manager is `kernel/arch/x86_64/address_space.*`. It binds each logical key to a 4 KiB physical frame and a normal 64-bit CPU virtual address in a per-process mapping window beginning at 64 TiB. The default window is bounded to 4,096 pages (16 MiB). Map zeroes the frame, installs a PTE in that process's private page-table root, then commits the logical binding. Resolve cross-checks the logical record against the hardware PTE before returning the linear address.

Each process owns a distinct four-level PML4 root. Supervisor-only kernel PML4 subtrees are borrowed from the kernel root; process operations cannot mutate or free them. The kernel remains their owner and may update shared supervisor mappings. User PML4 slot 128 is reserved for the private mapping window and must be empty in the kernel template. The same logical key in different process roots may use the same CPU virtual slot but resolves to a different physical frame. W+X is denied; when NX is unavailable, writable user mappings are denied rather than silently becoming executable.

The x86-64 hardware backend still walks four levels and 48-bit canonical addresses. It detects and rejects active LA57 rather than pretending the logical 128 levels are hardware page levels. CR3 activation switches roots; the current activation tracker is single-CPU and serialized. SMP per-CPU root tracking, TLB shootdown, scheduler context-switch wiring and user CPL3 launch are follow-on work. DABI64 pointer layout remains unchanged.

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
| **Mora** | The canonical DAK desktop shell and user session. |
| **DAKBridge** | Compatibility and launch boundary for supported foreign applications and games. |

## Processor portability

The current bootable kernel path is x86-64-specific and now reports its detected CPU profile through the shared descriptor during Stage-1 startup. The existing `foundation/page_table.*` remains the x86-64 four-level PML4 backend, not a universal page-table implementation. DAK is being structured as one common kernel core plus independently implemented ISA and platform ports. The first shared contracts are in `kernel/arch/common/cpu_model.h` and `arch_hal.h`; per-ISA backends populate CPU metadata and implement the versioned HAL operation groups. The first additional targets are AArch64, RISC-V 64 and LoongArch 64, followed by PowerPC 64, s390x and E2K. Legacy 32-bit families require explicit ABI profiles and are not implicit fallbacks.

CPU vendors and models are handled through runtime capability discovery. Each logical CPU has independent topology and feature data so heterogeneous systems can be scheduled safely. Optional SIMD, crypto and virtualization extensions are never assumed by common code. Page sizes, address widths, endianness, interrupt controllers and boot protocols are platform/architecture properties—not global constants.

See docs/PROCESSOR_PORTABILITY.md for the target matrix, source boundaries and release acceptance criteria. A planned target must not be described as supported until it builds, boots, initializes memory/interrupts/timers, verifies SMP where available, runs a native process/service and has hardware evidence appropriate to the support claim.

## Application families

A host-side Qt shell, browser mockup or PWA is a development surface, not proof that DAK's own kernel can run a full desktop session. Documentation and release names must label these surfaces precisely. Mora becomes a native DAK session only when the kernel, graphics stack, input routing, process model and service contracts actually support it.

Kernel code owns privileged policy and mechanisms. User-space services own orchestration and presentation. Reaper owns source-language and compiler semantics; DAK owns its ABI and target runtime. Pytyliki supplies optional hardware evidence for development and diagnostics, not a privileged dependency. OPlague owns supported host driver lifecycle operations, not DAK's kernel driver policy.

Use the canonical design-system/ assets and Ivan-VHS black / white / yellow design language. UI consumes semantic tokens for page, surface, raised surface, text, muted text, border, focus, accent, warning and selection. Mora owns shared navigation, window chrome, dialogs, menus, icons, spacing, keyboard behavior and app lifecycle presentation. Every screen defines loading, empty, error, permission-denied, unavailable, offline and recovery states.

## Authority and repository boundaries

Kernel code enforces privilege; services orchestrate; applications request capabilities. Every privileged request validates caller, capability, parameters and resource bounds. Cross-repository exchange uses versioned schemas and IPC, never private source imports. **Reaper** owns language/compiler semantics; **Pytyliki** supplies optional hardware evidence; **OPlague** owns supported host device/driver lifecycle; **VentuSample** owns audio/DSP. DAK owns the OS, kernel policy and integration boundary.

## Language implementation map

The versioned language ownership, current maturity and promotion gates for all 19 platform layers are recorded in [DAK language stack v1](docs/DUCK_LANGUAGE_STACK_V1.md). The native catalogue is exposed through `include/dak/platform/language_stack.h` and validated by the `duck-language-stack-contracts` CTest target. A language assignment is not proof of a complete compiler backend, driver or hardware-qualified subsystem.

1. Establish one reproducible QEMU boot path and record its exact toolchain and boot artifacts.
2. Verify DAKBoot handoff and early memory ownership.
3. Define the smallest DABI64 syscall and user-entry contract that is genuinely implemented.
4. Bring up one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that exist; visibly label host-only panels.
6. Keep tests split into host unit tests, ABI conformance tests and QEMU boot/runtime tests.

DAK is the host and application platform for the current Ivan-VHS portfolio. The eleven external repositories are pinned in `federation/repositories.v5.json` and are exported as ordinary source snapshots under `source-portfolio/<RepositoryName>/`. Their source history and licenses remain attributed to their upstream repositories; these files are not copied into the kernel.

- Product name is always DAK.
- No privileged action without an explicit capability check.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host preview is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.


## Ivan-VHS portfolio architecture

This repository follows the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md). Its local layer and ownership map is recorded in [docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md](docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md), with the machine-readable profile at [.vhs/repository-architecture.v1.json](.vhs/repository-architecture.v1.json). These are architecture and path maps, not claims that every planned capability is already implemented.
