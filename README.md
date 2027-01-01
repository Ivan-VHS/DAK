# Duck — Experimental x86_64 Operating System

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md) · **Shared identity:** [DuckID](projects/duckid/README.md)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** This repository is part of an evidence-led engineering portfolio. The shared parent layer unifies contrast, typography and a restrained gold signal; the product's own identity, technical scope and maturity remain authoritative. [Portfolio brand standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).


![DAK — Boot Deck](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


**An experimental x86_64 operating-system foundation with separate desktop and mobile shells.**

DAK develops a bootable kernel foundation, native platform contracts and the MORA desktop experience as distinct engineering layers. Browser and mobile PWA interfaces are host-side surfaces; they are not evidence that the kernel already provides a complete desktop session or mobile operating system.

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## Visual overview

The subsystem registry is an ownership and dependency map. It does not mean that every listed subsystem is complete or hardware-qualified.

## Architecture at a glance

## Moi — virtual fitting and wardrobe rules

[**Moi**](projects/vertical-wardrobe/README.md) — the DAK/Mora virtual fitting application. The existing ten original apparel modules, custom garment import, 100-rule wear code, manual 2D layers, session builds and PNG export remain available. The optional local AI mode adds pose keypoints, 18-class body/clothing segmentation and generative try-on behind a loopback-only service. It is an experimental image-generation estimate, not physical fabric simulation or exact sizing. Read the [AI licence and setup notes](projects/vertical-wardrobe/ai/README.md) before installing optional models. Open Moi from Mora or use `http://127.0.0.1:4173/projects/vertical-wardrobe/`.

## Desktop application downloads

Kernel, services, applications, and host tools remain separate trust and privilege domains. A declared interface or host-side test does not by itself prove live kernel enforcement.

## Build and verify

Different targets have different requirements. Use the appropriate verification lane instead of treating one passing test as proof of the whole operating system.

## System surfaces

| Layer | Current scope | Boundary |
|---|---|---|
| x86_64 boot path | Limine handoff, Boot Info validation, early frame allocation, bounded boot audit journal and capability-ledger initialization | Experimental early boot; volatile single-writer audit only; no process or syscall authority enforcement |
| Native contracts | Boot metadata, memory invariants, descriptor tables, capability ledger, event journal and related C APIs | Tested libraries are not a complete kernel service |
| MORA host desktop | Native Qt 6 desktop/workbench | Runs under the host OS, not as the DAK kernel compositor |
| Browser desktop | Local web shell and application panels | Does not boot the kernel or execute privileged operations |
| Mobile shell | Touch-first PWA under mobile-dak/ | Browser/PWA foundation, not a native mobile OS or Android ROM |
| DuckID identity platform | Independent local Duck profile and loopback OIDC authority, per-app SSO/PKCE, Ed25519/JWKS signing, rotating sessions, GitHub App/OAuth and generic external OIDC federation | Host-side identity service; does not replace OS account authentication or create a public identity service |
| Reaper policy | Versioned reference contracts for system policy | Reference-runtime contracts are not native kernel enforcement |

## Architecture

~~~text
                        DAK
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

The kernel and host interfaces have separate build and execution lifecycles. Do not infer kernel capability from a browser preview, desktop application or policy specification.

## Run the browser desktop

**Requirement:** Python 3.

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Open [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Stop the server with Ctrl+C.

The browser shell includes the application catalogue, panels, appearance settings and command palette. The optional local newsroom service can be started separately:

~~~sh
PYTHONPATH=native/services python -m duckos_services news serve
~~~

The service binds to 127.0.0.1:8765, reads RSS/Atom feeds and maintains a local cache. Without it, the shell remains usable without fabricating headlines.

## Run the mobile PWA

Serve the repository root:

~~~sh
python -m http.server 8000
~~~

Open http://localhost:8000/mobile-dak/ in a browser. Service-worker installation requires HTTPS or localhost. Use the browser's Add to Home Screen action to install the PWA shell.

The PWA includes touch-sized navigation, app search, local appearance preferences, reduced-motion support, a web app manifest and an offline static-asset cache. It does not execute host processes.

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

The native boot path is an experimental Stage 1 foundation, not a complete process kernel or a desktop-ready operating system.

## Mora — the desktop experience

Mora is Duck's shared desktop shell and session centre. Its current host-native composition provides an application catalogue, workspaces, central work area, status surfaces, dock, quick settings, and application panels. The visual language uses black structure, white content, and yellow focus/action accents.

| Path | Responsibility |
|---|---|
| projects/duckid/ | Shared provider identity and OS credential broker |
| native/services/ | DuckOS host-side services, including the DuckID integration bridge |
| projects/duckid/ | Local identity authority, app registry, OIDC federation, OS-backed credential vault and Git helper |
| kernel/ | Early kernel source and boot path |
| foundation/ | Boot metadata and low-level contracts |
| native/ | Native kernel, initramfs, platform services and utilities |
| desktop/ | Browser reference desktop |
| desktop-native/ | Host-native Qt desktop |
| mobile-dak/ | Mobile PWA and integration scaffolding |
| projects/ | Integrated project sources |
| docs/ | Architecture, implementation status and release records |

## Engineering rules

- Default-deny behavior for missing, stale, malformed, or unverifiable capability data.
- Bound lengths, ranges, counts, offsets, timeouts, queue depth, and resource budgets.
- Keep policy decisions separate from completed native effects.
- Keep privilege narrow: kernel enforcement, user-space orchestration, desktop presentation.
- Treat recovery, health checks, bounded retries, and rollback as explicit design concerns.
- Label maturity precisely: specified, implemented, tested, integrated, or release-verified.

## Read the source

- [Architecture](ARCHITECTURE.md)
- [Getting started](GETTING_STARTED.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [Kernel authority and boot audit](docs/DAK_KERNEL_ARCHITECTURE_V2.md#capability-and-resource-authority)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Native desktop qualification](docs/NATIVE_DESKTOP_QUALIFICATION.md) — real windows, Per-Monitor-V2 DPI and multi-monitor checks.
- [Mobile shell](mobile-dak/README.md)
- [Native platform notes](native/README.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

## Search terms

## Shared visual system

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Human Agency

[Human Agency implementation and verification](docs/HUMAN_AGENCY_V1.md)
