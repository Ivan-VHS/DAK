# Duck

<p align="center"><strong>A native operating-system project with a focused desktop and system-tooling ecosystem.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="Duck desktop screenshot" width="100%"></p>

## Overview

Duck brings together boot and kernel development, native system interfaces, user-space services, and the Mora desktop experience. Browser and mobile surfaces support the wider platform work.

## Highlights

- On-demand user-space capability completion: resolve, verify and activate missing or partial actions during a live session, with explicit authority checks and rollback.
- Boot, kernel, memory, and system-service foundations.
- Native interfaces and versioned platform contracts.
- Mora desktop shell and application surfaces.
- Eight-repository specialist source portfolio with pinned provenance, including tracked hidden modules, workflows, tests and tooling.

## Explore

Start with the architecture and repository map before selecting a build target. For the browser desktop preview, serve the repository locally:

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Initialize and verify the complete source portfolio at its recorded commits:

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
~~~

See [Repository federation](docs/REPOSITORY_FEDERATION.md) for the eight upstream projects, their object formats, source locations, licenses and integration boundaries.

## Status

Duck is under active development. Boot, kernel, desktop, and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A federated source checkout does not by itself make a workbench a kernel feature or a bootable capability.

**Explore:** [Architecture](ARCHITECTURE.md) · [Language stack](docs/DUCK_LANGUAGE_STACK_V1.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](docs/REPO_MAP.md) · [Safe dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Live ISO build](tools/installer/build_duck_live_iso.sh) · [BIOS/UEFI QEMU matrix](tools/installer/test_duck_dualboot_qemu.sh) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE)

## Native runtime capability completion

Duck includes a native C11 RCC task and device-inventory core, a deterministic descriptor-only user-module generator, a Linux bubblewrap compiler/worker path, generation staging/rollback and a Mora System-page inventory panel. The generator emits only operations reported by a device provider; compiling never authorizes or activates a module. The current Mora headphone request remains blocked until the device exposes its advanced control API and the live capability-broker/verifier path is connected. See [Runtime Capability Completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) for implementation limits and verification boundaries.
