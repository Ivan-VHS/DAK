# OPlague

<p align="center"><strong>A Windows device, driver, and package inspection workbench.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="docs/uiux/oplague-ecosystem-workbench-preview.svg" alt="OPlague Workbench concept preview" width="100%"></p>

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/OPlague@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

OPlague helps inspect Windows devices, driver packages, and related evidence in one workbench. It separates read-only discovery from narrowly scoped, user-confirmed system changes.

## Highlights

- Inspect device and driver-package metadata.
- Review evidence and prepare a bounded change plan.
- Use explicit confirmation and post-change verification for supported device operations.
- Keep OPL and OPLAG language/tooling surfaces distinct.

## Check the project

~~~sh
make check
~~~

## Safety and status

Inventory is read-only by default. Supported device or Driver Store changes require an elevated Windows session, a selected target, explicit confirmation, and verification. A metadata match is not a compatibility certification.

**Explore:** [Documentation](docs/) · [Architecture](docs/ARCHITECTURE.md) · [Security](SECURITY.md) · [Releases](https://github.com/Ivan-VHS/OPlague/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper driver-evidence integration

[reaper-ops/driver_evidence.rpr](reaper-ops/driver_evidence.rpr) · [Integration contract](reaper-ops/README.md)

Audits supplied package signature, catalog, hardware-ID and OS-build evidence without changing drivers.
