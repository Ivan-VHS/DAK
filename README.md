# Duck — Experimental x86_64 Operating System

> DAK is an operating-system engineering project built around a C11 kernel foundation, native system contracts and the Mora desktop environment.

**Repository:** `Ivan-VHS/DAK`

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)

<p align="center"><img src="assets/readme/hero-banner-dark.svg" alt="Duck operating system and Mora desktop project banner" width="100%"></p>
<p align="center"><sub>Project identity artwork. See the implementation status and build lanes below for the current kernel maturity.</sub></p>

Duck is developed as a traceable system architecture rather than a collection of unrelated utilities. The repository named `DAK` is the canonical integration tree for the experimental x86_64 boot path, kernel foundations, native interfaces, staged services, system tools, and **Mora**, the desktop shell.

## What is in the project

- **Boot and kernel foundation:** Limine boot handoff validation, machine-state setup, memory-map validation, early frame allocation, paging groundwork, and serial/framebuffer diagnostics.
- **Native system contracts:** versioned ABI, boot, driver, service, package, and capability interfaces, including the DABI64 boundary.
- **Three bounded kernel cores:** Platform Core, Execution & Trust Core, and Device & I/O Fabric organize the 55-subsystem ownership registry.
- **User-space foundations:** staged service initialization, supervision, IPC, telemetry, recovery, and update interfaces.
- **Mora desktop:** a host-native Qt 6 / C++20 shell with application catalogue, workspaces, status surfaces, dock, and shared visual language.
- **Project federation:** first-party applications and workbenches are tracked with explicit ownership and integration contracts.

The subsystem registry is an ownership and dependency map. It does not mean that every listed subsystem is complete or hardware-qualified.

## Architecture at a glance

```text
BIOS / UEFI
    |
Limine boot path
    |
validated boot handoff
    |
Duck x86_64 kernel foundations
    |
DABI64 + versioned native contracts
    |
user-space services and system tools
    |
Mora desktop shell and applications
```

Kernel, services, applications, and host tools remain separate trust and privilege domains. A declared interface or host-side test does not by itself prove live kernel enforcement.

## Build and verify

The repository has separate test lanes because a browser shell, a host library and a freestanding kernel prove different things.

<details>
  <summary><strong>Browser / Mora host-surface tests</strong></summary>

```sh
npm test
~~~

  ```sh
  npm test
  ```
</details>

<details>
  <summary><strong>Native contracts and C11 test targets</strong></summary>

  Requirements: CMake 3.21+ and a C11-capable compiler.

  ```sh
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
  cmake --build build --parallel
  ctest --test-dir build --output-on-failure
  ```
</details>

<details>
  <summary><strong>Early native kernel and service targets</strong></summary>

  Requirements depend on the target; the kernel path uses Clang/LLD, while optional host components have their own toolchains.

  ```sh
  make -C native kernel initramfs test services-test
  make -C native compat-test
  ```

  The current native boot path is an experimental Stage 1 foundation. Building the target is not proof of a complete desktop-capable operating system.
</details>

## Read the source without getting lost

| Start here | What it explains |
|---|---|
| [Architecture overview](ARCHITECTURE.md) | Canonical system graph, layer ownership and engineering invariants. |
| [Sovereign integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md) | Product identity, integration rules and staged implementation boundaries. |
| [Bootable image guide](docs/BOOTABLE_IMAGE.md) | x86_64 Stage 1 boot path, boot handoff and current image limitations. |
| [Implementation status](docs/IMPLEMENTATION_STATUS.md) | What is implemented, partial, awaiting CI or still an integration gate. |
| [System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md) | Stable subsystem IDs, owners, dependencies and regression coverage. |
| [Three-core kernel map](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md) | Platform Core, Execution & Trust Core and Device & I/O Fabric. |
| [Repository federation](docs/REPOSITORY_FEDERATION.md) | Source pinning, licenses, inventories and safe synchronization. |
| [AUR update engine](docs/AUR_NATIVE_UPDATE_ENGINE_V1.md) | Transaction ordering, A/B slots and recovery boundaries. |
| [Dependencies](DEPENDENCIES.md) | Build requirements and ownership of the eight included projects. |
| [Contributing](CONTRIBUTING.md) | Code style, trust boundaries, tests and review expectations. |

<p align="center">
  <a href="PROJECT_ATLAS.html"><img src="assets/readme/DAK-overview.svg" alt="Open the interactive DAK Project Atlas" width="100%"></a>
</p>

<details>
  <summary><strong>More project maps and visual references</strong></summary>

  - [Interactive Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/DAK@main/PROJECT_ATLAS.html)
  - [Machine-readable Atlas manifest](project-atlas/atlas.json)
  - [Ecosystem overview](assets/readme/screenshots/ecosystem-overview.svg)
  - [System pipeline](assets/readme/pipeline.svg)
  - [Technical visual language](assets/readme/technical-atlas-visual-language.svg)
  - [Mora and DAK design tokens](assets/identity/tokens.css)
</details>

## Engineering rules

- **Default deny:** a missing, stale, malformed or unverifiable capability is rejected.
- **Bound all inputs:** validate lengths, ranges, counts, offsets, timeouts, queue depth and resource budgets.
- **Separate intent from effects:** a request or policy decision is not proof that a native operation completed.
- **Keep privilege narrow:** the kernel enforces; user-space services orchestrate; Mora presents.
- **Make recovery explicit:** durable state, bounded retries, health checks and rollback are part of the design.
- **Promote by evidence:** distinguish `specified`, `implemented`, `tested`, `integrated` and `release-verified`.
- **Preserve project ownership:** use versioned contracts and manifests instead of importing another product's private runtime.

The aim is not to claim more than the code proves. Every release statement should identify the target, exact build path, test evidence and remaining limitations.

## Contribute and review

Focused changes are easiest to verify. Keep kernel, ABI, service, desktop and host-tool work separate; add regression tests for failure cases; and update implementation maturity when evidence changes.

Duck operating system · experimental x86_64 OS · C11 kernel · Limine bootloader · DABI64 ABI · native system services · kernel architecture · Mora desktop shell · operating-system research
