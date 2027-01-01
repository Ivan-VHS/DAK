# DAK: Native Operating System Project

> DAK is an operating-system engineering project built around a C11 kernel foundation, native system contracts and the Mora desktop environment.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

> **Signature feature:** [One Native OS Path — boot → kernel → DABI64 → user-space services → Mora](PRODUCT_CORE_V1.md)

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)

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

## BAV — one unified security product

BAV (Beelzebub AntiVirus) is DAK's single security product for endpoint scanning, firewall policy, native security events, repository assurance and specialist application guardrails. The freestanding kernel links IPv4/IPv6 stateless policy and E1000 RX/TX firewall gates, but physical NIC binding still fails closed until a qualified DMA/IOMMU provider and RX poll worker exist. The boot VFS now attaches BAV open/write admission hooks and a bounded file-event journal; a DABI64 ELF execute gate is compiled separately but is not yet the active Stage 1 process-entry path. The process-scoped firewall broker validates PID/generation and revokes a grant on scheduler exit, while authenticated BAV/Mora IPC is pending. The .bav verifier API fails closed without a provisioned signature provider, publisher trust store, signed-payload/parser binding and persistent anti-rollback state. BAV preserves distinct evidence and privilege boundaries. See [BAV release status](docs/BAV_UNIFIED_RELEASE.md), [kernel integration](docs/BAV_KERNEL_INTEGRATION_V1.md) and [component registry](security/bav/components.v1.json).


The eleven peer repositories are stored under source-portfolio/ as ordinary files rather than Git submodule pointers:

## Architecture and design

- [Mora design system](MORA_DESIGN_SYSTEM.md)
- [Mora ↔ Duck native graphics session](docs/MORA_DUCK_NATIVE_SESSION_V1.md)
- [Architecture](ARCHITECTURE.md)
- [Project hierarchy](project-hierarchy.v1.json)
- [Getting started](GETTING_STARTED.md)

## Contributing and license

```mermaid
flowchart TB
    FW["BIOS / UEFI firmware"] --> BL["Limine boot path"]
    BL --> HANDOFF["Validated DAK boot handoff"]
    HANDOFF --> KERNEL["DAK x86_64 kernel"]
    KERNEL --> ABI["DABI64 · native contracts · capability boundary"]
    ABI --> SERVICES["User-space system services"]
    SERVICES --> MORA["Mora desktop and session shell"]
    MORA --> APPS["First-party apps and utilities"]
    MORA --> WORKBENCHES["Federated project workbenches"]
```

The first-stage kernel image currently focuses on controlled handoff, early machine state, memory-map validation, early frame allocation, paging groundwork and serial/framebuffer diagnostics. It is a native foundation — not yet a complete process kernel with a fully integrated desktop session.

### Three kernel cores, one ownership model

The 55-subsystem architecture keeps every responsibility traceable while grouping the work into three bounded cores.

| Core | Subsystems | Responsibility |
|---|---:|---|
| **Platform Core** | 001–015 · 15 | Firmware handoff, CPU setup, exceptions, physical and virtual memory foundations, context switching, scheduling and timekeeping. |
| **Execution & Trust Core** | 016–030 · 15 | Atomics, synchronization, IPC, process isolation, privilege transitions, capabilities, syscall dispatch, DABI64 and executable loading. |
| **Device & I/O Fabric** | 031–055 · 25 | Device lifecycle, DMA/IOMMU, interrupts, storage, filesystems, networking, input, display, compositor, service supervision and recovery. |

The canonical registry is `DAK/system/core55_registry.rpr`. It records stable IDs, module ownership, dependencies and conservative maturity labels. **The registry is an ownership and dependency map, not a claim that all 55 subsystems are already complete or hardware-qualified.**

### The main engineering surfaces

| Area | What is in the repository | Current boundary |
|---|---|---|
| **Boot & kernel** | Experimental x86_64 Stage 1 image, Limine handoff validation, early allocator and paging foundation, COM1/framebuffer diagnostics. | Not yet a complete process kernel or installable daily-use OS. |
| **DABI64 & native contracts** | Versioned ABI, boot, driver, service and capability contracts with conformance tests. | A contract or test fixture does not by itself prove live native enforcement. |
| **Security & authority** | Capability broker/ledger policies, trust gates, bounded input validation and deny-by-default design. | Native providers must be connected and qualified before a policy becomes an effective system control. |
| **System services** | Service initialization, supervision, IPC, package, telemetry, recovery and update interfaces. | Several service paths remain staged or host-tested rather than fully integrated into a running kernel session. |
| **AUR update core** | C11 A/B update transaction state machine, manifest admission and rollback/recovery rules. | Production trust, durable storage and boot-control adapters still require target qualification. |
| **Mora desktop** | Qt 6 / C++20 host preview plus a strict Wayland entry path for the DAK-owned session compositor. | Kernel display/input providers and the interactive Duck session remain pending. |
| **Browser & mobile surfaces** | Browser desktop and mobile PWA for exploring the experience. | Preview surfaces do not grant kernel privileges or prove native hardware support. |
| **Compatibility tooling** | Bounded PE inspection, launch policy and host compatibility adapters. | Compatibility is target- and provider-specific; universal Windows application support is not claimed. |

For the 55-subsystem ownership map, see [DAK System Core 55](docs/DAK_SYSTEM_CORE_55_V1.md) and the [three-core kernel architecture](docs/engineering/DAK_KERNEL_SUBSYSTEMS_V1.md).

## Mora — the desktop experience

**Mora** is DAK's single desktop shell and session centre. Its job is to make system capabilities understandable and reachable through one consistent environment.

The current host-native composition includes a system bar, searchable app catalogue, workspace shortcuts, central work area, status/orbit rail, dock, quick settings and application panels. The shared visual language is intentionally restrained: **black structure, white content and yellow focus/action accents**.

<p align="center">
  <img src="assets/readme/dak-desktop.webp" alt="Mora desktop workspace" width="100%">
</p>

<table>
  <tr>
    <td width="50%">
      <img src="assets/readme/dak-launcher.webp" alt="Mora application launcher" width="100%">
      <p align="center"><sub><strong>Application catalogue</strong> — search, categories and launch surfaces.</sub></p>
    </td>
    <td width="50%">
      <img src="assets/readme/dak-quick-settings.webp" alt="Mora quick settings" width="100%">
      <p align="center"><sub><strong>Quick settings</strong> — compact access to host display and session controls.</sub></p>
    </td>
  </tr>
  <tr>
    <td width="50%">
      <img src="assets/readme/dak-app-window.webp" alt="Mora application window" width="100%">
      <p align="center"><sub><strong>Application surface</strong> — shared window presentation and navigation.</sub></p>
    </td>
    <td width="50%">
      <img src="assets/readme/screenshots/dak-mora-workbench.jpg" alt="DAK Mora workbench" width="100%">
      <p align="center"><sub><strong>Workbench</strong> — project tools presented within the wider Mora experience.</sub></p>
    </td>
  </tr>
</table>

Mora organizes four documented workspaces:

| Workspace | Focus | Shortcut |
|---|---|---|
| **Home** | Everyday apps and personal workspace | `Alt+1` |
| **Studio** | Reaper, VentuSample and engineering tools | `Alt+2` |
| **Play** | Illidia and gaming tools | `Alt+3` |
| **System** | Settings, security, recovery and diagnostics | `Alt+4` |

See the [Mora design system](MORA_DESIGN_SYSTEM.md) and [native desktop guide](docs/DAK_DESKTOP.md) for component ownership, visual tokens and host-shell boundaries.

## Eight projects, one auditable source portfolio

DAK maintains a versioned direct-source federation for eight upstream projects. The registry pins their exact revisions, Git object formats, licenses and file inventories. The synchronizer can materialize these projects under `source-portfolio/` as ordinary tracked files — **not Git submodule pointers** — while preserving their internal structure and provenance. Synchronization is explicit; imported code is not automatically built or executed.

| Project | Responsibility in the wider ecosystem |
|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Host-side processor and system evidence; read-only diagnostics. |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language, compiler and policy/tooling semantics. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device and driver-package inspection within supported host boundaries. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Offline-first audio and DSP ownership. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research and exact-computation workbench. |
| [SAM](https://github.com/Ivan-VHS/SAM) | Host-side GitHub workflow and pull-request automation. |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Unprivileged game application and its workbench. |
| [DIND](https://github.com/Ivan-VHS/DIND) | Deterministic production plans and user-space workflow tooling. |

Source revisions, object formats, license declarations and inventories are recorded in [the federation registry](federation/repositories.v4.json). **Kungen is intentionally excluded from this source snapshot.**

Audio/DSP stays owned by **VentuSample**; DAK does not absorb a separate audio engine into its privileged kernel. The OS integrates independent projects through versioned manifests, IPC and explicit capability boundaries — not private source imports across runtime layers.

To validate or refresh the materialized portfolio:

```sh
python tools/federate_repositories.py validate --json
python tools/federate_repositories.py sync --json
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
```

## Run a local preview

A browser preview is the fastest way to explore the desktop surface. From the repository root:

```sh
python -m http.server 4173 --bind 127.0.0.1
```

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Mobile DAK browser preview

```sh
python -m http.server 8000
```

Then visit [http://localhost:8000/mobile-dak/](http://localhost:8000/mobile-dak/). Service-worker installation requires HTTPS or localhost. These are browser experiences; they are not a native kernel boot.

## Build and verify

The repository has separate test lanes because a browser shell, a host library and a freestanding kernel prove different things.

<details>
  <summary><strong>Browser / Mora host-surface tests</strong></summary>

  Requirements: Node.js (the repository package declares Node.js 18 or newer).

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

- Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.
- Review the [security policy](SECURITY.md) before reporting a vulnerability.
- Check [licensing and collaboration](LICENSING_AND_COLLABORATION.md) before redistributing imported components.
- Browse the [open issues](https://github.com/Ivan-VHS/DAK/issues) and [current workflows](https://github.com/Ivan-VHS/DAK/actions).

---

<p align="center">
  <strong>DAK</strong> · One system graph · Explicit trust zones · Verifiable progress
  <br>
  <sub>Experimental engineering project · x86_64 · Mora desktop shell</sub>
</p>


## Search visibility and project growth

See the [DAK OS growth and visibility playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), [local HTML audit](growth/search_visibility_audit.py) and [Google Sheets dashboard](growth/google_sheets_dashboard.gs). The document distinguishes DAK OS product identity, repository implementation and the Mora desktop shell.


## Market, enterprise and growth strategy

See the [2027 market positioning, enterprise packaging, SaaS fit, SEO and 90-day growth plan](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md). It distinguishes current capabilities from commercial roadmap items and defines measurable adoption goals.


## Product site and market operations

- **Public product page source:** [product-site/index.html](product-site/index.html)
- **Quick start, team evaluation and alternatives:** [product-site/guides/](product-site/guides/)
- **Market, demo and enterprise runbook:** [marketing/GO_TO_MARKET_SYSTEM.md](marketing/GO_TO_MARKET_SYSTEM.md)
- **Privacy-safe CRM import template:** [marketing/crm/lead-import-template.csv](marketing/crm/lead-import-template.csv)
- **Search and growth strategy:** [docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md)

The product site is a static source in this repository. Its quality workflow checks titles, descriptions, headings, structured data, local links and accessibility basics. After this change is merged, enable **Settings → Pages → Build and deployment → Source: GitHub Actions** to publish it. Verify the generated Pages URL before adding canonical URLs, a sitemap or a custom domain. The CRM template contains pseudonymous IDs only; keep contact data in an approved CRM, not in Git.
