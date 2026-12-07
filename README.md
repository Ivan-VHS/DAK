# DAK — Operating System Project

**A new operating system, built from first principles—and one verifiable layer at a time.**

## DAK ANTHEM — Mobile OS

DAK ANTHEM is the canonical mobile product in DAK. Its consolidated source map, architecture boundaries, install/build tracks, integration milestones and truthful implementation status are maintained in the [DAK ANTHEM Mobile Integration Master](mobile-dak/DAK_ANTHEM_INTEGRATION_MASTER.md). The [mobile shell](mobile-dak/README.md) is a PWA/native scaffold—not a bootable mobile firmware. The mobile-specific [visual system](mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md) and assets remain separate from the Mora desktop profile.


[Open Mora](desktop/index.html) · [MORA shell specification](docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md) · [Gaming Experience 133](docs/DAK_GAMING_EXPERIENCE_133.md) · [Release edition](docs/RELEASE_EDITION.md) · [Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md)

<p align="center">
  <img src="assets/readme/dak-overview.svg" alt="DAK architecture overview: Stage 1 boot, Reaper policy contracts and the separate Mora host shell" width="100%">
</p>

<p align="center">
  <a href="docs/IMPLEMENTATION_STATUS.md">Mora native shell status</a> · <a href="docs/DAK_GAMING_EXPERIENCE_133.md">Gaming Experience 133</a> · <a href="mora/index.html">Browser preview</a> ·
  <a href="docs/RELEASE_EDITION.md">Release edition</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/IMPLEMENTATION_STATUS.md">Implementation status</a> ·
  <a href="docs/IMPLEMENTATION_ROADMAP.md">Roadmap</a> ·
  <a href="docs/CORE_MVP_V1.md">Core subsystem MVP</a> · <a href="docs/DAK_SYSTEM_SERVICES_V1.md">System services v1</a>
</p>

<p align="center"><img src="assets/readme/dakos-overview.svg" alt="DAK system architecture overview" width="100%"></p>

**AETHER-PULSE:** opt-in desktop/mobile performance coordination is architecture- and policy-specified in [AETHER-PULSE v1](docs/AETHER_PULSE_ARCHITECTURE_V1.md). It is not a shipped system daemon; native platform collectors and release artifacts remain unimplemented.

The four project sources are pinned by exact Git commits, retain their individual licenses and are included under projects/. The release pipeline builds/tests their host tools and packages those results with the full source and Mora assets. Host binaries are not kernel binaries. The Mora workbench panels provide documentation and build/test guidance; browser code does not execute external commands.

## Visual evolution 1993–2026

<p align="center"><img src="assets/readme/dak-visual-evolution-1993-2026.svg" alt="DAK desktop Mora identity and the separate DAK ANTHEM mobile design profile, with shared visual influences from 1993 to 2026" width="100%"></p>

The mobile visual specification lives in [`mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md`](mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md). It is a separate product profile and does not replace the Mora desktop identity.

<p align="center"><img src="mobile/anthem-shell-concept.svg" alt="DAK ANTHEM mobile Today screen design concept; telemetry is explicitly unavailable" width="340"></p>

## Run the desktop shell

## Ownership boundary

DAK owns the operating system. Reaper is the programming language and toolchain, not the OS repository or OS product owner. DAK's Reaper-language source files remain DAK-owned OS code. See [OS source ownership v1](docs/OS_SOURCE_OWNERSHIP_V1.md) for the repository boundary.

## Mission & scope

DAK is the operating-system project and owns all OS-specific architecture, source code, policy, tests, integrations and release evidence. Reaper is a programming language and toolchain used to write and validate selected DAK policy modules; its separate repository owns language and compiler development only. DAK's native kernel, hardware and privileged enforcement remain DAK responsibilities, with bounded native mechanisms supplied through the approved Pytyliki boundary.

## Capabilities

- The x86_64 Stage 1 path validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB frame, emits DAK_BOOT_OK stage=1 and halts. QEMU BIOS and UEFI checks pass.
- DAK maintains its system-policy and Core Subsystem MVP contracts in this repository, with Reaper used as the source language and reference/VM execution tool. Native kernel enforcement remains separately gated.
- DAK now has a partial C17 Game Engine Core in host/user-space: bounded generation-safe 2D world state, fixed-point fixed-step simulation, sequenced input/events, render snapshots and audio intent. It is not yet a full graphics/audio/physics/network engine or a kernel game runtime; see [Game Engine Core v1](docs/DAK_GAME_ENGINE_CORE_V1.md).
- DAK now has a native C11 Capability Ledger v1: generation-bound resource grants, attenuating delegation, escrowed quotas, replay-safe reservations, subtree revocation and epoch invalidation. It has its own strict CMake/CTest and sanitizer workflow; process/syscall/driver integration remains pending.
- DAK has a Qt 6 Widgets host-native desktop application with host-managed windows and a local app catalogue. It is not launched by the Stage 1 kernel.
- The native `desktop-native/` target adds Windows DXGI/PDH GPU telemetry, bounded SetupAPI device controls, XInput/DirectInput controllers, WASAPI audio routing and optional ONNX CPU/DirectML/vendor-provider inference. These adapters execute in the host application, not in the Stage 1 kernel.
- desktop/index.html remains available as a browser reference preview. It is not a native compositor or the kernel desktop.

## DAK Desktop

- The Qt 6 host-native shell opens separate top-level windows managed by the host OS; it is not the DAK kernel compositor.
- DAK-owned desktop policies, written in Reaper, validate window actions, geometry, density profiles and versioned session snapshots.
- The [interactive HTML demo](desktop/demo/index.html) runs locally; resource and device values are illustrative demo data.
- Architecture and engineering direction: **Ivan-VHS**. See [DAK Desktop](docs/DAK_DESKTOP.md) · [Host hardware services](docs/DAK_HOST_HARDWARE_V1.md) · [DABI64 desktop contract](docs/DABI64_DESKTOP_HOST_V1.md).

## Contents

- [System map](#system-map)
- [Capabilities](#capabilities)
- [Source federation and integrity](#source-federation-and-integrity)
- [Build native DAK](#build-native-dak)
- [Browser reference preview](#browser-reference-preview)
- [Build the release image](#build-the-release-image)
- [Kernel status and next layers](#kernel-status-and-next-layers)
- [Architecture targets](#architecture-targets)
- [Source federation and integrity](#source-federation-and-integrity)
- [Licensing and attribution](#licensing-and-attribution)
- [Engineering rule](#engineering-rule)

## System map

~~~mermaid
flowchart TB
  subgraph BOOT["DAK native boot path — QEMU verified"]
    L["Limine firmware handoff"] --> B["x86_64 Stage 1 entry"]
    B --> V["Boot Info v1 validation"]
    V --> F["Early 4 KiB frame allocation"]
    F --> M["DAK_BOOT_OK stage=1"]
    M --> H["Kernel halts"]
  end
~~~

Linux:

    ./scripts/run-mora.sh

Windows PowerShell:

    .\scripts\run-mora.ps1

| Area | Present today | Boundary |
|---|---|---|
| **Mora desktop** | Qt 6 Widgets host-native shell, host-managed top-level windows, local app catalogue, Poi drafts, user-selected read-only file listing, plus browser reference preview | Native to the host OS; not yet launched inside a DAK user session or kernel compositor |
| **DAK policy layer (Reaper source)** | Startup, memory-range, scheduling, bounded IPC, capabilities, service-restart and other deterministic reference contracts owned and stored by DAK | Reference-runtime policy; not yet a privileged native kernel runtime |
| **Core subsystem MVP** | 40 additional Reaper contracts for process, VM, VFS, network, graphics, audio, MAC, architecture/device, init and accessibility policy; tree-walk and VM contract suite | Policy validation only; no implicit process creation, page mapping, filesystem driver, network stack or hardware enforcement |
| **DAK system services (Reaper policy source)** | [Installer, driver runtime, package manager, A/B update and audit journal](docs/DAK_SYSTEM_SERVICES_V1.md) | Plan-only decisions; no privileged disk, package, driver, firmware or boot-slot effects |
| **x86_64 boot foundation** | Limine handoff, Boot Info v1 validation, early monotonic physical-frame allocation and serial boot marker | Stage 1 only; no process or service session |
| **Ecosystem payload** | Pinned source, documentation, schemas, licenses, Mora assets and tested host tools | Host tools are not DAK kernel executables |
| **Release pipeline** | Source-pin validation, project builds/tests, SHA-256 inventory, hybrid BIOS/UEFI ISO and QEMU boot checks | Preview source-and-tools distribution, not a complete installable OS |

Run the shell contract suite with Node.js 18+:

The four repositories below are pinned by exact Git commits in `federation/repositories.v1.json`. Their source trees and license notices remain attributable to their own projects. DAK-specific operating-system source and contracts remain in this repository, including `.rpr` files authored in Reaper.

| Project | Role in the ecosystem | Native foundation |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language, compiler, runtime and developer toolchain only | C17 native track plus reference runtime; no DAK OS source ownership |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor inspection, bounded analysis and profiling | C11 core, CLI and Windows desktop |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device/driver evidence and compatibility workbench | Local user-space inspection tools |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural samples and offline audio processing | C++20 core and optional Qt 6 desktop |

Mora workbench panels provide local documentation, descriptions and build/test guidance. The native shell does not execute manifest command strings or grant hardware privileges. The browser version is retained only as a reference preview.

## Build and run native Mora

Mora's native host application uses Qt 6 Widgets. App windows are separate top-level host windows managed by Windows, Linux or another supported host desktop. It does not embed a browser engine, WebView or HTML application surface.

**Linux**
```sh
cmake -S . -B build/mora-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --target dak_mora_native --parallel
./build/mora-native/dak_mora_native
```

**Windows PowerShell** (with Qt 6 Widgets and its CMake package configured)
```powershell
cmake -S . -B build/mora-native -A x64 -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build/mora-native --config Release --target dak_mora_native
.\build\mora-native\Release\dak_mora_native.exe
```

The optional target is skipped when Qt 6 Widgets is not found. Its native shell smoke test runs through CTest in the dedicated Mora native desktop workflow. mora/apps.json is the local catalogue source; app entries do not execute commands. Poi stores drafts in host-local application settings, Abriganza lists metadata only after a folder is selected, and the VentuSample waveform remains a visual preview until an audio engine is connected.

## Browser reference preview

The previous browser shell is retained for reference only. To open it, run ./scripts/run-mora.sh on Linux or .\scripts\run-mora.ps1 on Windows. The local server binds to 127.0.0.1.

Run the browser-shell contract suite with Node.js 22+:

```sh
npm test
```

## Build the release ISO

The reproducible release build expects Linux x86_64, Git/submodules, GCC/G++, CMake, Python 3, Node.js/npm, Qt 6 Widgets, xorriso, curl, tar, QEMU and OVMF. Then:

    git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git
    cd DuckOS
    bash boot/build-release-iso.sh --work-dir build/release --output dist/DuckOS-Release-x86_64.iso

The build validates repository pins, tests Mora, builds/tests the Reaper and Pytyliki native tools, builds/tests VentuSample, verifies OPlague source and unit tests, packages source/licences/host tools, checks the payload SHA-256 inventory, and builds a hybrid BIOS/UEFI ISO. GitHub Actions runs the same pipeline and QEMU boot checks. See Release edition in docs/RELEASE_EDITION.md.

The ISO is content-sized. It is not artificially padded to 4 GiB: empty padding would only enlarge the download and would not add a filesystem, applications or missing OS functionality. A true multi-gigabyte desktop OS image depends on the native runtime layers still on the roadmap.

## Boot status — important boundary

Stage 1 has passed QEMU BIOS and UEFI boot verification. The kernel validates the firmware handoff, initializes one 4 KiB physical frame, prints DUCKOS_BOOT_OK stage=1 and halts. It does not yet start processes, a service manager, filesystem, user mode or the Mora compositor. The bundled Mora shell runs separately in the host browser from the ISO payload; it is not launched by the current kernel.

This release is therefore a bootable kernel foundation plus an offline ecosystem payload, not yet a complete installable desktop operating system. No physical hardware qualification or Secure Boot claim is made.

## Source federation

The active ecosystem is defined in federation/repositories.v1.json. Build checkouts use:

    git submodule update --init --recursive

Mora's four ecosystem panels are registered in federation/mora-workbenches.v1.json. Each project is user-space scoped: hardware tools remain read-only, audio processing is offline by default, and external process execution remains disabled in the browser shell.

A pre-release Git snapshot is preserved on branch archive/pre-release-snapshot-2026-11-25.

Requirements: CMake and a C++ toolchain. Qt 6 Widgets is optional; when unavailable, CMake reports the missing component and does not register `dak_desktop_native`.

```sh
git clone --recurse-submodules https://github.com/Ivan-VHS/DAK.git
cd DAK
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

The desktop target is optional and is skipped when Qt 6 Widgets is unavailable.

## Explore DAK

DAK keeps four concerns distinct: boot and kernel execution, host-side applications, versioned policy contracts and reproducible source/build inputs. The [system documentation](docs/README.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [architecture decisions](docs/adr/README.md), [mathematical invariant map](math/README.md) and [federation map](federation/repositories.v1.json) describe ownership, interfaces and evidence.

| Layer | Status |
|---|---|
| Limine firmware handoff and Boot Info v1 validation | Implemented and QEMU-verified |
| Early physical-frame allocation | Implemented for the Stage 1 boot path |
| Reaper core subsystem MVP (40 contracts) | Implemented on the reference runtime; native enforcement pending |
| Reaper-VHS GPU policy (v1) | Implemented as Reaper reference contracts; physical memory migration and vendor driver backend pending |
| Reusable memory manager, page tables and address spaces | Pending |
| Interrupts, timers, preemptive scheduler and process model | Pending |
| Syscall ABI, kernel-enforced capabilities and zero-copy IPC | Pending |
| PCI/USB/ACPI discovery and isolated driver runtime | Pending |
| Filesystem, service supervisor, installer and persistent user session | Pending |
| Native compositor, GPU and audio stack | Pending |
| Freestanding native Reaper compiler/backend | Pending |

There is no claim of physical-hardware qualification, Secure Boot support, a disk installer, a native Mora compositor, a general process model or kernel-enforced sandboxing. See [Implementation status](docs/IMPLEMENTATION_STATUS.md), [Core subsystem MVP](docs/CORE_MVP_V1.md), [Reaper-VHS GPU protocol](docs/REAPER_VHS_GPU_PROTOCOL_V1.md) and [Architecture](docs/ARCHITECTURE.md) for the detailed evidence ledger.

Build the foundation before the spectacle. Keep policy separate from enforcement. Keep the host desktop distinct from the kernel. Make each capability earn its place through an explicit contract and a reproducible check.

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

The federated workbenches remain independently licensed. Their declared license identifiers and pinned source revisions are recorded in [the repository federation manifest](federation/repositories.v1.json). Preserve each upstream repository's `LICENSE` file and applicable notices with its source; federation does not relicense or transfer ownership of those components.

The Dak root repository currently has no root-level `LICENSE` file, so this README does not claim a single project-wide license for Dak-owned files or for the federated source. A root-project license remains an explicit governance decision and should be published before a common license grant is claimed.

## Engineering rule

Describe behavior from source, tests, schemas, build output and CI evidence. A catalogue or roadmap is not proof of implementation. Browser preferences are not kernel enforcement; PE inspection is not process execution; a checksum is not proof of authorship.

## DAK ANTHEM — mobile product

**DAK ANTHEM** is the canonical mobile product name; **BLACKLINE** is its visual design language. The current feature branch contains a PWA shell and native Android companion scaffold, with capability-safe preview states and versioned ecosystem adapter contracts.

- Mobile source: [mobile-dak](mobile-dak/)
- Native Android scaffold: [mobile-dak/android](mobile-dak/android/)
- Architecture and integration: [mobile architecture](mobile-dak/docs/DAK_ANTHEM_MOBILE_ARCHITECTURE_V1.md), [ecosystem integration](docs/DAK_ANTHEM_ECOSYSTEM_INTEGRATION_V1.md)
- Security/release: [threat model](mobile-dak/docs/DAK_ANTHEM_THREAT_MODEL_V1.md), [release gates](mobile-dak/docs/DAK_ANTHEM_RELEASE_GATES.md), [signing setup](mobile-dak/docs/DAK_ANTHEM_SIGNING_SETUP.md)
- Status: preview scaffold; not yet a signed public APK, connected native service suite, bootable OS image or verified device release.
## Mora across the Ivan-VHS repositories

DAK hosts Mora. The cross-repository registry now covers the four existing native workbench contracts plus panel-only contracts for Kaskad, Ynifed and MEMENTO. The three new entries are specified integration surfaces, not activated native launchers. Kaskad Research Atlas is distinct from the Kaskad K3 calculator panel associated with Pytyliki.

See the [Mora ecosystem workbench map](docs/MORA_ECOSYSTEM_WORKBENCHES_V1.md), [external workbench registry](federation/mora-external-workbenches.v1.json) and [shared descriptor schema](schemas/mora-workbench.v1.schema.json).
