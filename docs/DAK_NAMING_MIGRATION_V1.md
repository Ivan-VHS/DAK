# DAK identity migration v1

**Canonical operating-system name:** DAK  
**Canonical first-party UEFI loader:** DAKBoot  
**Canonical service namespace:** `dak_services`  
**Canonical system-tools namespace:** `dak_tools`  
**Repository:** `Ivan-VHS/DAK`

## Naming decisions

| Existing name | A — Minimalist | B — Infernal | C — Domain | Selected |
|---|---|---|---|---|
| DuckOS / Duck OS / Dak (as the OS brand) | DAK | DAK Core | DAK Operating System | **DAK** |
| DuckBoot / duckboot | DAKBoot | DAK Forge | DAK Boot Manager | **DAKBoot** |
| duckos_services | dak_services | DAK Service Pact | DAK user-space services | **dak_services** |
| duckos_tools | dak_tools | DAK Tool Forge | DAK system tools | **dak_tools** |
| dakos-boot-iso | dak-boot-iso | DAK Boot Forge | DAK bootable ISO target | **dak-boot-iso** |

The compact product name is the clearest and most accurate choice. Infernal vocabulary is not used where it adds no technical guarantee.

## Canonical interfaces now introduced

- The first-party loader sources live under `dakboot/`; headers use `dakboot/` and the `DAKBOOT_*` / `dakboot_*` naming family.
- The UEFI config is `boot/dakboot.cfg`, the kernel image is `\boot\dak.elf`, and the Limine entry points to `boot/dak.elf`.
- BIOS and UEFI smoke output uses `DAK_BOOT_*` and `DAK_DABI64_RING3_OK` markers. The QEMU acceptance harness expects the same markers.
- The root CMake ISO target is `dak-boot-iso`; previous target spellings remain compatibility aliases.
- `dak_services` is the canonical Python import path and `python -m dak_services` is the canonical module entry point. Existing service code and state are reused; the old import path remains available during migration.
- `dak_tools` is the canonical Python import path and `dak-tools` is the canonical installed command. The previous `duckos` script remains as a compatibility entry point.
- The readiness manifest, validator and tests for the userland vertical slice use DAK names and paths.

## Compatibility boundaries

Some existing names are not display labels. They are public ABI or serialized v1 identifiers. The following categories are deliberately not rewritten by a blind search-and-replace:

- Boot Info v1 types/constants such as `duckos_boot_info_v1` and `DUCKOS_BOOT_INFO_VERSION`.
- Existing public header and symbol namespaces under `include/duckos/`, `kernel/include/duckos/` and `native/abi/include/duckos/`.
- Reaper's published hardware-inventory schema `duckos.hardware-inventory.v1` and its existing `reaper.duckos-hardware-audit.v1` report.
- Existing persisted user state under `~/.local/state/duckos`. The canonical DAK service prefers `~/.local/state/dak`, but will continue using the old directory when it exists and the new one does not; data is never silently copied or discarded.
- Compatibility imports and command entry points documented in this migration.

These are compatibility identifiers, not alternate product names. The next ABI migration must introduce DAK-prefixed header/symbol aliases and a versioned schema before consumers are moved. Do not change struct layouts, syscall numbers, JSON key sets, hashes, or serialized schema IDs without an explicit version transition.

## Separate products and proper names

This operating-system rename does not rename Mora, Potreby, Reaper, Pytyliki, DuckStory, or other separately named products and libraries. A word occurring inside a distinct project or brand is not evidence that the OS name is wrong.

## Verification status

- The DAKBoot source path, configuration, boot markers, CMake wiring, QEMU checks and boot workflow have been migrated together in the current feature branch.
- A dedicated CTest target is wired for DAKBoot arena, configuration and ELF64 contracts.
- Canonical Python import and CLI entry points have been added with legacy import/script compatibility.
- Strict host CTest, package-install tests, full BIOS/UEFI image build and QEMU execution must still pass on the exact branch head before the migration can be called verified.
- The entire repository and all downstream repositories have not yet passed a complete stale-name audit. This document does not claim the ecosystem-wide rename is complete.
