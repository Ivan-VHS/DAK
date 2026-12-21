# DAK — Competitive Readiness and Release Qualification

**Baseline:** 2026-12-15. This document separates kernel evidence from host-side desktop, browser and mobile previews. A host application release is not a DAK operating-system release.

## Product promise

DAK is the operating-system project. Mora is the desktop shell and session centre. The product must progressively prove a bootable kernel, stable native ABI, safe user-space services, device support and a coherent native session. Host-side Qt, browser and PWA shells are useful development surfaces but do not prove kernel capability.

## Current documented scope

The repository describes an experimental x86_64 boot path, Limine handoff and Boot Info validation, early frame allocation, bounded boot audit journal, capability-ledger initialization, tested native contracts, and separate host desktop/browser/mobile surfaces. Existing documentation explicitly states that process/syscall authority enforcement and a complete native desktop session are not yet established by the early boot and host-shell work.

## P0 — Publish a reproducible boot qualification matrix

For each claimed target, record:
- machine or emulator, CPU architecture/features and firmware mode;
- bootloader version/configuration and image hash;
- kernel commit, compiler/linker versions and build options;
- memory map, boot handoff validation and boot-stage results;
- serial/debug output, expected milestones and failure code;
- whether the result is emulator-only, development hardware or supported hardware.

Add negative fixtures for malformed boot metadata, invalid ranges, unaligned/overflowing memory descriptors and missing required boot structures. A successful compile is not boot evidence; a host shell launch is not kernel evidence.

## P0 — Stabilize the native substrate before expanding surfaces

Prioritize explicit contracts and tests for physical/virtual memory, page-table permissions, address-space isolation, allocator lifetime, interrupt entry/exit, scheduler invariants, syscall argument validation, VFS boundaries and driver ABI versioning. Every resource count, address width and mask must follow the actual target ABI and supported hardware, never an arbitrary small ceiling.

Keep experimental address-space features behind clearly documented target capability checks. Ensure that wider logical address fabrics do not claim wider physical addressing or hardware support unless the processor and page-table implementation establish it.

## P1 — Separate kernel, services and Mora

- Keep kernel mechanisms minimal and privileged.
- Move package management, settings, notifications, file browsing and application lifecycle into user-space services.
- Define versioned IPC and capability manifests for service calls.
- Make Mora expose loading, empty, offline, permission-denied, crash and recovery states.
- Do not let a browser/PWA preview execute privileged actions or masquerade as a native session.
- Qualify windowing/compositor, input, graphics and audio independently.

## P1 — Define a hardware and compatibility ladder

Start with a documented emulator target, then add specific physical machines only after boot, memory, interrupts, storage and input evidence exists. Publish supported/experimental/untested labels per device class. Add reproducible smoke tests for shutdown/reboot, storage integrity, process lifecycle and recovery as those subsystems land.

## Release gate

- [ ] Bootable image is attached to a versioned release with checksum and source revision.
- [ ] Boot succeeds on each advertised target with retained logs.
- [ ] Memory and privilege invariants have positive and negative tests.
- [ ] Unsupported kernel services fail explicitly.
- [ ] Host desktop/browser/PWA labels are accurate.
- [ ] Native session claims are backed by end-to-end hardware or emulator evidence.
- [ ] Recovery and installation instructions are tested.

## Metrics

Track boot success / attempts per target, boot-stage failure distribution, allocator/page-table test coverage, crash-free kernel test duration, supported hardware count with exact evidence, and reproducibility of image builds. Avoid aggregate compatibility claims without named devices and firmware versions.
