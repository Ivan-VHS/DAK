# 🦆 DAK — Reaper-First Operating-System Project


## 🧸 Kids’ Corner

**What is this?** DAK is the home of the Duck operating-system project and its related tools. An operating system is the manager that helps a computer start, run programs and talk to devices.

**How do I use it?** Begin with the build and status notes in this README. Try system experiments only in the documented test environment, such as a virtual machine when the instructions say so.

**Remember:** The project is in development. Do not replace your everyday operating system, change boot settings, or install drivers or firmware just because a page describes a future idea.

**Little dictionary:** kernel = the computer’s main manager; app = a tool you open; driver = a translator between the system and a device.


<p align="center">[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>

> **Psychoporter 666** — architectural precision × exploratory energy × traceable evidence. [Shared documentation style](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md).  
> **Editorial revision · 2026-11-28:** presentation and navigation updated; original authorship, license terms and third-party attribution are retained.


[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml) [![Boot image](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/boot-image.yml?branch=main&label=Boot%20image)](https://github.com/Ivan-VHS/DAK/actions/workflows/boot-image.yml) [![Native DAK](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/native-mora.yml?branch=main&label=Native%20DAK)](https://github.com/Ivan-VHS/DAK/actions/workflows/native-mora.yml)

> **A Reaper-first system foundation, a native host desktop and a federated local-first toolchain — with every boundary visible.**

**State:** Experimental · x86_64 Stage 1 QEMU-verified · **Version:** Stage 1 boot foundation · **README standard:** Psychoporter 666 v1.1 · **Last reviewed:** 2026-11-25 UTC · **Source:** [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK)

<p align="center"><img src="assets/readme/dak-overview.svg" alt="DAK system architecture overview" width="100%"></p>

## Quick navigation

[🚀 DAK Desktop HTML demo](desktop/demo/index.html) · [Documentation](docs/README.md) · [Source](https://github.com/Ivan-VHS/DAK) · [Issues](https://github.com/Ivan-VHS/DAK/issues)

## Mission & scope

DAK is an experimental Reaper-first operating-system project. Its current work is intentionally split into a bootable kernel foundation, Reaper policy contracts and a host-native DAK desktop application.

## Capabilities

- The x86_64 Stage 1 path validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB frame, emits the Stage 1 serial success marker and halts. QEMU BIOS and UEFI checks pass.
- Reaper provides a reference policy-contract track, including 40 Core Subsystem MVP contracts. Native kernel enforcement remains pending.
- DAK has a Qt 6 Widgets host-native desktop application with host-managed windows and a local app catalogue. It is not launched by the Stage 1 kernel.
- desktop/demo/index.html remains available as a browser reference preview. It is not a native compositor or the kernel desktop.

## DAK Desktop

- The Qt 6 host-native shell opens separate top-level windows managed by the host OS; it is not the DAK kernel compositor.
- Reaper desktop policies validate window actions, geometry, density profiles and versioned session snapshots.
- The [interactive HTML demo](desktop/demo/index.html) runs locally; resource and device values are illustrative demo data.
- Architecture and engineering direction: **Ivan-VHS**. See [DAK Desktop](docs/DAK_DESKTOP.md).

## Contents

- [System map](#system-map)
- [Capabilities](#capabilities)
- [Source federation and integrity](#source-federation-and-integrity)
- [Build native DAK](#build-native-dak)
- [Browser reference preview](#browser-reference-preview)
- [Build the release image](#build-the-release-image)
- [Kernel status and next layers](#kernel-status-and-next-layers)
- [Native kernel integrity contracts](docs/NATIVE_KERNEL_CORE_V1.md)
- [Architecture targets](#architecture-targets)
- [Source federation and integrity](#source-federation-and-integrity)
- [Licensing and attribution](#licensing-and-attribution)
- [Engineering rule](#engineering-rule)

## System map

Reaper is integrated into the native **Duck Desktop** maintenance workspace as a first-class developer tool. It discovers the pinned `projects/reaper` checkout, opens Reaper Studio in its own process and delegates static checks to Reaper's own CLI. It does not embed a second language runtime into DuckOS.

Initialize the specialist checkout and inspect the integration:

```sh
git submodule update --init projects/reaper
duckos reaper status
duckos reaper studio
duckos reaper check ./examples/program.rpr
duckos reaper typecheck ./examples/program.rpr
```

Reaper Studio is also available directly from the native Mora launcher and through `duckos reaper studio`. Native launch is handled by the DuckOS user-space integration. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).

## Native specialist application launcher

The native Mora catalogue exposes the four federated projects as separate user-space applications. Reaper keeps its existing Studio workbench; Pytyliki opens its Windows GUI when built; OPlague opens its Python/Tk workbench; VentuSample opens its Qt 6 workstation when built. The launcher checks project paths, platform support and binary availability before enabling the Open action. It never runs a shell command or builds imported projects automatically.

```sh
duckos apps list
duckos apps open reaper
duckos apps open pytyliki
duckos apps open oplague
duckos apps open ventusample
```

Build and platform requirements are documented in [Native specialist applications](docs/NATIVE_PROJECT_APPLICATIONS.md).

## Visual system and offline support

The portable palette and geometry tokens are maintained in [mora/theme.json](mora/theme.json). The application registry and visual tokens are packaged as JSON resources; no web cache or browser runtime is part of the native application.

## Hardware inventory and driver audit

Collect a bounded, read-only snapshot of PCI/USB devices on Linux or present Plug-and-Play devices on Windows:

```sh
duckos hardware-inventory --output hardware-inventory.json
```

The versioned [hardware inventory contract](schemas/hardware-inventory.v1.schema.json) records detected bus IDs, driver binding state and privacy-preserving per-snapshot identity hashes. It does not install, update, enable or unload drivers. Use Reaper's read-only audit command to validate the snapshot and produce a diagnostic report; actual device support, signed driver packages and kernel enforcement remain native DuckOS work.

## Run and validate

Install and launch the native desktop (Python must include Tk support):

```sh
python -m pip install '.[native-ui]'
duckos mora gui
# or: duckos-mora
```

Run the Python validation suite:

```sh
python -m pip install jsonschema
python -m unittest discover -s tests -v
python tools/validate_app_catalog.py
```

The tests cover the native Qt user-space shell and local helper logic; they do not prove kernel, driver, compositor or boot-image behavior.


### Optional native UI toolkits

The primary desktop is PySide6. Install only the optional profiles that are needed:

```sh
python -m pip install '.[native-ui,terminal-ui,plots]'
duckos mora tui
duckos mora plot

python -m pip install '.[gpu-tools]'
duckos mora gpu

duckos mora scene

# Platform-only extras when needed:
python -m pip install '.[windows-native]'  # Windows
python -m pip install '.[macos-native]'    # macOS
duckos mora bridges
```

The complete 66-toolkit evaluation is recorded in [GUI framework architecture](docs/GUI_FRAMEWORK_ARCHITECTURE.md). The list is a compatibility matrix, not a bundle of mandatory dependencies. Textual, Dear PyGui, PyQtGraph and Qt Quick have separate entry points; web and WebView runtimes remain excluded.

## Release packaging and deployment planning

The native Python toolchain now provides deterministic, optionally Ed25519-signed component bundles, SHA-256 inventory and verification, plus non-destructive GPT A/B/recovery/data layout planning for USB, PXE, UEFI HTTP Boot/iPXE and cloud deployment targets.

See [Release and deployment tooling](docs/DEPLOYMENT.md). These commands produce a verified component archive or deployment plan; they do not yet build a bootable ISO/USB image, install to a physical disk, convert cloud images, or implement firmware Secure Boot and boot rollback.

## System architecture and maturity

The 2026 OS design directions are tracked as service contracts in [Mora system policy](mora/system-policy.json) and in the [Mora integration guide](docs/MORA_INTEGRATION.md).

| Area | Current native Mora shell | Native DuckOS work still required |
|---|---|---|
| Intent UI and approvals | Limited allowlisted local actions with review | privileged action broker, audit and rollback |
| Local models and AI-native scheduling | Not connected | local inference runtime, NPU discovery and kernel scheduler |
| Immutable atomic updates | Local settings snapshot only | signed images, A/B slots, boot verification and recovery |
| Sandboxing and zero trust | Preferences only | per-process isolation, capability checks and device broker |
| Provenance | SHA-256 only | C2PA parsing, signer trust and signature validation |
| Adaptive workspace | PySide6 Qt Widgets launcher, search, category filters and reduced-motion preference | native compositor, display migration, virtual workspaces and XR runtime |
| Multimodal input | Keyboard, pointer and touch | speech, gesture and accessibility services |
| Windows/Linux compatibility | PE32/PE32+ header, section and import inspection; prefix scaffolding and CLI diagnostics | native executable loader, Win32/NT APIs, graphics/audio translation and launcher integration |
| Declarative configuration | Versioned shell preference object | system-wide desired-state and package manager |
| Energy awareness | UI profile preference | CPU/GPU/NPU scheduler, thermal policy and VRR |
| Hardware inventory | Read-only PCI/USB (Linux) and PnP (Windows) snapshot | PCI/USB/ACPI enumeration in kernel, signed driver installation and device recovery |

No Mora user-space control is described as a native kernel, driver, sandbox, updater or hardware implementation. In particular, PE inspection is not Windows program execution, settings snapshots are not atomic OS rollback, and SHA-256 does not authenticate a file's author.

## DuckOS Extended Terminal

The separate user-space extended terminal is available through `duckos terminal`. It provides an allowlisted command registry for existing hardware, desktop, DuckBridge, compatibility and module diagnostics, plus local aliases, bounded history, prompt settings and an explicit extension API. It does not launch a host shell, execute arbitrary commands or load third-party extensions automatically. See [Extended Terminal](docs/EXTENDED_TERMINAL.md) for commands, state handling, security boundaries and tests.

~~~sh
duckos terminal
duckos terminal run "hardware inventory"
duckos terminal run "bridge runtimes"
~~~

## Build native DAK

The release-image path targets Linux x86_64 and requires Git/submodules, GCC/G++, CMake, Python 3 build tooling, Node.js 22, Qt 6 Widgets, xorriso, curl, tar, QEMU and OVMF.

~~~sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

The Qt desktop target is optional and is skipped when Qt 6 Widgets is not found. DAK runs as a host-native application; it is not started by the Stage 1 kernel.

## Interactive HTML desktop demo

The standalone Mora desktop demonstration lives in `mora/demo.html`, with its own `demo.css` and `demo.js`. It is intended for browser-based design review and does not replace the Qt host-native shell, the kernel compositor or a DuckOS user session.

<p align="center">
  <img src="assets/readme/duckos-desktop.webp" alt="DuckOS Mora desktop with navigation sidebar, workspace overview, app cards and dock" width="100%">
</p>
<p align="center">
  <img src="assets/readme/duckos-launcher.webp" alt="DuckOS Mora application launcher with searchable app catalogue" width="49%">
  <img src="assets/readme/duckos-app-window.webp" alt="DuckOS Mora Reaper workbench preview window" width="49%">
</p>
<p align="center">
  <img src="assets/readme/duckos-quick-settings.webp" alt="DuckOS Mora quick settings panel" width="49%">
</p>

### Run locally

Node.js 18 or newer is sufficient; no package installation, CDN or external service is required.

```sh
node scripts/mora-demo-server.mjs
```

Open [http://127.0.0.1:8766/](http://127.0.0.1:8766/) in a browser. Keep the terminal open while viewing the demo and press `Ctrl+C` to stop the local server. Set `DUCKOS_DEMO_PORT` to use another local port.

The server binds only to `127.0.0.1` and serves only the demo HTML, CSS and JavaScript files. It does not expose the rest of the repository.

### Included interactions and limits

The preview includes 34 catalogue entries, app search and category filters, movable/minimizable/maximizable app windows, dock actions, three workspace selectors, quick settings, notification examples, a local Poi note draft and a user-selected Abriganza file metadata display. The Abriganza preview reads only the selected file's name and size; it does not read or execute file contents.

Status labels and workspace summary figures are demonstration content, not live CPU, memory, battery, network or kernel telemetry. Workbench cards describe the separate Reaper, Pytyliki, OPlague and VentuSample projects but do not launch their binaries, load drivers or request system privileges.

Run the repository test suite with Node.js:

```sh
npm test
~~~
Windows PowerShell:
~~~powershell
.\scripts\run-mora.ps1
npm test
~~~

The browser shell is a reference surface. It is not a native compositor and does not imply kernel integration.

## Build the release image

~~~sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
~~~

The release pipeline validates pinned repositories, runs project builds/tests, generates a SHA-256 inventory and assembles a hybrid BIOS/UEFI ISO. This is a source-and-tools preview, not a complete installable OS.

## Kernel status and next layers

See [Native kernel integrity contracts v1](docs/NATIVE_KERNEL_CORE_V1.md) for the new policy model and its native implementation gates.

| Layer | Status |
|---|---|
| Limine handoff and Boot Info v1 | Implemented; QEMU-verified |
| Early physical-frame allocation | Implemented for Stage 1 |
| Reaper Core Subsystem MVP | 40 reference contracts; native enforcement pending |
| Page tables and address spaces | Pending |
| Bootstrap CPU inventory, MCE/MCA capability discovery and BSP scheduler descriptor | Implemented; BIOS/UEFI QEMU boot-tested |
| Task dispatch, preemptive timers, AP startup, APIC/IPI and MCA record recovery | Pending |
| Process model and syscall ABI | Pending |
| Kernel-enforced capabilities and zero-copy IPC | Pending |
| PCI/USB/ACPI and isolated driver runtime | Pending |
| Filesystem, service supervisor, installer and persistent session | Pending |
| Native compositor, GPU and audio stack | Pending |

The current kernel stage now also performs read-only CPUID/MCE/MCA discovery and initializes one BSP scheduler descriptor. It still does not provide task dispatch, SMP/AP startup, timer preemption, MCA-bank capture or OS recovery, process isolation, driver loading, storage, networking, a persistent user session or kernel-enforced sandboxing. DAK catalogue entries do not execute manifest commands or grant hardware privileges.

## Architecture targets

x86_64 is the primary target for Intel and AMD. Elbrus remains a preserved compatibility track; this does not claim an available Elbrus compiler backend, boot image or physical-hardware test matrix.

## Source federation and integrity

The active source set is pinned in federation/repositories.v1.json. Initialize the exact recorded revisions with:

~~~sh
git submodule update --init --recursive
~~~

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

- [Mora Commons unified application catalogue](docs/MORA_COMMONS.md)
- [Preinstalled application suite](docs/PREINSTALLED_APPLICATIONS.md)
- [Mora shell and native integration](docs/MORA_INTEGRATION.md)
- [DuckBridge runtime discovery and launch planning](docs/DUCKBRIDGE.md)
- [Mora Boost and OPlague gaming integration](docs/GAMING_PERFORMANCE_INTEGRATION.md)
- Mora desktop includes a keyboard-accessible blade launcher with app channels, local favorites and live open-window count.
- Mora's responsive workspace targets 8K/5K, 4K/UHD, QHD, Full HD, laptops, tablets and phones, including 16:10 and narrow-height layouts.
- [Mora machine-readable system policy](mora/system-policy.json)

## License and legal status

No LICENSE file or license declaration is present at the repository root. Do not assume MIT, Apache-2.0 or redistribution rights. A license must be selected and approved by the rights holder before distribution.

Do not redistribute bundled or third-party materials outside the applicable license grants. A Git submodule pin records a source revision; it does not change ownership or license terms.

## Licensing and attribution

The federated workbenches remain independently licensed. Their declared license identifiers and pinned source revisions are recorded in [the repository federation manifest](federation/repositories.v1.json). Preserve each upstream repository's `LICENSE` file and applicable notices with its source; federation does not relicense or transfer ownership of those components.

The DAK root repository currently has no root-level `LICENSE` file, so this README does not claim a single project-wide license for DAK-owned files or for the federated source. A root-project license remains an explicit governance decision and should be published before a common license grant is claimed.

## Engineering rule

Describe behavior from source, tests, schemas, build output and CI evidence. A catalogue or roadmap is not proof of implementation. Browser preferences are not kernel enforcement; PE inspection is not process execution; a checksum is not proof of authorship.

---

<p align="center"><sub>Psychoporter 666 README Standard v1.0 · Ivan-VHS · 2026-11-25 UTC</sub></p>

## Contributing

Read the [CONTRIBUTING.md](CONTRIBUTING.md) guide before changing code, contracts or documentation. Keep changes reviewable, run the affected checks and describe implementation evidence accurately.

## Related mathematical research

The [Vyunenko Theory K3 v0.4.0 proposal](https://github.com/Ivan-VHS/Kaskad/pull/36) documents CRT splitting of the radix-1000 completion and unique infinite positional coefficient sequences. This is an external mathematical reference only; it does not change DAK's kernel, boot protocol, Reaper policy contracts, host desktop, app catalogue, ABI, release image or project licensing. See [the local research note](docs/VYUNENKO_K3_RESEARCH_REFERENCE.md).
