# DAK Installer v1

> The GPT A/B layout described here is the separate managed-disk install mode. To install alongside an existing OS without touching its partitions, use [Duck OS Safe Dual-Boot Installer](DUCK_DUALBOOT_INSTALLER_V1.md).

## Purpose

DAK Installer has one policy and transaction core with two presentation modes:
a keyboard-oriented text renderer and a framebuffer-oriented graphical renderer.
Both consume the same view model. Storage discovery and privileged device
mutation are supplied by narrow platform backends; neither renderer owns disk
authority.

## Implemented in this branch

- include/dak/installer/installer.h — versioned C11 contracts for disks, source
  images, GPT layouts, storage providers, frontends and transaction callbacks.
- native/installer/installer.c — UEFI/Legacy-BIOS GPT layout planning, 1 MiB
  alignment, sector and overflow checks, exact-target preflight, ordered install
  orchestration, pre-write abort, rollback and recovery-required outcomes. Sanitizer flags are inherited when DAK_ENABLE_SANITIZERS is enabled.
- native/installer/storage_manager.c — storage-provider snapshot validation,
  duplicate stable-ID rejection and stable-ID lookup.
- native/installer/ui.c — text and graphical renderers over injected output and
  canvas callbacks, using the DAK black/white/yellow visual language.
- native/installer/tui_main.c — host-side text preview, with help and version
  commands. It does not open or modify any disk.
- dak/system/installer_frontends.rpr — Reaper policy for boot-mode admission,
  destructive confirmation and transaction transitions.

A shared frontend controller governs Back / Next / Quit transitions. It will not pass the Storage, Layout, Source and Review gates until the target, plan, source verification, backup, recovery path and explicit consent are ready. The console and framebuffer adapters use the same state contract. Reaper's canonical dak/system/installer.rpr imports and re-exports the frontend boot, consent and transaction gates. tests/installer_frontends.rpr exercises those Reaper contracts.

The default layout uses GPT. It reserves GPT metadata and aligns partitions to
1 MiB. UEFI receives an EFI System Partition; Legacy BIOS receives a BIOS Boot
partition. Both layouts include System A, System B and Recovery. User Data is
added when enough capacity remains. Partition output is caller-sized; it is not
limited to a fixed four-entry array. This first layout implementation does not
support MBR partition tables or NTFS.

## Safety model

The native core never opens a host block device and never performs raw writes.
A real platform backend must implement every required callback, including
trusted source verification, backup creation and verification, partition-table
write, formatting, image copy, bootloader installation, post-write readback,
boot-entry publication, rollback and rollback verification. Missing callbacks
fail closed before the first target write.

Admission requires:
1. An eligible stable-ID target: not read-only, mounted, boot media, or the
   currently running system.
2. An x86_64 image descriptor with a SHA-256 digest representation and a
   signature-verification result supplied by a trusted verifier.
3. A separate backup destination and a ready recovery environment.
4. Explicit consent and typed confirmation exactly matching the target's stable
   hardware ID.
5. A valid GPT layout with enough space for both system slots.

The digest parser validates representation only. Cryptographic digest and
signature verification must be performed by the trusted source backend. The
signature_verified field is not self-proof from the image itself; execute()
calls the backend verifier again before target writes.

## Build and test

    cmake -S . -B build -DBUILD_TESTING=ON
    cmake --build build --target dak_installer_core dak-installer-tui dak_installer_tests
    ctest --test-dir build -R dak-installer-contracts --output-on-failure
    build/dak-installer-tui

The C11 test suite uses mock storage and transaction providers to exercise
inventory validation, UEFI and BIOS layout generation, 4 KiB sectors, boundary
rejection, text/graphical rendering, commit, rollback and recovery-required
outcomes. These are contract tests, not physical-disk tests.

## Boot integration boundary

The current Limine/DuckBoot x86_64 Stage 1 validates boot data, initializes
early memory structures and halts. It does not start an initramfs, scheduler,
user process, terminal service, input stack, block driver, partition service,
filesystem formatter/mounter, init supervisor or native compositor session.

For that reason, the text and graphical renderers are ready to be connected to
the future live installer session, but this branch does not claim that either
one is already selectable at bare-metal boot. A bootable installer ISO must
wait for a tested vertical slice:

1. A versioned installer boot profile and signed initramfs.
2. A minimal service handoff with terminal, framebuffer and input support.
3. Read-only block-device discovery and stable device identities.
4. A capability-scoped GPT backend with backup GPT and recovery journal.
5. A supported filesystem formatter/mounter and image-copy implementation.
6. Bootloader deployment and independent post-write verification.
7. QEMU BIOS and OVMF UEFI install/recovery tests before release claims.

NTFS, arbitrary MBR layouts, physical-hardware compatibility and Secure Boot
enrolment are not claimed by this version. No firmware variables or host disks
are modified by the preview executable.
