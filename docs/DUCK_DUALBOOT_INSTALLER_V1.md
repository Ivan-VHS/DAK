# Duck OS safe dual-boot installer

## Scope

The Live image contains a graphical Tk-based Duck Installer session (white surface, graphite text, yellow accents). LightDM can start directly in that session. The normal Mora desktop remains available in the regular DAK image.

The native C11 component in `include/dak/installer/dualboot.h` and `native/installer/dualboot.c` owns the add-only planning contract and transaction callback shape. The Linux platform adapter is `tools/installer/duck_installer_backend.py`; the graphical frontend is `tools/installer/duck_installer_gui.py`.

This implementation is Linux x86_64 userland over kernel-exposed block devices. It has been scoped for QEMU virtio disks first. It is not a native PCI/SATA/NVMe driver and does not imply that every RAID, Intel RST/VMD, USB bridge, SD card, or proprietary controller is qualified. Those are separate device profiles that require actual hardware testing.

## Non-negotiable data-safety rules

- The default flow installs alongside an existing operating system.
- Only a reviewed free, unallocated extent is eligible. The extent must be 1 MiB aligned and at least 8 GiB.
- The installer never shrinks, moves, deletes, or formats an existing partition in this mode.
- The installer never formats an entire disk or replaces the complete GPT.
- The installer adds exactly one GPT partition within the reviewed free extent using `sgdisk --new`.
- ext4 is formatted only on the newly created Duck partition.
- The existing EFI System Partition is mounted only to copy a separate `EFI/DUCKOS` loader; it is not formatted or replaced.
- Existing Windows / Linux boot records are discovered read-only and carried into the new GRUB menu.
- A changed disk identity, sector geometry, partition map, mounted target partition, read-only disk, removable target, installer source, or backup-on-target is a hard stop.
- The plan shows the disk stable ID, free extent, partition start/end, existing OS records, and every operation. The operator must acknowledge the review and type the exact `INSTALL <disk-id> <extent-id>` phrase.
- The backup destination is a writable, mounted block device with a stable `/dev/disk/by-id` identity, separate from the target disk and Live source, with at least 1 GiB free. GPT metadata, first-MiB boot area, and firmware-specific boot state are saved before the target partition is created.
- The squashfs image SHA-256 is captured when the plan is built and recalculated before the first target-disk write. This is a plan-to-execution integrity check, not a publisher signature or Secure Boot attestation.

No free extent means no installation. The installer does not automatically resize Windows or other filesystems. The user must make unallocated space using a separately qualified partition/filesystem tool before returning to the Duck installer.

## Current firmware support boundary

### UEFI + GPT

The target disk must have a discovered EFI System Partition and the Live session must actually be booted in UEFI mode. The adapter backs up the target ESP tree and existing NVRAM entries, installs a loader under `EFI/DUCKOS`, then creates a separate NVRAM entry using `efibootmgr --create-only`. Existing boot entries and Microsoft loader files are verified after deployment and during rollback.

Secure Boot is currently refused. A signed shim/GRUB trust chain and protected signing custody have not yet been qualified. An unknown Secure Boot state is also refused before any target-disk write.

### Legacy BIOS + GPT

The target disk must have a BIOS Boot Partition. The adapter backs up the MBR bootstrap area and BIOS Boot Partition before running the GRUB i386-pc deployment. The previous BIOS bootstrap bytes and embedding partition are restored and checked on rollback.

### Explicitly unsupported

- MBR partition tables are rejected by this backend.
- UEFI on MBR is rejected.
- BIOS+GPT without a BIOS Boot Partition is rejected.
- Secure Boot deployment is not implemented.
- NTFS/exFAT/Btrfs formatting for Duck root is not implemented; the new Duck partition is ext4 only.
- NTFS shrink, partition movement, and automatic free-space creation are not implemented.
- Real Windows boot execution is not part of the current QEMU test image; the test creates a Windows-like EFI loader path and checks that the original file and GRUB chainload record remain intact.
- Physical hardware support beyond Linux kernel-exposed devices is not claimed by QEMU virtio tests.

## Linux backend transaction

1. Inventory stable `/dev/disk/by-id` identities, partition ranges, sector sizes, mount state, free extents, and available boot loaders.
2. Build a plan and capture the source filesystem image SHA-256.
3. Re-read the disk, verify the source/backup/target distinction, and create a backup on another device.
4. Re-read the partition map and image digest immediately before the first target write.
5. Add one GPT partition exactly inside the selected free extent.
6. Format only that partition as ext4 and copy the Live root filesystem.
7. Copy the installed system kernel and initramfs from the unpacked root filesystem; the installer refuses to use a Live-media initrd as the persistent installed-system boot path.
8. Install a separate UEFI or BIOS boot path, retain detected existing OS menu entries, and verify existing partitions were not changed.
9. Record transaction state on the separate backup device.

On a failed transaction the rollback removes only the newly created Duck boot entry and `EFI/DUCKOS` directory (UEFI), or restores the saved BIOS bootstrap and BIOS Boot Partition (BIOS), then removes only the new Duck partition. Every recovery step is checked. If verification fails, the installer returns an error and keeps the backup for manual recovery. The GUI also exposes a recovery action that consumes the saved plan and transaction journal.

The installer does not back up the contents of every Windows/user-data file. The backup described here is the partition-map and boot-state recovery set; the operator should keep a separate full file backup before any storage operation.

## Live graphical session

`tools/installer/build_duck_live_iso.sh` builds the Debian Live x86_64 hybrid ISO. The normal image enables the LightDM Duck Installer session and uses the restricted `duck-installer-root` helper. The Polkit rule grants elevation only for that fixed helper to an active local member of the dedicated `duck-installer` group.

The GUI performs read-only inventory and plan review before enabling installation. The actual storage operations run in a background worker so the UI does not freeze during writes.

## Tests

Host tests:

    python3 -m compileall -q tools/installer
    python3 -m unittest discover -s tools/installer/tests -v
    cmake -S native/installer -B build/installer -DBUILD_TESTING=ON -DDAK_ENABLE_SANITIZERS=ON
    cmake --build build/installer --parallel 2
    ctest --test-dir build/installer --output-on-failure

Build the dedicated integration-test image:

    sudo tools/installer/build_duck_live_iso.sh --qemu-test

Run the BIOS/UEFI QEMU install, first-boot and forced-rollback matrix (root is needed for loop devices):

    sudo tools/installer/test_duck_dualboot_qemu.sh \
      --iso dist/DuckOS-Live-x86_64.iso \
      --ovmf-code /usr/share/OVMF/OVMF_CODE.fd \
      --ovmf-vars /usr/share/OVMF/OVMF_VARS.fd

The QEMU harness creates fresh raw target and backup disks for every firmware/mode case. The special Live image is opt-in, and the guest runner requires an ext4 backup disk labelled exactly `DUCK_QEMU_TEST` with a mode file containing `install` or `rollback`. It does not run against arbitrary physical disks unless the operator explicitly attaches them with that label; never use the special QEMU image on a real PC.

The GitHub workflow `.github/workflows/duck-dualboot-qemu.yml` runs host tests, GUI startup smoke test, Live image build, and BIOS/UEFI virtual install/first-boot/rollback tests. A successful CI run is required before the image can be called QEMU-qualified.

## Release status

The code and workflow are integrated into the DAK branch and PR, but hardware adapters and the complete BIOS/UEFI QEMU test matrix must pass their CI run before installation is advertised as production-ready. QEMU virtio coverage is not a substitute for real controller, Secure Boot, firmware-vendor, Windows-version, or data-recovery hardware qualification.
