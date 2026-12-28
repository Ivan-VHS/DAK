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
- Eight complete upstream source trees materialized as ordinary tracked files directly in DAK, including hidden tracked modules, CI workflows, tests, documentation and assets.

## Full source portfolio

The eight source repositories are stored under source-portfolio/ as ordinary files rather than Git submodule pointers:

Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby and DIND.

Kungen is excluded. Exact source commits, object formats, licenses and file inventories are recorded in federation/repositories.v4.json.

To materialize or verify all files:

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

See docs/REPOSITORY_FEDERATION.md for source paths, synchronization behavior and runtime boundaries.

## Ecosystem consolidation

The repository constellation map explains which projects belong to the same product family, what should remain independent, and which integrations need versioned contracts:

- [Consolidation plan](docs/ECOSYSTEM_CONSOLIDATION_PLAN.md)
- [Machine-readable map](federation/ecosystem-map.v1.json)

Validate the map against the pinned source-federation registry:

~~~sh
python tools/validate_ecosystem_map.py
python -m unittest tests.test_ecosystem_map -v
~~~

## Status

DAK is under active development. Boot, kernel, desktop and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A source tree being present in DAK does not by itself make its project a kernel feature or prove runtime integration.

**Explore:** [Architecture](ARCHITECTURE.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Ecosystem consolidation](docs/ECOSYSTEM_CONSOLIDATION_PLAN.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](federation/ecosystem-map.v1.json) · [DAK dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Duck platform-federation contracts

[reaper-ops/platform_federation.rpr](reaper-ops/platform_federation.rpr) · [Integration contract](reaper-ops/README.md)

Checks subsystem ownership and target maturity; no audio engine or privileged kernel operation is added.
