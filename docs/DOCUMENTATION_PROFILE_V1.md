# DAK — Documentation Profile v1

> **Purpose:** make every system, kernel, ABI, driver, boot, desktop and application document understandable on its own while preserving Duck OS implementation boundaries and boot/runtime evidence.
>
> **Role:** repository-specific editorial profile. The shared normative rules are defined in this repository's [Unified Documentation and Semantics Standard v1.3](UNIFIED_DOCUMENTATION_STANDARD.md).

## Reader context

DAK is the repository for the Duck operating system. It contains low-level C11 kernel and boot foundations, system contracts, native services and drivers, application integration, and the Mora desktop shell. The operating system is named **Duck**; DAK is the repository name.

## Facts every relevant page must keep explicit

- Identify the layer: bootloader, kernel, memory manager, scheduler, syscall, DABI64, process/userland, VFS, driver, service, Mora shell, application, installer or host test.
- State the CPU architecture, boot protocol, privilege level, compiler/toolchain, build target and platform assumptions relevant to the page.
- Preserve ABI version, calling convention, register/stack contract, structure layout, integer widths, alignment, ownership, syscall number, error value and binary format exactly.
- Distinguish host-tested code from emulator evidence, real-hardware evidence, bootable image and installable release. A successful CMake build is not proof of a complete bootable OS.
- Mark every kernel/driver/service capability as specified, partial, implemented or verified at its actual layer.
- For memory and process behavior, state address-space ownership, alignment, permissions, lifetime, bounds, synchronization and failure behavior.
- For graphics and desktop behavior, distinguish Mora UI state from compositor, window manager, GPU driver, display server and hardware acceleration backends.
- For applications and compatibility layers, identify the process boundary, ABI, package source and required services; do not imply that a file format or compatibility project is fully supported without evidence.

## Recommended visual treatment

| Document subject | Useful visual |
|---|---|
| Boot path | Firmware → bootloader → kernel → init → services → Mora, with current evidence gates. |
| Kernel architecture | Layered diagram with ownership and dependency direction. |
| DABI64/syscall | Caller → ABI entry → dispatcher → service → return/error sequence. |
| Memory management | Physical/virtual mapping diagram with address ranges and permissions. |
| Driver model | Kernel contract → driver/provider → device and user-visible service. |
| Release readiness | Matrix separating build, boot, hardware, desktop and install evidence. |

## Self-contained page pattern

1. At a glance: system layer, purpose, implementation maturity and target.
2. Preconditions: architecture, boot mode, compiler, configuration and hardware/emulator requirements.
3. Contract: exact structures, registers, syscalls, state transitions or service API.
4. Lifecycle: who owns each object and how it is created, used and released.
5. Failure and security: errors, privilege, isolation, recovery and non-goals.
6. Evidence: exact build/test/boot command, target, revision and observed result.

## Acceptance

- [ ] The page identifies the Duck OS layer it describes.
- [ ] Host, emulator and physical-hardware evidence are not conflated.
- [ ] ABI, memory, boot and binary details are exact and locally explained.
- [ ] A plan, UI mock-up or capability ledger is not presented as a shipped kernel feature.
- [ ] Mora is described as the desktop shell, not as a substitute for kernel/compositor implementation.
