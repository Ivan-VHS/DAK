# Duck Installer / Storage / VFS / Init — implementation slice v1

This branch adds a tested host-side provisioning slice and reusable native
interfaces. It does **not** yet turn the current Stage 1 kernel into an
installable daily-driver OS.

## What is implemented here

| Area | Implemented | Not yet implemented |
|---|---|---|
| Duck Installer | Non-destructive GPT layout planner; writes primary/backup GPT and protective MBR to regular image files; verifies CRCs | Partition formatting, root filesystem population, disk discovery, in-kernel installer UI |
| Duck Storage | Bounds-checked C11 block-device dispatch contract; strict memory-backed tests | PCI enumeration, AHCI, NVMe, DMA, interrupts, hotplug, real-device adapters |
| Duck VFS | Mount table, canonical absolute-path checks, longest-prefix mount routing, stat/read/write dispatch | FAT32 or DuckFS driver, persistent storage backend, permission enforcement implementation |
| Duck Init | Initramfs PID1/service-supervision candidate with bounded restart policy and recovery-console script | Kernel CPIO extraction, userspace ELF loader, process creation, exec/wait syscalls, device console |
| Duck Boot Manager | Limine UEFI fallback-path staging into a mounted ESP directory | NVRAM boot-entry management, BIOS disk install, signed boot chain, recovery UI |
| Release QA | Host tests for GPT, block I/O and mount routing; workflow entry point | Proven deterministic ISO rebuild, full BIOS + UEFI installer boot, disk-install/reboot QEMU test |

All kernel-facing interfaces are deliberately separate from host utilities.
A host callback or a passing memory-backed test is not evidence of a hardware
driver or a kernel filesystem implementation.

## Safe image workflow

Plan only; this does not create or modify a disk image:

    python3 native/installer/duck_installer.py plan \
      --image ./duck-test.img --size-mib 8192 --esp-mib 512

Create an 8 GiB sparse image and write GPT. This command requires both explicit
write acknowledgements and refuses block devices:

    python3 native/installer/duck_installer.py partition-image \
      --image ./duck-test.img --size-mib 8192 --esp-mib 512 \
      --create-image --apply --confirm-image-write

Verify primary and backup GPT headers, CRCs and the protective MBR:

    python3 native/installer/duck_installer.py verify-image \
      --image ./duck-test.img

Stage the UEFI fallback loader into an already-mounted ESP directory:

    python3 native/installer/duck_installer.py stage-efi \
      --esp-root /mnt/duck-esp \
      --efi-loader /path/to/BOOTX64.EFI \
      --limine-conf boot/limine.conf \
      --kernel build/dak.elf

The partition writer only prepares a partition table. It does not format the
ESP or root partition, copy a complete Duck root filesystem, install BIOS
boot code, or configure firmware NVRAM. Do not point it at a physical drive.

## Native contract tests

Run:

    make -C native/installer test

The tests use temporary sparse files and memory-backed block/VFS callbacks.
They do not access physical storage.

The existing Stage 1 BIOS/UEFI boot check is available separately:

    bash native/installer/release-qa.sh --iso dist/DAK-Stage1-x86_64.iso

It verifies the SHA-256 sidecar and runs the existing QEMU BIOS + UEFI
Stage 1 smoke test. It is not an installed-disk or userspace acceptance test.

## Release boundary

The canonical boot image still uses Limine and the existing x86_64 Stage 1
kernel. The kernel does not yet unpack the CPIO archive or start PID 1. A
successful Stage 1 QEMU smoke test therefore proves only the Stage 1 boot
contract; it does not prove that the initramfs, installer, VFS, AHCI/NVMe,
or desktop session is running.

Do not publish an "installable Duck OS" release until all of these evidence
gates pass on the exact same commit:

1. A hardware-backed block adapter passes bounded read/write and failure tests.
2. The ESP FAT32 implementation can create, mount, read and write files.
3. The selected Duck root filesystem can be formatted, mounted and populated.
4. Kernel VFS enforces credentials, permissions and mount lifetime.
5. Kernel initramfs extraction starts PID 1 from a validated ELF image.
6. PID 1 launches, reaps and supervises user processes through implemented
   kernel syscalls.
7. The installer writes an image, boots from that installed image and reaches
   the documented userspace marker in QEMU BIOS and UEFI.
8. Two clean ISO builds from the same source revision and SOURCE_DATE_EPOCH
   produce byte-identical outputs; publish SHA-256 and provenance sidecars.
