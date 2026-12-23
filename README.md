# DAK

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md) · **Shared identity:** [DuckID](projects/duckid/README.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![DAK — Boot Deck](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


**One DAK operating-system product with desktop and phone platform profiles, a shared native system core and the Mora experience.**

DAK develops a bootable kernel foundation, native platform contracts and the MORA desktop experience as distinct engineering layers. Browser and mobile PWA interfaces are host-side surfaces; they are not evidence that the kernel already provides a complete desktop session or mobile operating system.

[![CI](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml)
[![CodeQL](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/DAK/actions/workflows/codeql.yml)

## Visual overview

![DAK desktop shell preview](assets/screenshots/dak-desktop.png)

![DAK mobile shell preview](assets/screenshots/dak-mobile.png)

## Desktop application and release status

[**GitHub Releases — no DAK Native Desktop package currently published**](https://github.com/Ivan-VHS/DAK/releases)

The currently published release entry is `preview-2026-12-04` and has no attached assets (checked 2026-12-22). A separate legacy ISO archive remains listed under an older tag, but it is not a Windows native desktop package and does not represent a complete installable DAK desktop operating system. The Qt host desktop is a source-controlled host application, not a DAK kernel desktop session.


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

## Canonical product identity

The operating system's only product name is **DAK**. See [DAK Product Identity v1](docs/DAK_PRODUCT_IDENTITY_V1.md) for the boot identity contract and staged migration of legacy technical identifiers. The cross-platform hardware profiles and shared-core ownership are defined in [Unified Desktop and Mobile Platform v1](docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md).

## One OS, multiple hardware profiles

The desktop and phone builds share one DAK product identity, canonical C11 system core, capability contracts, application catalogue and Mora interaction model. Their boot and hardware adapters are platform-specific.

~~~text
                         DAK
                          |
             +------------+-------------+
             |                          |
             v                          v
        PC profile                  Phone profile
        x86-64                       ARM64
        boot/ + kernel/              AOSP + Linux GKI
             |                          |
             v                          v
        PC kernel path              Android platform
        Stage 1 verified             device port pending
             |                          |
             v                          v
        Qt Mora adapter              Compose / JNI
             |                          |
             +-------------+------------+
                           |
                           v
                 mobile-os/native
               shared C11 policy/runtime
                capability + AnthemBus
                           |
                           v
                shared app/session rules
                  and Mora design system
~~~

The active PC image still stops before native userland; the phone target still needs a reference device and a qualified DAK platform image. The Qt shell and Android APK are host/platform applications, not proof of a completed kernel session or phone ROM. See [Unified Desktop and Mobile Platform v1](docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md) and [ADR-0004](docs/adr/0004-unified-desktop-mobile-platform.md).

## Run the browser desktop

**Requirement:** Python 3.

~~~sh
python -m http.server 4173 --bind 127.0.0.1
~~~

Open [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Stop the server with Ctrl+C.

The browser shell includes the application catalogue, panels, appearance settings and command palette. The optional local newsroom service can be started separately:

~~~sh
PYTHONPATH=native/services python -m dak_services news serve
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

Browser shell tests (Node.js 18 or newer):

~~~sh
npm test
~~~

Native kernel and service targets (Clang, LLD, Python 3 and Make):

~~~sh
make -C native kernel initramfs test
~~~

These targets build the experimental freestanding image, create the initramfs archive and run the available native and Python checks. They do not provide a complete installable operating system.

Root native contract libraries (CMake 3.21+ and a C11 compiler):

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The Qt desktop is a host application and is built separately from the kernel. Consult the current desktop build guide for Qt modules and platform-specific setup.

## Kernel status

The early boot path validates boot information, initializes early structures, performs the currently implemented memory work, emits diagnostics and stops. It does not yet provide a complete user-space session.

Do not treat process isolation, a complete scheduler, syscall execution, full virtual-memory and page-table lifecycle, VFS and filesystem drivers, device enumeration, native networking, general driver loading or a complete graphics stack as completed kernel capabilities unless implementation status and tests explicitly say so.

## Repository map

| Path | Responsibility |
|---|---|
| projects/duckid/ | Separate DuckID identity authority, app registry, OIDC federation, OS-backed credential vault and Git helper |
| native/services/ | DAK user-space services, including the separate DuckID integration bridge |
| kernel/ | Early kernel source and boot path |
| foundation/ | Boot metadata and low-level contracts |
| native/ | Native kernel, initramfs, platform services and utilities |
| desktop/ | Browser reference desktop |
| desktop-native/ | Host-native Qt desktop |
| mobile-dak/ | Mobile PWA and integration scaffolding |
| projects/ | Integrated project sources |
| docs/ | Architecture, implementation status and release records |

## Engineering documentation

- [Documentation index](docs/README.md) — system, kernel, service and integration catalog.
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, evidence and consolidation rules.
- [Documentation control](docs/DOCUMENTATION_CONTROL.md) — publication, evidence and naming rules.
- [Documentation application matrix](docs/DOCUMENTATION_APPLICATION_MATRIX_V1.md) — canonical topic owners and consolidation boundaries across all ten Ivan-VHS repositories.
- [Compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation maintenance.
- [Architecture](docs/ARCHITECTURE.md)
- [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Bootable image guide](docs/BOOTABLE_IMAGE.md)
- [Kernel authority and boot audit](docs/DAK_KERNEL_ARCHITECTURE_V2.md#capability-and-resource-authority)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Native desktop qualification](docs/NATIVE_DESKTOP_QUALIFICATION.md) — real windows, Per-Monitor-V2 DPI and multi-monitor checks.
- [Mobile shell](mobile-dak/README.md)
- [Native platform notes](native/README.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

DAK's licensing status and third-party notices are described in [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Do not assume that every bundled component has the same redistribution terms.

## Shared visual system

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.
