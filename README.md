# DAK

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)

[Mobile DAK](mobile-dak/README.md) · [Open Mora](mora/index.html) · [Release edition](docs/RELEASE_EDITION.md) · [Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md)

**Главный центр приложения:** [Mora Native Desktop](docs/DAK_DESKTOP.md) · [Карта системы](CONTROL_CENTER.md) · [HTML preview](control-center/).


![DAK — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg) · [Screenshot Atlas](docs/screenshot-atlas/) — browser captures, repository snapshots and concepts with evidence labels.


**An experimental x86_64 operating-system foundation with separate desktop and mobile shells.**

Duck is developed in the Ivan-VHS/DAK repository as a bootable kernel foundation, native platform contracts and the MORA desktop experience in distinct engineering layers. Browser and mobile PWA interfaces are host-side surfaces; they are not evidence that the kernel already provides a complete desktop session or mobile operating system.

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)
[![Native desktop](https://github.com/Ivan-VHS/DAK/actions/workflows/native-desktop.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/native-desktop.yml)

## Native desktop build

[**Native desktop build workflow**](.github/workflows/native-desktop.yml) · [GitHub Releases](https://github.com/Ivan-VHS/DAK/releases)

The native Qt host desktop runs under an existing host operating system; it is not a Duck kernel desktop session. The `native-desktop.yml` workflow builds and tests the native desktop and publishes `DAK-Native-Desktop-Windows-x64.zip` to a GitHub Release only for `v*` tags. The currently published Releases contain a source preview and a separate 4 GiB bootable ISO preview; no Windows native-desktop bundle is listed as of 2026-12-09.

- **MORA desktop shell.** A local desktop environment with an application catalogue, browser workspaces and system panels. The catalogue distinguishes browser modules, MORA tools and external native applications; listing an app does not mean every underlying service is complete.
- **Native host application.** The optional Qt 6 Widgets target opens real top-level host-OS windows. It runs as a normal host application, not as a desktop launched by the DAK kernel.
- **x86-64 boot foundation.** The Stage 1 image validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB physical frame, reports the boot marker and halts. BIOS and UEFI boot checks have passed in QEMU.
- **Reaper policy integration.** Reaper supplies reference policy contracts for system and application behavior. Reference-runtime success does not establish native kernel enforcement.
- **Native capability ledger.** DAK includes a C11 kernel/core capability-ledger implementation with its own tests and sanitizer workflow. Integration with active process, syscall, scheduler and device paths remains incomplete.
- **Federated workbenches.** Reaper, Pytyliki, OPlague and VentuSample are pinned as separate source projects with their own code, tests and license notices.

## Two separate experiences: MORA and the kernel

| Part | What it provides | Current boundary |
|---|---|---|
| x86_64 boot path | Limine handoff, Boot Info validation, early frame allocation, bounded boot audit journal and capability-ledger initialization | Experimental early boot; volatile single-writer audit only; no process or syscall authority enforcement |
| Native contracts | Boot metadata, memory invariants, descriptor tables, capability ledger, event journal and related C APIs | Tested libraries are not a complete kernel service |
| Windows hardware management | Hardware inventory, Driver Store export, selected Windows Update driver installation, and exact PnP enable/disable/restart/remove | Host-side admin operations with explicit confirmation and a local journal; not kernel-owned driver loading |
| MORA host desktop | Native Qt 6 desktop/workbench | Runs under the host OS, not as the DAK kernel compositor |
| Browser desktop | Local web shell and application panels | Does not boot the kernel or execute privileged operations |
| Mobile shell | Touch-first PWA under mobile-dak/ | Browser/PWA foundation, not a native mobile OS or Android ROM |
| Reaper policy | Versioned reference contracts for system policy | Reference-runtime contracts are not native kernel enforcement |

## Architecture

~~~text
                        Duck
                         |
          +--------------+---------------+
          |              |               |
          v              v               v
     x86_64 boot     native contracts   host surfaces
          |              |            /      |      \\
          v              v           v       v       v
      early kernel   tested C APIs  MORA   browser   mobile PWA
                                      desktop shell
~~~

The host binds to loopback and serves the MORA desktop with its local application-discovery and allowlisted launch interface. Native project launches depend on the corresponding repository and its documented entry point or built executable being present.

For a browser-only reference preview:

~~~sh
python -m http.server 8000
~~~

Open the local MORA page in your browser. This preview does not provide the native process bridge, so native launch controls remain unavailable.

The PWA includes touch-sized navigation, app search, local appearance preferences, reduced-motion support, a web app manifest and an offline static-asset cache. It does not execute host processes. Windows hardware operations are provided only by the separately launched native agent/desktop.

## Build and test

The unified local check runs the repository's supported native, kernel, Python and browser test contours through one entry point. On Linux, install Python 3.10+, Node.js 18+, CMake 3.21+, a C11 compiler, Clang, LLD and Make, then run:

~~~sh
make check
~~~

This configures/builds the root native contract libraries and runs CTest, builds the experimental freestanding kernel and initramfs before the native kernel tests, runs the Python suite and repository validators, and executes the Mora browser-shell tests. It is a consolidated verification command, not a claim that DAK already provides a complete installable operating system.

Build only the kernel and initramfs artifacts with:

~~~sh
make build-image
~~~

The Qt desktop remains an optional host application and is built separately from the kernel. Consult the current desktop build guide for Qt modules and platform-specific setup.
## Kernel status

[Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Release edition](docs/RELEASE_EDITION.md) · [Ecosystem integration](docs/ECOSYSTEM_INTEGRATION.md) · [System services](docs/DAK_SYSTEM_SERVICES_V1.md) · [Documentation index](docs/README.md)

DAK now records **x86_64 as the primary target for Intel and AMD**. The architecture policy retains **Elbrus as a compatibility-preserved track**; this recognition does not claim that an Elbrus compiler backend, boot image or physical-hardware test matrix is already available. The x86_64 target is vendor-neutral and does not split Intel and AMD into incompatible code paths.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md). Architecture changes require an ADR when they alter ownership, public contracts or system invariants. Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

## HopeYouRise / HYR

Duck includes a bounded C11 host-adapter contract for running HopeYouRise as an unprivileged user-space game. The adapter validates session authority, ordered input, fixed-step budgets and presentation surfaces; concrete input, process and compositor providers are still required. See [HYR User-Space Integration v1](docs/HYR_USER_SPACE_INTEGRATION_V1.md).

## SAMBU Experimental Lab

The SAMBU-era recovery workbench is now rooted at [workbench/experimental-lab](workbench/experimental-lab/README.md), with its canonical work register in [ecosystem/legacy-work-register.v1.json](ecosystem/legacy-work-register.v1.json). Unclassified source bundles are isolated in the [neutral recovery intake](workbench/experimental-lab/UNCLASSIFIED_SOURCE_RECOVERY.md).

## Engineering documentation

- [Documentation index](docs/README.md) — system, kernel, service and integration catalog.
- [Ivan-VHS portfolio delivery](distribution/PORTFOLIO_DELIVERY.md) — release, build, package, install-mode and stable-publication matrix for all ten repositories.
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, evidence and consolidation rules.
- [Documentation control](docs/DOCUMENTATION_CONTROL.md) — publication, evidence and naming rules.
- [Documentation application matrix](docs/DOCUMENTATION_APPLICATION_MATRIX_V1.md) — canonical topic owners and consolidation boundaries across all ten Ivan-VHS repositories.
- [Compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation maintenance.
- [MORA Experience v1](docs/MORA_EXPERIENCE_V1.md) — implemented adaptive layouts, workspace profiles, accessible presentation and portable preferences.
- [Architecture](docs/ARCHITECTURE.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Native platform notes](native/README.md)
- [Host hardware management v2](docs/DAK_HOST_HARDWARE_V2.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

The repository's licensing status and third-party notices are described in [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Do not assume that every bundled component has the same redistribution terms.

## Commercial 66 visual system

This repository uses the shared [COMMERCIAL 66 palette](design-system/COMMERCIAL_66_COLOR_SYSTEM_V1.md) with [machine-readable tokens](design-system/commercial-66.json). Visual balance target: **60% neutral surfaces / 25% structural contrast / 10% primary accent / 5% supporting and status accents**. DAK identity accent: **Signal Yellow** (`#FFC928`). Boot stages, system-state signals and game data keep their semantic meaning and dedicated colors.
## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.


## Production readiness (OS and applications)

The 222-point production-readiness gate, C11 host CLI, Reaper policy layer and evidence-ledger format are documented in [docs/PRODUCTION_READINESS_222.md](docs/PRODUCTION_READINESS_222.md). The gate is profile-aware and does not mark checks as passed without recorded evidence.
