# Duck — Experimental x86_64 Operating System

> A research-stage operating-system project bringing together an experimental native kernel, versioned system contracts, user-space foundations, and the Mora desktop experience.

**Repository:** `Ivan-VHS/DAK`

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/hero-banner-dark.svg" alt="Duck operating system and Mora desktop project banner" width="100%"></p>
<p align="center"><sub>Project identity artwork. See the implementation status and build lanes below for the current kernel maturity.</sub></p>

Duck is developed as a traceable system architecture rather than a collection of unrelated utilities. The repository named `DAK` is the canonical integration tree for the experimental x86_64 boot path, kernel foundations, native interfaces, staged services, system tools, and **Mora**, the desktop shell.

## What is in the project

- **Boot and kernel foundation:** Limine boot handoff validation, machine-state setup, memory-map validation, early frame allocation, paging groundwork, and serial/framebuffer diagnostics.
- **Native system contracts:** versioned ABI, boot, driver, service, package, and capability interfaces, including the DABI64 boundary.
- **Three bounded kernel cores:** Platform Core, Execution & Trust Core, and Device & I/O Fabric organize the 55-subsystem ownership registry.
- **User-space foundations:** staged service initialization, supervision, IPC, telemetry, recovery, and update interfaces.
- **Mora desktop:** a host-native Qt 6 / C++20 shell with application catalogue, workspaces, status surfaces, dock, and shared visual language.
- **Project federation:** first-party applications and workbenches are tracked with explicit ownership and integration contracts.

The subsystem registry is an ownership and dependency map. It does not mean that every listed subsystem is complete or hardware-qualified.

## Architecture at a glance

```text
BIOS / UEFI
    |
Limine boot path
    |
validated boot handoff
    |
Duck x86_64 kernel foundations
    |
DABI64 + versioned native contracts
    |
user-space services and system tools
    |
Mora desktop shell and applications
```

Kernel, services, applications, and host tools remain separate trust and privilege domains. A declared interface or host-side test does not by itself prove live kernel enforcement.

## Build and verify

Different targets have different requirements. Use the appropriate verification lane instead of treating one passing test as proof of the whole operating system.

**Mora browser / host-surface tests** — Node.js 18+:

```sh
npm test
```

**Native contracts and C11 targets** — CMake 3.21+ and a C11 compiler:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

**Early native kernel and service targets** — target-specific Clang/LLD toolchain:

```sh
make -C native kernel initramfs test services-test
make -C native compat-test
```

The native boot path is an experimental Stage 1 foundation, not a complete process kernel or a desktop-ready operating system.

## Mora — the desktop experience

Mora is Duck's shared desktop shell and session centre. Its current host-native composition provides an application catalogue, workspaces, central work area, status surfaces, dock, quick settings, and application panels. The visual language uses black structure, white content, and yellow focus/action accents.

The host-native shell and browser preview are presentation surfaces. They do not prove that the kernel already owns a complete graphical session.

## Engineering rules

- Default-deny behavior for missing, stale, malformed, or unverifiable capability data.
- Bound lengths, ranges, counts, offsets, timeouts, queue depth, and resource budgets.
- Keep policy decisions separate from completed native effects.
- Keep privilege narrow: kernel enforcement, user-space orchestration, desktop presentation.
- Treat recovery, health checks, bounded retries, and rollback as explicit design concerns.
- Label maturity precisely: specified, implemented, tested, integrated, or release-verified.

## Read the source

- [Architecture](ARCHITECTURE.md)
- [Getting started](GETTING_STARTED.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [Kernel authority and boot audit](docs/DAK_KERNEL_ARCHITECTURE_V2.md#capability-and-resource-authority)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Native desktop qualification](docs/NATIVE_DESKTOP_QUALIFICATION.md) — real windows, Per-Monitor-V2 DPI and multi-monitor checks.
- [Mobile shell](mobile-dak/README.md)
- [Native platform notes](native/README.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

## Search terms

Duck operating system · experimental x86_64 OS · C11 kernel · Limine bootloader · DABI64 ABI · native system services · kernel architecture · Mora desktop shell · operating-system research
