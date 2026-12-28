# Duck OS (DAK)

<p align="center"><strong>Duck OS — a native x86_64 operating-system project with one kernel, one ABI, one service model and the Mora desktop.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="DAK desktop screenshot" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/DAK@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

DAK brings together boot and kernel development, native system interfaces, user-space services, and the Mora desktop experience. Browser and mobile surfaces support the wider platform work.

## Highlights

- On-demand user-space capability completion with explicit authority checks and rollback.
- Boot, kernel, memory, and system-service foundations.
- Native interfaces and versioned platform contracts.
- Mora desktop shell and application surfaces.
- Versioned upstream source pins and in-tree user-space workbenches, each kept behind an explicit ownership and runtime boundary.

## One Duck OS build

The root CMake graph and Makefile are the canonical product composition points. On a Linux x86_64 host, build and verify the available native contracts, run the host test suites and produce the supported Stage 1 BIOS/UEFI image with:

~~~sh
make duck-os
~~~

For the separate checks or image target, use `make duck-os-check` and `make duck-os-image`. See [Duck OS monolith build](docs/DUCK_OS_MONOLITH_BUILD.md) for the build graph, maturity boundaries and required completion gates.

## Upstream source federation

The v4 federation registry records pinned upstream revisions, licenses, object formats and intended source paths. At the reviewed main baseline, the declared `source-portfolio/` tree was not present in Git, so those registry entries must not be described as already materialized source snapshots. The repository also contains working directories under `projects/`; their exact relationship to upstream pins must be verified by the federation synchronizer and its materialization receipt.

See [repository federation](docs/REPOSITORY_FEDERATION.md) for the pin registry, safe export contract and runtime boundaries.

## Status

DAK is under active development. Boot, kernel, desktop and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A source tree being present in DAK does not by itself make its project a kernel feature or prove runtime integration.

**Explore:** [Duck OS monolith build](docs/DUCK_OS_MONOLITH_BUILD.md) · [Architecture](ARCHITECTURE.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](docs/REPO_MAP.md) · [DAK dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Duck platform-federation contracts

[reaper-ops/platform_federation.rpr](reaper-ops/platform_federation.rpr) · [Integration contract](reaper-ops/README.md)

Checks subsystem ownership and target maturity; no audio engine or privileged kernel operation is added.
