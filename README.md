# DAK

<p align="center"><strong>A native operating-system project with a focused desktop and system-tooling ecosystem.</strong></p>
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
- Eleven complete peer source trees materialized as ordinary tracked files directly in DAK, including hidden tracked modules, CI workflows, tests, documentation and assets.

## System Core 55

The 55 core OS subsystem contracts are mapped to their existing Reaper and native owners, with explicit dependencies and maturity gates. See [DAK System Core 55 v1](docs/DAK_SYSTEM_CORE_55_V1.md), [the Reaper registry](DAK/system/core55_registry.rpr) and [its regression tests](tests/reaper/system_core_55_tests.rpr).

## Full source portfolio

The eleven peer repositories are stored under source-portfolio/ as ordinary files rather than Git submodule pointers:

Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby, DIND, Noi, Builder-UPT and Kungen.

Exact source commits, object formats, licenses and file inventories are recorded in federation/repositories.v4.json.

To materialize or verify all files:

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

See docs/REPOSITORY_FEDERATION.md for source paths, synchronization behavior and runtime boundaries.

## Status

**Architecture:** [DAK Sovereign 2027 integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md) · [System architecture](ARCHITECTURE.md)

**System update:** [AUR transactional A/B update and recovery](aur/include/dak/aur/update.h) · durable boot-attempt journal · rollback retry.


DAK is under active development. Boot, kernel, desktop and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A source tree being present in DAK does not by itself make its project a kernel feature or prove runtime integration.

See the [DAK Three-Core Kernel Architecture v1](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md) for Platform Core, Execution & Trust Core, Device & I/O Fabric, and the complete 55-subsystem ownership map.

**Explore:** [Architecture](ARCHITECTURE.md) · [DAK OneCore: 55-subsystem single application](docs/DAK_ONECORE_55_SUBSYSTEM_APPLICATION_V1.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](docs/REPO_MAP.md) · [DAK dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## DAK platform-federation contracts

[reaper-ops/platform_federation.rpr](reaper-ops/platform_federation.rpr) · [Integration contract](reaper-ops/README.md)

Checks subsystem ownership and target maturity; no audio engine or privileged kernel operation is added.
