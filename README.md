# DAK

**A new operating system, built from first principles—and one verifiable layer at a time.**

DAK is a Reaper-first operating-system project exploring what a coherent system foundation can become when the kernel, policy language, desktop and local-first tools are designed as connected parts of one architecture.

The work brings together an x86_64 boot foundation, Reaper-based reference policy contracts and a native desktop application. Its defining idea is engineering transparency: each layer has a clear responsibility, every boundary is explicit, and a prototype is never presented as a finished subsystem.

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

[Boot guide](docs/BOOTABLE_IMAGE.md) · [Kernel status](docs/IMPLEMENTATION_STATUS.md) · [Architecture](docs/README.md) · [Transition manifest](docs/ARCHITECTURE_TRANSITION_2026.md) · [Dependencies](DEPENDENCIES.md) · [Security](SECURITY.md)

- **A real boot foundation.** The x86_64 Stage 1 path validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB memory frame and completes its current boot sequence. The path is exercised in QEMU with BIOS and UEFI configurations.
- **Reaper policy architecture.** A reference contract track defines 40 Core Subsystem MVP policy contracts. Native kernel enforcement is a separate engineering step.
- **A native desktop surface.** The Qt 6 Widgets DAK desktop provides host-managed windows and a local application catalogue. It runs as a host application; it is not yet launched by the Stage 1 kernel.
- **A browser reference.** The interactive local demo offers a convenient way to explore desktop concepts. Its illustrative resource and device values are not live system telemetry.
- **A federated toolchain.** Pinned source inputs and explicit build steps connect the project ecosystem while keeping provenance and boundaries visible.

## One architecture. Clearly separated realities.

DAK is an experimental system foundation, not yet a complete daily-driver operating system. The current kernel stage does not provide process isolation, a scheduler, a syscall ABI, a filesystem, driver loading, networking or a persistent user session. The desktop application and browser preview are separate from the booting kernel. These distinctions are intentional: the architecture advances through testable layers instead of claims that outrun implementation.

## Build the native desktop

**Requirements:** CMake, a C++ toolchain, Qt 6 Widgets and the dependencies described in the build documentation.

| Available now | Not provided by the current kernel stage |
|---|---|
| x86-64 Stage 1 boot and Boot Info validation | Process isolation and user processes |
| Exception IDT entries for vectors 0–31 | Scheduler and syscall ABI |
| Bootstrap allocation of 4 KiB physical frames | Complete page-table and memory-management services |
| QEMU BIOS/UEFI boot checks | Filesystem, driver loading and networking |
| Host-native Qt desktop and reference policy contracts | Kernel-owned desktop session and production-ready OS |

**DAK is not yet a daily-driver operating system.** The host desktop, browser preview and policy specifications must not be confused with kernel capabilities. See [the implementation ledger](docs/IMPLEMENTATION_STATUS.md) for the current evidence and open work.

## Build the host desktop

Requirements: CMake and a C++ toolchain. Qt 6 Widgets is optional; when unavailable, CMake reports the missing component and does not register `dak_desktop_native`.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

The desktop target is optional and is skipped when Qt 6 Widgets is unavailable.

## Explore DAK

DAK keeps four concerns distinct: boot and kernel execution, host-side applications, versioned policy contracts and reproducible source/build inputs. The [system documentation](docs/README.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [architecture decisions](docs/adr/README.md), [mathematical invariant map](math/README.md) and [federation map](federation/repositories.v1.json) describe ownership, interfaces and evidence.

The [browser reference preview](desktop/demo/index.html) can be launched locally. It illustrates interface concepts; it is not a kernel compositor.

## The DAK principle

Build the foundation before the spectacle. Keep policy separate from enforcement. Keep the host desktop distinct from the kernel. Make each capability earn its place through an explicit contract and a reproducible check.

**Can it run user applications or drivers?** Not in the current kernel stage. Process, syscall, filesystem and driver services remain open work.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md). Architecture changes require an ADR when they alter ownership, public contracts or system invariants. Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

**License status:** a root project license has not yet been selected. Do not assume the repository is cleared for external redistribution. See [licensing details](docs/LICENSING_STATUS.md).
