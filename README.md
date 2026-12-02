# 🦆 Duck — Reaper-First Operating-System Project

<p align="center">[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>

[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/DAK/actions/workflows/ci.yml) [![Boot image](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/boot-image.yml?branch=main&label=Boot%20image)](https://github.com/Ivan-VHS/DAK/actions/workflows/boot-image.yml) [![Native Mora](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/DAK/native-mora.yml?branch=main&label=Native%20Mora)](https://github.com/Ivan-VHS/DAK/actions/workflows/native-mora.yml)

> **A Reaper-first system foundation, a native host desktop and a federated local-first toolchain — with every boundary visible.**

<p align="center">
  <a href="docs/IMPLEMENTATION_STATUS.md">Mora native shell status</a> · <a href="mora/demo.html">HTML desktop demo</a> · <a href="mora/index.html">Legacy browser preview</a> ·
  <a href="docs/RELEASE_EDITION.md">Release edition</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/IMPLEMENTATION_STATUS.md">Implementation status</a> ·
  <a href="docs/IMPLEMENTATION_ROADMAP.md">Roadmap</a> ·
  <a href="docs/CORE_MVP_V1.md">Core subsystem MVP</a>
</p>

> **Current release boundary:** DuckOS has an experimental x86_64 Stage 1 kernel image that passes QEMU BIOS and UEFI boot checks. The kernel validates the firmware handoff, allocates and clears an early 4 KiB frame, emits `DUCKOS_BOOT_OK stage=1`, and halts. Mora has a host-native Qt 6 Widgets desktop application and a standalone HTML desktop demonstration for browser-based design review; neither is started by this Stage 1 kernel. The HTML demonstration is not a kernel compositor or the native shell.

## System map

~~~mermaid
flowchart TB
  subgraph BOOT["x86_64 Stage 1 — QEMU verified"]
    L["Limine handoff"] --> B["Boot Info v1"]
    B --> F["Early 4 KiB frame"]
    F --> M["Serial marker / halt"]
  end
  subgraph POLICY["Reaper policy contracts"]
    R["Reference contracts"] --> T["Contract tests"]
    T -.-> N["Native enforcement pending"]
  end
  subgraph HOST["Mora host desktop — separate from kernel"]
    Q["Qt 6 Widgets"] --> W["Host-managed windows"]
    H["Browser reference preview"]
  end
  BOOT -.->|"desktop integration pending"| HOST
~~~

## Build native Mora

The release-image path targets Linux x86_64 and requires Git/submodules, GCC/G++, CMake, Python 3 build tooling, Node.js 22, Qt 6 Widgets, xorriso, curl, tar, QEMU and OVMF.

| Area | Present today | Boundary |
|---|---|---|
| **Mora desktop** | Qt 6 Widgets host-native shell, plus a separate 34-entry HTML/CSS/JS desktop demonstration with local windows, launcher, search, tray and screenshot documentation | Qt shell is native to the host OS; HTML demonstration is a browser preview only. Neither is started inside the Stage 1 kernel |
| **Reaper policy layer** | Startup, memory-range, scheduling, bounded IPC, capabilities, service-restart and other deterministic reference contracts | Reference-runtime policy; not yet a privileged native kernel runtime |
| **Core subsystem MVP** | 40 additional Reaper contracts for process, VM, VFS, network, graphics, audio, MAC, architecture/device, init and accessibility policy; tree-walk and VM contract suite | Policy validation only; no implicit process creation, page mapping, filesystem driver, network stack or hardware enforcement |
| **x86_64 boot foundation** | Limine handoff, Boot Info v1 validation, early monotonic physical-frame allocation and serial boot marker | Stage 1 only; no process or service session |
| **Ecosystem payload** | Pinned source, documentation, schemas, licenses, Mora assets and tested host tools | Host tools are not DuckOS kernel executables |
| **Release pipeline** | Source-pin validation, project builds/tests, SHA-256 inventory, hybrid BIOS/UEFI ISO and QEMU boot checks | Preview source-and-tools distribution, not a complete installable OS |

## Federated workbenches

The four repositories below are pinned by exact Git commits in `federation/repositories.v1.json`. Their source trees and license notices remain attributable to their own projects.

| Project | Role in the ecosystem | Native foundation |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Language, compiler tooling and system-policy contracts | C17 native track plus reference runtime |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor inspection, bounded analysis and profiling | C11 core, CLI and Windows desktop |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device/driver evidence and compatibility workbench | Local user-space inspection tools |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural samples and offline audio processing | C++20 core and optional Qt 6 desktop |

Mora workbench panels provide local documentation, descriptions and build/test guidance. The native shell and HTML demonstration do not execute manifest command strings or grant hardware privileges. The browser demonstration is a separate review surface, not an OS session.

## Build and run native Mora

Mora's native host application uses Qt 6 Widgets. App windows are separate top-level host windows managed by Windows, Linux or another supported host desktop. It does not embed a browser engine, WebView or HTML application surface.

**Linux**
```sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDUCKOS_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target duckos_mora_native --parallel
ctest --test-dir build/mora-native --output-on-failure
~~~

The Qt desktop target is optional and is skipped when Qt 6 Widgets is not found. Mora runs as a host-native application; it is not started by the Stage 1 kernel.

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
bash boot/build-release-iso.sh --work-dir build/release --output dist/Duck-Release-x86_64.iso
~~~

The release pipeline validates pinned repositories, runs project builds/tests, generates a SHA-256 inventory and assembles a hybrid BIOS/UEFI ISO. This is a source-and-tools preview, not a complete installable OS.

## Kernel status and next layers

| Layer | Status |
|---|---|
| Limine handoff and Boot Info v1 | Implemented; QEMU-verified |
| Early physical-frame allocation | Implemented for Stage 1 |
| Reaper Core Subsystem MVP | 40 reference contracts; native enforcement pending |
| Page tables and address spaces | Pending |
| Interrupts, timers and preemptive scheduler | Pending |
| Process model and syscall ABI | Pending |
| Kernel-enforced capabilities and zero-copy IPC | Pending |
| PCI/USB/ACPI and isolated driver runtime | Pending |
| Filesystem, service supervisor, installer and persistent session | Pending |
| Native compositor, GPU and audio stack | Pending |

The current kernel stage stops after firmware-handoff validation and early frame allocation. It does not yet provide process isolation, driver loading, storage, networking, a persistent user session or kernel-enforced sandboxing. Mora catalogue entries do not execute manifest commands or grant hardware privileges.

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

The implementation-status ledger, bootable-image guide and project evolution ladder are the authoritative records for delivered and pending system layers.

## License and legal status

No LICENSE file or license declaration is present at the repository root. Do not assume MIT, Apache-2.0 or redistribution rights. A license must be selected and approved by the rights holder before distribution.

Do not redistribute bundled or third-party materials outside the applicable license grants. A Git submodule pin records a source revision; it does not change ownership or license terms.

## Engineering rule

Describe behavior from source, tests, schemas, build output and CI evidence. A catalogue or roadmap is not proof of implementation. Browser preferences are not kernel enforcement; PE inspection is not process execution; a checksum is not proof of authorship.

---

<p align="center"><sub>Psychoporter 666 README Standard v1.0 · Ivan-VHS · 2026-11-25 UTC</sub></p>

## Contributing

Read the [CONTRIBUTING.md](CONTRIBUTING.md) guide before changing code, contracts or documentation. Keep changes reviewable, run the affected checks and describe implementation evidence accurately.
