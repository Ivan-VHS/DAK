# DAK: Native Operating System Project

> DAK is an operating-system engineering project built around a C11 kernel foundation, native system contracts and the Mora desktop environment.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Project overview

DAK brings the low-level system foundation and the user-facing desktop into one OS project. The repository contains C11 boot and kernel foundations, memory and subsystem contracts, native services and drivers, application integration, and the Mora desktop shell.

## Main areas

- Boot metadata, kernel invariants and subsystem registration.
- C11 foundation libraries for memory allocation, interrupt descriptors and system interfaces.
- Native ABI, package, service and driver-integration work.
- Mora: the shared desktop shell and application entry point.
- Application and platform projects maintained inside the OS repository.

## Current development status

DAK is an actively developed operating-system codebase. A successful CMake build of the foundation targets is not the same as a complete bootable OS release. Hardware support, kernel services, graphics, drivers and the full desktop stack must be evaluated by their individual implementation and integration status.

## Build the native foundation

Requirements: CMake 3.21 or newer and a C11 compiler.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

## BAV — one unified security product

BAV (Beelzebub AntiVirus) is DAK's single security product for endpoint scanning, firewall policy, native security events, repository assurance and specialist application guardrails. The freestanding kernel links IPv4/IPv6 stateless policy and E1000 RX/TX firewall gates, but physical NIC binding still fails closed until a qualified DMA/IOMMU provider and RX poll worker exist. The boot VFS now attaches BAV open/write admission hooks and a bounded file-event journal; a DABI64 ELF execute gate is compiled separately but is not yet the active Stage 1 process-entry path. The process-scoped firewall broker validates PID/generation and revokes a grant on scheduler exit, while authenticated BAV/Mora IPC is pending. The .bav verifier API fails closed without a provisioned signature provider, publisher trust store, signed-payload/parser binding and persistent anti-rollback state. BAV preserves distinct evidence and privilege boundaries. See [BAV release status](docs/BAV_UNIFIED_RELEASE.md), [kernel integration](docs/BAV_KERNEL_INTEGRATION_V1.md) and [component registry](security/bav/components.v1.json).


The eleven peer repositories are stored under source-portfolio/ as ordinary files rather than Git submodule pointers:

## Architecture and design

- [Mora design system](MORA_DESIGN_SYSTEM.md)
- [Architecture](ARCHITECTURE.md)
- [Project hierarchy](project-hierarchy.v1.json)
- [Getting started](GETTING_STARTED.md)

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).
