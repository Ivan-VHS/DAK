# Virtualization Lab v1 — NEXT-10 forecast

**Task:** Integrate QEMU system virtualization and Android AVD startup into DAK's native MORA desktop.
**Branch:** `feature/virtualization-lab-v1-2026-12-11`
**Date:** 2026-12-11
**Current milestone:** implementation committed to the feature branch; build and real guest launch remain unverified.

## Known / Inferred / Unknown

### Known
- DAK contains an x86-64 early boot image and a narrow QEMU Stage 1 smoke script.
- MORA is a separate Qt 6 host application; the mobile project is a companion/PWA foundation, not a complete mobile OS image.
- The native desktop is built with C11/C++20 through `desktop-native/CMakeLists.txt`.
- The repository does not publish a root software license grant; third-party emulator code must not be copied into the repository.
- A native host application registry exists in `mora/apps.json` and is loaded by `ApplicationCatalog`.

### Inferred
- QEMU System Emulator is the best host runtime for PC and cross-architecture ARM guests.
- Android Emulator with an AVD is the practical desktop-host adapter for Android app/system tests.
- Cuttlefish may be useful for Linux/KVM AOSP CI, but it is not required for a first interactive AVD workflow.

### Unknown
- Which QEMU build/version is installed on the user's host.
- Whether Windows WHPX, Linux KVM or macOS HVF is enabled on the user's host.
- Which guest ISO images, Android SDK packages and AVD system images are available.
- Whether the current DAK early-boot ISO proceeds beyond the documented Stage 1 boundary on this host.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect DAK boot, Mora desktop, mobile project, QEMU test and license boundary | Repository evidence collected; distinguish kernel, host shell and mobile surfaces | Incomplete remote file access; inspect exact paths | High | Verified |
| 2 | Select QEMU + Android Emulator as separate guest runtimes | Document x86-64, ARM64 and Android AVD boundary; do not vendor external code | Cuttlefish may be better for AOSP CI; keep as later adapter | High | Verified |
| 3 | Implement a bounded C11 VM profile builder | Tests assert Q35/ARM virt profiles, resource limits, device inventory and safe networking | QEMU command-line compatibility varies by version; pin documented options | High | Implemented; CI pending |
| 4 | Implement the VM controller CLI | CLI validates input, invokes executables without a shell, creates QCOW2 without overwrite, supports Android AVD and cleanup | Windows process trees / host path encoding; validate on Windows CI | Medium | Implemented; CI pending |
| 5 | Add native MORA Virtualization Lab panel | Catalog entry dispatches to native Qt window; start/stop, ISO/firmware/disk fields, AVD list | Qt API/version compatibility; Linux and Windows builds are gates | Medium | Implemented; CI pending |
| 6 | Integrate build, install and packaging | CMake builds C11 manager/CLI; native-desktop CI includes virtualization paths and bundles `dak-vmctl` | Windows package path or generator mismatch; fix via CI evidence | High | Implemented; CI pending |
| 7 | Verify profile, CLI and catalog regression tests | CTest passes manager tests, CLI help/invalid-guest test and desktop catalogue test | Runtime binaries not installed in CI; tests are deliberately host-runtime independent | High | Ready for CI |
| 8 | Boot a Linux/Windows guest and current DAK ISO in QEMU | Confirm guest reaches expected boot milestone and confirm QCOW2 backing image remains unchanged in snapshot mode | No host/QEMU runtime in authoring session; requires host lab or CI VM | Medium | Blocked on host/runtime |
| 9 | Boot Android AVD and exercise reset/cold-boot flow | Existing AVD starts; no-snapshot behavior is confirmed; wipe-data remains explicit | SDK/system image and accelerator vary by host | Medium | Blocked on Android SDK/AVD |
| 10 | Release operational guide and plan next adapters | Install guide, CLI examples, test semantics, DAK maturity limits, and Cuttlefish follow-up are documented | Release should not claim guest boot until real host evidence exists | High | Implemented; external validation remains |

## Current result

- **Implemented:** C11 QEMU profile builder and CLI; QEMU x86-64/ARM64 profiles; virtio display/input/storage/RNG devices; QEMU snapshot mode and network-off default; Android AVD command adapter; Qt panel; app registry; CMake/test/package integration; operational guide.
- **Verified:** repository files and source integration were inspected; branch commits succeeded.
- **Not yet verified:** compilation, CTest, live QEMU boot, Android AVD boot, hardware-accelerator availability and unchanged disk image after a test session.
- **No claim made:** no QEMU/Android runtime has been installed on the user's host from this session; no image has been downloaded or run here.

## Next execution loop

1. Open the pull request and let native-desktop Linux/Windows CI compile the complete integration.
2. Fix any compiler or contract-test failures from CI evidence.
3. Run QEMU on a host with the actual DAK ISO and a disposable QCOW2 disk.
4. Run an Android AVD and capture the AVD/SDK and acceleration report.
5. Refresh this forecast using the observed build and guest-boot results.
