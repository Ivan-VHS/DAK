# Pytyliki

<p align="center"><strong>Native C11 workstation for host inspection, bounded measurements, and Embedded C workflows.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/pytyliki-workstation-preview.svg" alt="Pytyliki Workbench visual preview" width="100%"></p>

[![C11 CI](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/ci.yml) [![Desktop build](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/desktop-build.yml) [![CodeQL](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Pytyliki/actions/workflows/codeql.yml)

## Project Atlas

[Open the interactive project map](https://cdn.jsdelivr.net/gh/Ivan-VHS/Pytyliki@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Builder and validation](tools/project_atlas.py)

## Overview

Pytyliki combines a native C11 core, host-inspection tools, bounded benchmark workloads, and a Windows desktop Workbench. Its Embedded C workspace connects projects to externally installed toolchains.

## Highlights

- Read CPU topology, memory, and reported ISA capabilities.
- Run bounded CPU, memory, and numerical measurements with checksums.
- Provide a CPU-only Software GPU fallback for bounded vector/matrix compute and RGBA8 rasterization.
- Inspect results as versioned pytyliki.report.v1 JSON.
- Work with Embedded C projects, targets, builds, and linker memory reports.

## Build and test

Requires CMake and a C11 compiler (GCC, Clang, or MSVC).

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
~~~

## Status

The Pytyliki Core frontend is a bounded bootstrap parser/type checker, not yet a native compiler or runtime. Embedded MMIO/DMA examples are test models; no physical hardware programmer or driver is included. Measurements describe the tested host and run.

**Explore:** [Architecture](docs/ARCHITECTURE.md) · [Feature boundaries](docs/FEATURES.md) · [Workbench guide](docs/EMBEDDED_WORKBENCH_V1.md) · [Releases](https://github.com/Ivan-VHS/Pytyliki/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

## Reaper host-profile integration

[reaper-ops/host_profile.rpr](reaper-ops/host_profile.rpr) · [Integration contract](reaper-ops/README.md)

Consumes supplied host evidence, evaluates compiler/target profiles and plans bounded measurement workloads.
