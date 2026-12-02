![Ivan-VHS / DAK](assets/ivan-vhs-brand.svg)

# DAK

**An x86-64 OS foundation you can verify.**

DAK is an experimental operating-system foundation built in explicit, testable layers. Its current kernel milestone is a real Stage 1 boot path: firmware handoff validation, early exception handling and physical-frame allocation, exercised in QEMU under BIOS and UEFI.

**For:** systems programmers, kernel developers and OS researchers who want implementation evidence—not a desktop-OS promise.

**Core loop:** `Boot → Verify → Extend`

[Boot guide](docs/BOOTABLE_IMAGE.md) · [Kernel status](docs/IMPLEMENTATION_STATUS.md) · [Architecture](docs/README.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md) · [Dependencies](DEPENDENCIES.md) · [Security](SECURITY.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Policy status](policy/POLICY_STATUS.md) · [Repository zoning](docs/REPOSITORY_ZONING.md)

---

## What DAK does today

- **Boots a verified kernel stage.** The x86-64 Stage 1 path validates the Limine handoff and Boot Info v1, installs exception IDT entries for vectors 0–31 and allocates early 4 KiB physical frames.
- **Tests the boot path.** The declared BIOS and UEFI configurations are exercised in QEMU.
- **Defines system policy.** Reaper-based contracts describe planned subsystem behavior; native kernel enforcement remains separate work.
- **Provides a host-side desktop surface.** The Qt 6 Widgets desktop is a native application running on the current operating system—not a session launched by the Stage 1 kernel.
- **Keeps a visual reference separate.** The browser demo illustrates interface concepts; it is not a kernel compositor or live hardware telemetry.

## Implementation boundary

| Available now | Not provided by the current kernel stage |
|---|---|
| x86-64 Stage 1 boot and Boot Info validation | Process isolation and user processes |
| Exception IDT entries for vectors 0–31 | Scheduler and syscall ABI |
| Bootstrap allocation of 4 KiB physical frames | Complete page-table and memory-management services |
| QEMU BIOS/UEFI boot checks | Filesystem, driver loading and networking |
| Host-native Qt desktop and reference policy contracts | Kernel-owned desktop session and production-ready OS |

**DAK is not yet a daily-driver operating system.** The host desktop, browser preview and policy specifications must not be confused with kernel capabilities. See [the implementation ledger](docs/IMPLEMENTATION_STATUS.md) for the current evidence and open work.

## Build and verify Stage 1

On Linux x86-64, install CMake 3.21+, a C11 toolchain, Make, binutils, curl, tar, xorriso and sha256sum. The preset keeps Qt desktop dependencies out of the kernel build.

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel 2
ctest --preset dak-stage1-tests
cmake --build --preset dak-stage1-iso --parallel 2
```

For BIOS and UEFI boot verification (install QEMU and OVMF first):

```sh
boot/test-qemu.sh \
  --iso build/dak-stage1/DAK-Stage1-x86_64.iso \
  --ovmf-code /path/to/OVMF_CODE.fd \
  --ovmf-vars /path/to/OVMF_VARS.fd
```

The QEMU runner checks the BIOS and OVMF UEFI serial markers. Without the OVMF arguments it runs BIOS only. See [the boot guide](docs/BOOTABLE_IMAGE.md) for firmware package paths and test limits. Policy maturity is tracked in [the policy status ledger](policy/POLICY_STATUS.md).

## Build the host desktop

Requirements: CMake, a C++ toolchain and Qt 6 Widgets.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
```

The desktop target is optional and is skipped when Qt 6 Widgets is unavailable. Kernel-image and QEMU instructions are maintained separately in the [boot guide](docs/BOOTABLE_IMAGE.md).

## Architecture

DAK keeps four concerns distinct: boot and kernel execution, host-side applications, versioned policy contracts and reproducible source/build inputs. The repository's [system documentation](docs/README.md) and [federation map](federation/repositories.v1.json) describe the interfaces and dependencies.

## FAQ

**Does DAK boot?** Its current x86-64 Stage 1 image is verified in the declared QEMU BIOS and UEFI configurations. That is not a complete OS session.

**Does DAK already have a usable desktop?** The Qt desktop is a host application. The kernel does not launch it.

**Can it run user applications or drivers?** Not in the current kernel stage. Process, syscall, filesystem and driver services remain open work.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md). Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

**License status:** a root project license has not yet been selected. Do not assume the repository is cleared for external redistribution.
