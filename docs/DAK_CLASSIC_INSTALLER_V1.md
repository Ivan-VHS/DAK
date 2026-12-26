# DAK Classic Installer v1

> For installing Duck OS beside Windows or another existing OS without deleting or resizing existing partitions, use the add-only [Safe Dual-Boot Installer](DUCK_DUALBOOT_INSTALLER_V1.md). The classic whole-disk layout path below is separate and must never be selected as the default second-OS path.

**Status:** safety core and policy contract in implementation; physical installation backend and interactive frontends are not complete.

## One workflow, two presentations

DAK has one installation state machine. The classic text interface and the Mora graphical wizard are presentation adapters over the same ordered stages and native validation results. They must not implement separate disk-selection, partitioning or destructive-confirmation logic.

| Stage | User-visible action | Required verification |
|---|---|---|
| 1. Boot and inspect | Boot from a verified USB or optical image; identify firmware mode and available controllers | Image digest and signature are verified by a trusted verifier; firmware and hardware inventory are captured |
| 2. License and language | Select locale, keyboard layout and accept the license | Acceptance is explicit and recorded for this installation session |
| 3. Select target | Show every detected device with its stable ID, controller, capacity, sector geometry and removable status; a friendly model label may be shown as display-only metadata | Selected target is re-read; it is not the installer source or running boot device |
| 4. Protect data | Identify whether the target contains existing data; confirm a verified backup or verified empty target | Data-safety evidence is explicit; no default "continue" |
| 5. Review layout | Show firmware-matched EFI/BIOS boot, system A, system B, recovery and optional user-data partitions | 64-bit LBA ranges, alignment, overlap, capacity and required partition roles pass validation |
| 6. Confirm destructive action | Display the exact target identity and the proposed changes; ask for ERASE followed by the stable target ID | Typed phrase matches the currently re-read target; no index-only confirmation |
| 7. Stage system | Future backend will create filesystems and copy the signed system payload | Controller driver, block writer, filesystem writer and durable recovery journal must all be qualified |
| 8. Stage boot entry | Future backend will install the firmware-specific boot path | Boot-entry write and readback verification succeed |
| 9. First boot | Remove the installer medium and boot the installed system | Boot device, storage, clock and hardware discovery are checked |
| 10. First-run setup | Set language, time zone, user and network configuration | Configuration is persisted and the first user session starts |
| 11. Complete or recover | Report success, or preserve evidence and roll back | Completion follows verified first boot; failed writes enter recovery, not a false success state |

## Device and storage safety

- Device enumeration order is unstable. The UI may show a friendly ordinal, but the operation is bound to an opaque stable device ID and a full inventory snapshot.
- Before any future destructive action, re-read stable ID, controller ID, capacity, logical/physical sector sizes and device flags. Any difference invalidates the previous selection and confirmation.
- The installer medium and the running boot device are never valid targets. Removable target devices are denied by default and require a separate explicit opt-in.
- Logical sectors of 512 and 4096 bytes are supported by the v1 contract. Capacity and partition positions use 64-bit byte/LBA values. All range checks use subtraction before addition.
- Partition starts are 1 MiB aligned. UEFI layouts contain one EFI System partition; BIOS layouts contain one BIOS boot partition. Both contain exactly one system A, system B and recovery partition. User-data is optional; additional data partitions are supported within the bounded descriptor limit.
- The controller is detected and matched to a qualified driver profile. Users must not be told to switch IDE/AHCI/RAID firmware modes as a generic troubleshooting step. A mode change is considered only when a specific controller/driver compatibility finding and recovery path justify it.
- A filesystem name is not proof of write support. The selector may list only filesystems whose DAK write driver, journaling/recovery behavior and boot-time mount path have passed conformance tests. In particular, the current VFS policy's recognition of FAT32/ext4/NTFS does not establish a qualified installer writer.

## Text and graphical parity

Both modes use the same ordered phase IDs:

discovered → source_verified → license_accepted → target_selected → data_safety_confirmed → layout_reviewed → ready_to_stage → staging → boot_entry_staged → first_boot_pending → first_boot_verified → complete

Before staging, the user may abort without mutation. After a write begins, failure must attempt a verified rollback when the backup and journal are consistent; otherwise the installer stops further writes, preserves evidence and enters recovery.

The text interface must remain usable with keyboard-only navigation and bounded terminal dimensions. The graphical interface must expose the same device identity, evidence, errors, recovery actions and explicit confirmation; it may not hide a destructive decision behind a simplified one-click path.

## Current implementation boundary

The C11 component is a host-testable safety/admission library. The Reaper component is the shared workflow policy. Both are metadata-only. There is no raw block-device writer, formatter, persistent install journal, firmware boot-entry writer or complete installer frontend in this increment. A successful plan or policy decision is not evidence that a disk was changed or that DAK was installed.

## Acceptance

- Valid UEFI and BIOS A/B layouts pass; wrong firmware layout, overlap, bad alignment, out-of-range LBA and oversized descriptor sets fail.
- Installer source, running boot device, read-only target and default removable target fail admission.
- Changed device identity/geometry and a mismatched erase phrase invalidate the operation.
- A disk with data requires a verified backup; an empty disk requires explicit empty-target evidence.
- Missing controller, block, filesystem, recovery-journal or boot-entry readiness returns backend-not-ready.
- Both presentation modes consume the same Reaper phase contract.
- Native tests do not open or write physical devices.

See the NEXT-10 forecast at engineering/next10/dak-classic-installer-v1.md for the evidence-backed implementation horizon.
