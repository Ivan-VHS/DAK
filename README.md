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

These commands build and test the configured native foundation targets; they do not claim to produce a complete installable OS image.

## Architecture and design

- [Mora design system](MORA_DESIGN_SYSTEM.md)
- [Architecture](ARCHITECTURE.md)
- [Project hierarchy](project-hierarchy.v1.json)
- [Getting started](GETTING_STARTED.md)

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).

## Visual help and quick reference

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.
