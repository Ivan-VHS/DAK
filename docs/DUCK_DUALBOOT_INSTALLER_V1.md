# Duck OS safe dual-boot installation v1

## User-facing default

The default installation mode is **Install alongside an existing operating system**. It is not the destructive whole-disk installer. The selected target is a free, unallocated extent on a storage device. The installer adds one new partition inside that extent and formats only that new partition.

The installer must never:

- format a whole disk;
- delete, resize, move, or format an existing partition in this mode;
- format or replace the existing EFI System Partition;
- overwrite EFI/Microsoft/Boot/bootmgfw.efi or remove existing firmware entries;
- choose the installer USB or its own boot volume as the target;
- infer user consent from a preselected row or a generic Next button.

A disk that contains the currently running Windows installation is allowed as a dual-boot target only because the operation is limited to an independently verified unallocated extent. This is different from the destructive installer, which rejects the running system disk.

## Discovery and planning

The platform storage provider supplies a stable disk identity, sector geometry, a partition map generation, exact existing partition ranges, unallocated extents and OS detection results. Enumeration indexes and display names are never used as write targets. OS detection returns a bootable record only when the associated partition and loader path have been identified.

Before installation, the UI shows:

1. disk model, stable identity, capacity, firmware mode and partition table type;
2. every existing partition with its filesystem/role, size and detected OS association;
3. the exact unallocated extent selected for Duck OS;
4. the proposed new partition start, size and filesystem;
5. the existing OS boot entries that will remain in the boot menu;
6. all operations and the backup/recovery destination.

The operator must review the plan and type INSTALL <disk-stable-id> <free-extent-stable-id>. The backend revalidates the disk identity and partition-map generation immediately before any write. A changed inventory invalidates the plan and confirmation.

If there is no suitably aligned unallocated extent of at least 8 GiB, the installer stops. It does not shrink Windows or other filesystems automatically. The user must create unallocated space with a supported filesystem tool first, then reboot the Duck installer.

## Firmware behavior

- **UEFI:** supported only with a GPT target and a discovered EFI System Partition. The backend must copy Duck's loader into a separate vendor directory such as EFI/DUCK/ and create an independent firmware boot entry. Existing EFI files and Windows Boot Manager remain intact.
- **Legacy BIOS + MBR:** supported only through a qualified backend that backs up and verifies the existing boot code first, then installs a chainloading menu that retains detected operating systems.
- **Legacy BIOS + GPT:** allowed only when a qualified BIOS embedding region is present and the backend advertises that capability. Otherwise the mode is rejected.

The firmware adapter is responsible for preserving all prior boot entries and proving that they still resolve after the Duck entry is installed. The UEFI adapter must not replace the fallback boot executable as a shortcut.

## Write ordering and recovery

The only write operations exposed by this mode are:

1. back up and verify the partition-map metadata;
2. back up and verify the current bootloader/firmware boot state;
3. add exactly one partition within the selected free extent;
4. format only that newly created partition;
5. copy and verify the signed Duck OS image on that partition;
6. add the Duck boot entry while preserving existing operating systems;
7. independently verify the resulting boot menu.

The native API intentionally has no whole-disk format or whole-table replacement callback. Platform callbacks are capability-scoped to the selected extent or newly created partition. On a failed boot-entry update, the transaction restores and verifies the previous bootloader state, removes only the newly created Duck partition and verifies its removal. If either recovery action cannot be proved, the result is recovery-required; the installer must stop and show the recovery instructions rather than claiming success.

The backup destination must be a different device from both the target disk and installer source. A backup is verified before partition creation. The backup includes the partition-map metadata and the firmware-specific boot state (UEFI boot entries and required EFI loader files, or BIOS boot code and embedding metadata).

## Build and verification

The host-testable C11 implementation is include/dak/installer/dualboot.h and native/installer/dualboot.c. The white review UI is native/installer/dualboot_ui.c. The contract test is native/installer/tests/test_dualboot.c.

    cmake -S native/installer -B build/installer -DBUILD_TESTING=ON -DDAK_ENABLE_SANITIZERS=ON
    cmake --build build/installer --target dak_dualboot_installer dak_dualboot_installer_tests
    ctest --test-dir build/installer -R dak-dualboot-installer --output-on-failure

These tests use mock storage and firmware providers. They prove planner and transaction contracts; they are not physical-disk, real UEFI NVRAM, BIOS, Windows NTFS shrink, or QEMU install tests.

## Integration boundary

This module is integrated into the DAK native CMake graph and release-source payload. It is a policy/transaction core with injected platform callbacks. The current early boot image does not yet bring up the complete storage, filesystem, input, service and graphical session required to run a physical installer at bare-metal boot. A release must not advertise physical installation as enabled until those backends and the BIOS/UEFI QEMU install/recovery matrix are implemented and independently qualified.
