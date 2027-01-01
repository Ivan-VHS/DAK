# Duck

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
| x86_64 boot path | Limine handoff, Boot Info validation, early frame allocation, bounded boot audit journal, capability ledger and boot-local desktop state initialization | Experimental early boot; no process/session launch, syscall authority enforcement or kernel compositor |
| Native contracts | Boot metadata, memory invariants, descriptor tables, capability ledger, event journal, bounded desktop state core and related C APIs | Contract/test targets are not a complete user session or device-backed desktop |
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

### Linux

~~~sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target dak_mora_native --parallel
./build/mora-native/dak_mora_native
~~~

### Windows PowerShell

~~~powershell
cmake -S . -B build/mora-native -A x64 -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --config Release --target dak_mora_native
.\build\mora-native\Release\dak_mora_native.exe
~~~

## Build the preview release image

The reproducible release pipeline targets Linux x86_64 and requires the pinned source repositories, a C/C++ toolchain, CMake, Python 3, Node.js, Qt 6 Widgets, QEMU, OVMF, xorriso and the packaging utilities documented in the [release guide](docs/RELEASE_EDITION.md).

~~~sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
~~~

The image includes the DAK source, MORA shell, documentation, manifests, notices, federated projects and tested host tools. Host executables are not kernel modules and are not launched by the current Stage 1 kernel.

## MORA identity

MORA is the common visual language for Ivan-VHS desktop, mobile and tablet surfaces. Its canonical theme names are **MORA Light** and **MORA Dark**. Product-specific information density and interaction patterns may differ, but the shared identity should remain recognizable and accessible.

The MORA shell uses a local host boundary. Application launch is restricted to registered IDs and fixed host-side entry points; browser input is not treated as an arbitrary shell command. See the [MORA desktop guide](docs/MORA_DESKTOP.md) and [design-system source](ecosystem/mora/DESIGN_SYSTEM.md).

## Documentation and source ownership

[Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Release edition](docs/RELEASE_EDITION.md) · [Ecosystem integration](docs/ECOSYSTEM_INTEGRATION.md) · [System services](docs/DAK_SYSTEM_SERVICES_V1.md) · [Documentation index](docs/README.md)

DAK now records **x86_64 as the primary target for Intel and AMD**. The architecture policy retains **Elbrus as a compatibility-preserved track**; this recognition does not claim that an Elbrus compiler backend, boot image or physical-hardware test matrix is already available. The x86_64 target is vendor-neutral and does not split Intel and AMD into incompatible code paths.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md). Architecture changes require an ADR when they alter ownership, public contracts or system invariants. Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

```sh
git submodule update --init --recursive
```

The peer projects remain separate repositories with independent ownership, licenses, contracts and release cycles:

- [Reaper](https://github.com/Ivan-VHS/Reaper)
- [Pytyliki](https://github.com/Ivan-VHS/Pytyliki)
- [OPlague](https://github.com/Ivan-VHS/OPlague)
- [VentuSample](https://github.com/Ivan-VHS/VentuSample)

## Documentation

- [DAK System Surface 130 v1](docs/DAK_SYSTEM_SURFACE_130_V1.md) — Reaper catalogue, kernel desktop state primitives, capabilities and explicit provider maturity.

- [Documentation index](docs/README.md) — system, kernel, service and integration catalog.
- [Documentation control](docs/DOCUMENTATION_CONTROL.md) — publication, evidence and naming rules.
- [Compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation maintenance.
- [Architecture](docs/ARCHITECTURE.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Native platform notes](native/README.md)
- [Host hardware management v2](docs/DAK_HOST_HARDWARE_V2.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

The repository's licensing status and third-party notices are described in [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Do not assume that every bundled component has the same redistribution terms.

## Sovereign repository operations

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

## Governance: approvals, amounts and language choice

See [the approval, amounts and language policy](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md) and [its machine-readable profile](governance/approval-policy.v1.json). C, C++ and C# are accepted by module ownership and target constraints; no blanket migration is required. Non-zero spending remains blocked until currency, budget and approval bands are configured. Policy files do not replace verified GitHub Rulesets or CI enforcement.

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Compute and accelerator fabric

- [DAK Compute Fabric v1](docs/DAK_COMPUTE_FABRIC_V1.md) — provider registry, capability admission, dispatch ABI, DMA gates and workload-policy contracts.
