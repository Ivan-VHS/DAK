<!-- DAK README · English · top-tier repository identity v1 -->
<div align="center">
<img src="config/assets/readme/DAK-overview.svg" alt="DAK operating system overview — vector artwork" width="100%" />
<img src="config/assets/readme/dak-overview.svg" alt="DAK kernel and service architecture overview" width="100%" />
<img src="docs/design-system/native-views-2027/dak-application-atlas.svg" alt="DAK application atlas" width="100%" />

# DAK — Experimental x86_64 Operating System

**A traceable kernel foundation, native system contracts and the Mora desktop shell.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64 architecture" />
<img src="https://img.shields.io/badge/Kernel-C11-d4af37?style=for-the-badge" alt="C11 kernel foundation" />
<img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop shell" />
</div>

## Overview

DAK is an operating-system engineering project organized around an experimental x86_64 boot path, a C11 kernel foundation, versioned native interfaces, staged user-space services, system utilities and Mora, its desktop shell. This repository is the canonical integration tree for those components.

## System capabilities

- Experimental boot foundation with Limine handoff validation, machine-state setup, memory-map checks, early frame allocation, paging groundwork and serial/framebuffer diagnostics.
- Versioned DABI64 plus boot, driver, service, package and capability interfaces.
- Three kernel ownership domains: Platform Core, Execution & Trust Core, and Device & I/O Fabric.
- Staged user-space service startup, supervision, IPC, telemetry, recovery and update interfaces.
- Mora desktop shell built with Qt 6 / C++20, including an application catalogue, workspaces, status surfaces and dock.
- Reaper `.rpr` application layer for system policy, package/image manifests, compatibility decisions and cross-repository workflows.

## Boot and service architecture

```text
BIOS / UEFI → Limine → validated handoff → DAK kernel → DABI64 → user-space services → Mora and applications.
```

## Quick start and verification

Host-side checks use npm, CMake 3.21+ and a C11-capable compiler. Freestanding kernel targets use the configured native toolchain, including Clang/LLD. Run the commands from the repository root.

```bash
npm test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -C native kernel initramfs test services-test
make -C native compat-test
```

## Implementation status

The native boot path is an experimental Stage 1 foundation. A successful host build or contract test is not proof of a complete bootable, desktop-capable operating system. Kernel, user-space and desktop maturity are tracked separately; use the implementation-status document for the current evidence.

## Architecture ownership

Kernel and platform adapters remain native. Reaper owns system policy and user-space orchestration through versioned DABI64 and native contracts. Mora is the desktop shell, not a substitute for a qualified kernel or service implementation.

## Documentation

- [Architecture](docs/ARCHITECTURE_2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)

## Host and native checks

Host tests and native freestanding targets are separate verification lanes. Passing one lane does not certify the others; retain the relevant build and test output with each implementation claim.

## Contributing and license

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). DAK maturity claims are limited to documented and tested implementation slices.</sub>
