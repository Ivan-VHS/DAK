# DAK — Reaper-First Operating-System Architecture

**A machine authority built layer by layer. Every boundary explicit. Every capability earned by evidence.**

DAK is an experimental x86-64 operating-system project. It separates four responsibilities that must not be confused: a native boot/kernel foundation, Reaper policy contracts, host-native applications and a reproducible ecosystem payload. The current image demonstrates a verified Stage 1 boot path—not a complete desktop operating system.

[Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Bootable image](docs/BOOTABLE_IMAGE.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md) · [Documentation index](docs/README.md)

![DAK architecture overview](assets/readme/dak-overview.svg)

## System at a glance

The four authoritative upstream source checkouts are pinned by exact Git commits under `ecosystem/`. The separate `projects/` trees are DAK-owned integration and compatibility snapshots: they preserve host-specific adapters and release inputs, are not upstream mirrors, and are not overwritten by submodule synchronization. Each upstream checkout retains its own Git history and license. Host binaries remain user-space artifacts, never kernel binaries.


## Technical Atlas visual standard

The desktop surfaces follow the shared [Ivan-VHS Technical Atlas Visual System v1](docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md): blueprint grid, numbered navigation, technical annotations, opaque work panels, explicit state and accessible light/dark tokens. The system is a presentation contract; it does not change kernel, host-process, hardware or application execution boundaries.

<p align="center"><img src="assets/readme/technical-atlas-visual-language.svg" alt="Technical Atlas design plate showing a generic layered desktop workbench, callouts, inspector and evidence table; this is a concept diagram, not a screenshot of a running application." width="100%"></p>

The design plate above documents the intended visual language; it is **not** a live application capture. Existing desktop image assets remain available: [native desktop](assets/readme/duckos-desktop.webp) · [application window](assets/readme/duckos-app-window.webp) · [launcher](assets/readme/duckos-launcher.webp) · [quick settings](assets/readme/duckos-quick-settings.webp).

The browser reference preview has a separate [live screenshot workflow](.github/workflows/readme-screenshots.yml). It captures the rendered page in CI and uploads a reviewable artifact; it does not commit unreviewed images to the repository.

## Run the desktop shell

| Layer | Owns | Current boundary |
|---|---|---|
| Boot and kernel | Firmware handoff, Boot Info validation, early physical-frame allocation and low-level machine state | Stage 1 only; kernel halts before user mode |
| Reaper policy | Typed contracts, deterministic decisions and conformance cases | Reference runtime; no implicit privileged effects |
| Native host services | Host-OS integration, app windows and optional device adapters | Runs as a host application, outside the kernel |
| Ecosystem payload | Pinned peer sources, documentation, schemas, notices and host tools | Source-and-tools distribution, not kernel executables |

The kernel is the intended authority for hardware-visible system state. A policy decision is not an authorization by itself; admission, resource reservation, native effect execution and completion evidence must remain separate.

The four upstream repositories are pinned under `ecosystem/` by `federation/repositories.v2.json`; DAK-local snapshots under `projects/` remain a distinct compatibility layer.

**Baseline requirements:** Linux x86-64 for the ISO workflow, CMake 3.21+, GCC/binutils and the tools listed by the boot scripts. QEMU is required for virtual boot verification; OVMF is additionally required for UEFI testing. Qt 6 Widgets is optional for the host-native Mora desktop.

Build the native C11 contract/test targets:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Build the Stage 1 image:

```sh
bash boot/build-iso.sh --work-dir build/dak-boot --output build/DAK-Stage1-x86_64.iso
```

Run the BIOS/UEFI QEMU smoke test (provide OVMF firmware paths for UEFI):

```sh
bash boot/test-qemu.sh --iso build/DAK-Stage1-x86_64.iso
```

The ISO is content-sized. It is not artificially padded to 4 GiB: empty padding would only enlarge the download and would not add a filesystem, applications or missing OS functionality. A true multi-gigabyte desktop OS image depends on the native runtime layers still on the roadmap.

## Boot status — important boundary

Stage 1 has passed QEMU BIOS and UEFI boot verification. The kernel validates the firmware handoff, initializes one 4 KiB physical frame, prints DUCKOS_BOOT_OK stage=1 and halts. It does not yet start processes, a service manager, filesystem, user mode or the Mora compositor. The bundled Mora shell runs separately in the host browser from the ISO payload; it is not launched by the current kernel.

This release is therefore a bootable kernel foundation plus an offline ecosystem payload, not yet a complete installable desktop operating system. No physical hardware qualification or Secure Boot claim is made.

## Source federation

The canonical upstream checkout topology is defined in `federation/repositories.v2.json`. Initialize pinned sources with:

    git submodule update --init --recursive

Mora's four ecosystem panels are registered in federation/mora-workbenches.v1.json. Each project is user-space scoped: hardware tools remain read-only, audio processing is offline by default, and external process execution remains disabled in the browser shell.

A pre-release Git snapshot is preserved on branch archive/pre-release-snapshot-2026-11-25.

Requirements: CMake and a C++ toolchain. Qt 6 Widgets is optional; when unavailable, CMake reports the missing component and does not register `dak_desktop_native`.

```sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

Each script exposes its exact arguments through `--help`; see [boot tooling](boot/README.md) and [bootable-image evidence](docs/BOOTABLE_IMAGE.md). Building an ISO is not proof of successful boot: the corresponding QEMU gate must pass.

## What is not complete

DAK keeps four concerns distinct: boot and kernel execution, host-side applications, versioned policy contracts and reproducible source/build inputs. The [system documentation](docs/README.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [architecture decisions](docs/adr/README.md), [mathematical invariant map](math/README.md) and [federation map](federation/repositories.v2.json) describe ownership, interfaces and evidence.

Reaper service contracts for installers, packages, updates and drivers currently make plan-only decisions. They do not write disks, install packages, load drivers, touch firmware, issue DMA or switch boot slots. Host-side execution is not kernel enforcement.

DAK targets **x86-64 Intel/AMD first**. Elbrus remains a preserved compatibility track; this does not imply a completed Elbrus backend, boot image or physical test matrix. No Secure Boot, physical-hardware qualification or complete installable desktop OS claim is made.

## Mora and ecosystem UI gallery

The repository currently contains visual assets for the previous browser-reference desktop and for the four federated workbenches. The `duckos-*.webp` images below are explicitly **legacy browser-preview captures**, not screenshots of the newer Qt 6 native Mora shell. A verified capture of the current native Mora shell is not yet checked into this repository, so it is not fabricated or mislabeled here.

### Browser reference preview — legacy

![Legacy DAK browser desktop preview](assets/readme/duckos-desktop.webp)

![Legacy DAK launcher preview](assets/readme/duckos-launcher.webp)

![Legacy DAK quick settings preview](assets/readme/duckos-quick-settings.webp)

![Legacy DAK application window preview](assets/readme/duckos-app-window.webp)

### Federated workbench interfaces

These captured application views belong to the peer projects and run as host-side tools; they are not kernel windows or evidence of a kernel-owned desktop session.

![Reaper Studio interface](projects/reaper/assets/screenshots/reaper-studio.png)

![Pytyliki workstation interface](projects/pytyliki/assets/screenshots/pytyliki-workstation.png)

![OPlague workbench interface](projects/oplague/assets/screenshots/oplague-workbench.png)

![VentuSample Studio interface](projects/ventusample/assets/screenshots/ventusample-studio.png)

## Ecosystem federation

Four peer projects are pinned by exact Git commits in [the federation manifest](federation/repositories.v1.json). They retain independent source ownership, licenses and release cycles.

| Project | Role | Boundary |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Systems language and policy contracts | Native compiler/backend and privileged execution remain partial |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor discovery, bounded measurements and native inspection | User-space workstation; read-only hardware discovery |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device/driver evidence | User-space inspection; no driver installation or execution |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural samples and offline audio processing | Host-side offline audio tools |

Pinned source is not transferred ownership. Preserve each peer repository's license and notices. Host binaries packaged in a release payload are not kernel binaries.

## Project map

| Topic | Canonical reference |
|---|---|
| System architecture and ownership | [Architecture](docs/ARCHITECTURE.md) |
| Kernel invariants and boundaries | [Kernel architecture v2](docs/DAK_KERNEL_ARCHITECTURE_V2.md) |
| Current implementation evidence | [Implementation status](docs/IMPLEMENTATION_STATUS.md) |
| Stage 1 build and QEMU verification | [Bootable image](docs/BOOTABLE_IMAGE.md) · [Boot tooling](boot/README.md) |
| Reaper policy and native services | [System services v1](docs/DAK_SYSTEM_SERVICES_V1.md) |
| Host-native desktop | [DAK Desktop](docs/DAK_DESKTOP.md) |
| Interfaces and desktop object model | [DABI64 desktop contract](docs/DABI64_DESKTOP_HOST_V1.md) |
| Integration pins and boundaries | [Federation manifest](federation/repositories.v1.json) |
| Mathematical invariants | [Math index](math/README.md) |
| Durable engineering decisions | [ADRs](docs/adr/README.md) |

## Contribution and legal status

Read [CONTRIBUTING.md](CONTRIBUTING.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) and [DEPENDENCIES.md](DEPENDENCIES.md) before changing architecture, build inputs or interfaces. Security reports belong in [SECURITY.md](SECURITY.md).

**License status:** the DAK repository has no root-level `LICENSE` file or project-wide license grant. Public visibility does not grant redistribution rights. Federated projects retain their own licenses; do not relicense or redistribute their contents beyond those grants. See [licensing status](docs/LICENSING_STATUS.md).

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

- [Architecture](docs/ARCHITECTURE.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Bootable image](docs/BOOTABLE_IMAGE.md)
- [Core subsystem MVP](docs/CORE_MVP_V1.md)
- [Ecosystem integration](docs/ECOSYSTEM_INTEGRATION.md)
- [Project evolution ladder](docs/PROJECT_EVOLUTION_LADDER.md)
- [Native Reaper integration](docs/REAPER_INTEGRATION.md)
- [Documentation index](docs/README.md)

The implementation-status ledger, bootable-image guide and project evolution ladder are the authoritative records for delivered and pending system layers.

## License and legal status

No LICENSE file or license declaration is present at the repository root. Do not assume MIT, Apache-2.0 or redistribution rights. A license must be selected and approved by the rights holder before distribution.

Do not redistribute bundled or third-party materials outside the applicable license grants. A Git submodule pin records a source revision; it does not change ownership or license terms.

## Licensing and attribution

The federated workbenches remain independently licensed. Their declared license identifiers and pinned source revisions are recorded in [the repository federation manifest](federation/repositories.v2.json). Preserve each upstream repository's `LICENSE` file and applicable notices with its source; federation does not relicense or transfer ownership of those components.

The Dak root repository currently has no root-level `LICENSE` file, so this README does not claim a single project-wide license for Dak-owned files or for the federated source. A root-project license remains an explicit governance decision and should be published before a common license grant is claimed.

## Engineering rule

Describe behavior from source, tests, schemas, build output and CI evidence. A catalogue or roadmap is not proof of implementation. Browser preferences are not kernel enforcement; PE inspection is not process execution; a checksum is not proof of authorship.
