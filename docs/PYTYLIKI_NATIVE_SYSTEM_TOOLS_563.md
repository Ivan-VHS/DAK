# Duck integration: Pytyliki native system tools v1

**Status:** catalogue and interface contract added; native package is not yet installed in Duck.
**Source:** `Ivan-VHS/Pytyliki`
**Source catalogue:** `system_tools/catalog/system_programs.v1.json`
**Mirrored catalogue:** `catalogs/pytyliki-native-tools-563.v1.json`

## Two distinct sets of 563

Duck already has 563 Reaper policy entry points in `system/programs/reaper/system_programs_563.rpr`, with IDs `DKSYS-0001..0563`. Those entries validate and admit requests; they do not execute the underlying native operations.

This integration adds a separate Pytyliki native/userland set with IDs `PYT-SYS-0001..0563`. Reaper remains the policy/orchestration layer. Pytyliki owns low-level bounded mechanisms and read-only evidence. The sets are complementary, not one-to-one, and their capabilities are not interchangeable.

## Included artifacts

- `catalogs/pytyliki-native-tools-563.v1.json` — full 563-entry source catalogue mirrored from Pytyliki.
- `schemas/pytyliki-native-tools-563.v1.schema.json` — versioned schema for the mirror.
- `integrations/pytyliki/native-system-tools.v1.json` — machine-readable boundary, maturity and release gates.

Eight descriptors currently have a tested native bootstrap implementation: catalogue listing/validation and lookup, CRC-32, hex dump, path normalization, text measurement and UTF-8 validation. 555 other descriptors remain specified. A descriptor is not a binary, driver or running system service.

## Security boundary

The package is userland-only and not linked into the freestanding kernel. Default authority is `system.inspect`; unknown tools are denied. File tools accept explicit caller-selected paths and enforce bounded input. No network, disk mutation, package installation, driver loading, MMIO, DMA, firmware writes or other privileged operations are included. Duck must independently revalidate identity, capabilities, quotas, paths and audit state in any future provider.

## Build and release gates

The Pytyliki source branch adds a CMake target and CTest executable. DAK's existing federation pins are not silently advanced by this catalogue-only PR. After the Pytyliki PR is reviewed and merged, update the selected DAK source pin through the federation workflow, run host builds and tests, then add a DABI64 userland service adapter and signed package. No claim of installation, boot integration or 563 running binaries is made by this change.
