# DAK — Visual Help Atlas

> A visual starting point for the DAK operating-system repository and its Mora desktop environment.

## At a glance

DAK is an operating-system engineering project with a C11 kernel foundation, native system contracts, services, drivers, and the Mora desktop shell. A successful foundation build is not the same as a complete bootable OS release.

## Committed screenshots

<details>
<summary>Desktop and mobile visual references</summary>

![DAK desktop screenshot](assets/screenshots/dak-desktop.png)

![DAK mobile screenshot](assets/screenshots/dak-mobile.png)

</details>

## System path

```mermaid
flowchart TB
  A[Boot and platform layer] --> B[C11 kernel foundation]
  B --> C[Memory, interrupts and system contracts]
  C --> D[Native services and drivers]
  D --> E[Mora desktop and applications]
  F[Build and test pipeline] --> B
```

## Quick help

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

These commands build and test the configured native foundation targets; they do **not** claim to produce a complete installable OS image. Continue with [Getting started](GETTING_STARTED.md), [Architecture](ARCHITECTURE.md), and the [Mora design system](MORA_DESIGN_SYSTEM.md).

## Useful links

[README](README.md) · [Getting started](GETTING_STARTED.md) · [Architecture](ARCHITECTURE.md) · [Mora design system](MORA_DESIGN_SYSTEM.md) · [FAQ](FAQ.md) · [Support](SUPPORT.md)