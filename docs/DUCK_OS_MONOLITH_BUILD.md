# Duck OS — canonical monolithic product graph

**Product:** Duck OS  
**Repository:** DAK  
**Build contract:** one root CMake graph, one root Makefile entry point, one supported Stage 1 image target.

## What “one monolithic OS” means

Duck OS is one operating-system product and one release graph. It is not one privileged process or a single executable containing every desktop application. The kernel, ABI, services, compositor/session, Mora shell and applications remain explicit modules and trust zones inside the same product.

The boundaries are deliberate:

- **Boot and platform** own the boot protocol, validated handoff and early architecture setup.
- **Duck kernel** owns privileged memory, CPU, interrupts, scheduling, process, VFS, syscall and capability mechanisms.
- **DABI64/native contracts** define the process and service boundary.
- **User-space services** own IPC, storage, settings, network, packages and lifecycle orchestration.
- **Mora** is the single desktop/session centre. It owns shell presentation and launches applications through declared capabilities.
- **First-party applications** own domain workflows and use shared services.
- **DuckBridge** is the bounded compatibility and launch boundary for supported foreign applications.

No application, host utility, browser preview or workbench is promoted to kernel code merely to make the source tree appear monolithic. Reaper remains the programming language/toolchain; its OS-specific programs in this repository are Duck-owned integration sources. Pytyliki, OPlague, VentuSample and other workbenches retain their declared user-space/device boundaries.

## One official build entry point

From a Linux x86_64 build host with the dependencies listed in [boot/README.md](../boot/README.md):

~~~sh
make duck-os
~~~

This runs the available native and contract checks in sequence, then builds the supported BIOS/UEFI Stage 1 image. The individual operations are:

~~~sh
make duck-os-check
make duck-os-image
~~~

For the native CMake and Stage 1 image layer, the equivalent CMake entry points are:

~~~sh
cmake --preset duck-os
cmake --build --preset duck-os
ctest --preset duck-os
~~~

The Makefile entry point is the complete repository-level check: in addition to the CMake/CTest graph it runs Python package, repository-validator and Mora browser-shell checks. The CMake preset covers native CMake contracts and the Stage 1 image only.

**duck-os** is the product composition target. **duck-os-contracts** builds the root-owned native libraries; **duck-os-check** builds the registered test executables and runs CTest; **duck-os-image** is the one supported x86_64 Stage 1 image target. Legacy target names remain available for existing automation, but new scripts should call the Duck OS names.

The canonical image source list is maintained by [boot/build-iso.sh](../boot/build-iso.sh), and the image smoke path is [boot/test-qemu.sh](../boot/test-qemu.sh). CI's boot-image workflow must build the image through the CMake **duck-os-image** target rather than invoking a parallel image builder.

## Build paths that are not yet consolidated

**native/Makefile**, **native/kernel/Makefile** and **native/scripts/build-iso.sh** form a second, earlier bring-up path with its own kernel ELF and initramfs staging. The root Makefile no longer invokes it as a second OS image. It is retained, not deleted, because its source contains useful work that has not yet been migrated with parity evidence into the root **kernel/** boot graph.

Do not combine the two kernels by copying source files into one privileged binary. Migrate one mechanism at a time, with tests and QEMU evidence, then retire the duplicate path only when the root boot target owns the equivalent behavior.

The ecosystem release packager (**dak-release-iso**) is a source/host-tool delivery workflow. It is not the canonical boot image and must not be used as evidence that the booted kernel launches a complete desktop.

## Verified scope and explicit gaps

The supported image is still **Stage 1**, not a complete daily-driver operating system. Its current boot contract validates the Limine handoff, establishes early x86_64 state, installs exception diagnostics, initializes bounded kernel foundations and reaches the Stage 1 marker. The QEMU script checks boot evidence for its declared BIOS/UEFI profile.

The current image does **not** yet demonstrate a complete running user session. In particular, the boot documentation states that the kernel does not yet unpack/mount the initramfs, create PID 1, start a service supervisor or launch Mora. A bootable ISO or host-native Mora window does not prove those paths exist in the running Duck kernel.

The complete-product acceptance path is:

1. Reproducible BIOS/UEFI boot and validated handoff.
2. Owned page tables, physical/virtual memory management and tested fault handling.
3. Kernel-enforced process model, Ring 3 transitions, DABI64 syscall dispatch and capability checks.
4. Mounted root filesystem and initramfs handoff to PID 1.
5. Service supervisor, bounded IPC, persistence and restart/recovery behavior.
6. Native display/input stack, compositor/window manager and a real Mora session.
7. Package/update/rollback, device and driver lifecycle, security policy and release signing.
8. End-to-end QEMU and target-hardware qualification, with the tested profile and evidence recorded.

Each feature remains labelled by evidence: **specified**, **implemented**, **tested**, **integrated** or **release-verified**. A PR, source file, parser, catalog entry or host preview does not promote a capability by itself.

## Source federation is not runtime integration

The v4 federation registry records pinned upstream versions and their responsibilities. At the reviewed **main** baseline (**24665c5050a24a797ec51b19de616efb63de25ee**), the Git tree contained no tracked **source-portfolio/** entries, despite the previous README wording. The registry is therefore provenance metadata until the synchronizer exports the exact pins and a materialization receipt validates the inventories.

Existing **projects/** copies and other user-space workbenches must be checked against their upstream pin before being treated as exact snapshots. Imported source is not compiled or executed automatically, and presence in DAK does not make a workbench part of the kernel.

See [repository federation](REPOSITORY_FEDERATION.md), [architecture](../ARCHITECTURE.md), [implementation status](IMPLEMENTATION_STATUS.md) and [bootable image status](BOOTABLE_IMAGE.md) for the authoritative source and maturity boundaries.
