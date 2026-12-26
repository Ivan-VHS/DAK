# Duck

<p align="center"><strong>A native operating-system project with a focused desktop and system-tooling ecosystem.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/dak-desktop.png" alt="Duck desktop screenshot" width="100%"></p>

## Overview

Duck brings together boot and kernel development, native system interfaces, user-space services, and the Mora desktop experience. Browser and mobile surfaces support the wider platform work.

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

## Status

Duck is under active development. Boot, kernel, desktop and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A source tree being present in DAK does not by itself make its project a kernel feature or prove runtime integration.

**Explore:** [Architecture](ARCHITECTURE.md) · [Repository federation](docs/REPOSITORY_FEDERATION.md) · [Runtime capability completion](docs/RUNTIME_CAPABILITY_COMPLETION_V1.md) · [Repository map](docs/REPO_MAP.md) · [Safe dual-boot installer](docs/DUCK_DUALBOOT_INSTALLER_V1.md) · [Documentation](docs/) · [Releases](https://github.com/Ivan-VHS/DAK/releases) · [License](LICENSE)
## Repository Atlas

A generated map of the product surfaces, module roots, architecture registries, entry points, tests and CI delivery paths.

Run `python tools/repository_atlas.py` to create `ATLAS.html` (interactive dashboard) and `ATLAS.md` (GitHub-renderable map). Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The **Repository Atlas** GitHub Actions workflow publishes both reports as a downloadable artifact on pushes to `main`; it can also be started manually from Actions.
