<div align="center">
<img src="assets/readme/DAK-overview.svg" alt="DAK operating system overview — vector artwork" width="100%" />

# DAK — Experimental x86_64 Operating System

**A traceable kernel foundation, native system contracts and the Mora desktop shell.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Architecture-x86__64-171717?style=for-the-badge" alt="x86_64" /> <img src="https://img.shields.io/badge/Kernel-C11-f0c94a?style=for-the-badge" alt="C11" /> <img src="https://img.shields.io/badge/Desktop-Mora-171717?style=for-the-badge" alt="Mora desktop" /> <img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>


DAK is an operating-system engineering project built around an experimental x86_64 boot path, a C11 kernel foundation, versioned native interfaces, staged user-space services, system utilities and **Mora**, the desktop shell. The DAK repository is the canonical integration tree for these components.

## System components

- **Boot foundation:** Limine handoff validation, machine-state setup, memory-map checks, early frame allocation, paging groundwork and serial/framebuffer diagnostics.
- **Native contracts:** DABI64 plus versioned boot, driver, service, package and capability interfaces.
- **Kernel organization:** Platform Core, Execution & Trust Core, and Device & I/O Fabric organize a 55-subsystem ownership registry.
- **User space:** staged service startup, supervision, IPC, telemetry, recovery and update interfaces.
- **Mora desktop:** Qt 6 / C++20 shell with an application catalogue, workspaces, status surfaces and dock.
- **Reaper application layer:** system policy, package/image manifests, compatibility decisions and cross-repository workflows are authored in `.rpr`.\n- **Repository federation:** first-party applications connect through explicit contracts.

## Architecture at a glance

BIOS / UEFI → Limine → validated handoff → DAK kernel → DABI64 → user-space services → Mora and applications

<img src="assets/readme/dak-overview.svg" alt="DAK kernel and service architecture animation" width="100%" />

## Build and verify

Use separate lanes for browser/Mora host tests, native contracts and experimental freestanding kernel targets.

```sh
npm test

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

make -C native kernel initramfs test services-test
make -C native compat-test
```

CMake targets require CMake 3.21+ and a C11-capable compiler. Kernel targets use the configured native toolchain, including Clang/LLD.

## Implementation status

The native boot path is an experimental Stage 1 foundation. A successful host build or contract test is not proof of a complete bootable, desktop-capable operating system. Kernel, user-space and desktop maturity are tracked separately.

## Documentation

- [Architecture](ARCHITECTURE.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md)
- [Repository federation](docs/REPOSITORY_FEDERATION.md)
- [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md)
- [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md)


The kernel and platform adapters remain native. Reaper owns system policy and user-space orchestration through versioned DABI64/native contracts.

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [License](LICENSE)

<img src="design-system/native-views-2027/dak-application-atlas.svg" alt="DAK application atlas — scalable vector artwork" width="100%" />

<!-- REPO_LAYOUT_START -->
## Repository Structure

| Path | Description |
| :--- | :--- |
| `src/` | Source code, core runtime, modules, apps, and platform components (53 moved) |
| `tests/` | Tests, conformance suites, benchmarks, audits, and verification evidence (5 moved) |
| `docs/` | Documentation, translations, architecture specs, sites, and licenses (55 moved) |
| `scripts/` | Build manifests, automation scripts, packaging, deploy, and release tooling (31 moved) |
| `config/` | Configuration files, dotfiles, contracts, schemas, policies, assets, and layout map (`config/LAYOUT_MAP.json`) (60 moved) |
| `.github/` | GitHub Actions workflows and repository automation |

> Full path mapping from the previous layout is recorded in [`config/LAYOUT_MAP.json`](config/LAYOUT_MAP.json).
<!-- REPO_LAYOUT_END -->
