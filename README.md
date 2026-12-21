# DAK — Operating System Project
<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS engineering portfolio — DAK" width="100%"></p>

![Ivan-VHS](assets/ivan-vhs-brand.svg)

**An experimental x86_64 operating-system foundation with separate desktop and mobile shells.**

**A new operating system, built from first principles—and one verifiable layer at a time.**

[Open Mora](desktop/index.html) · [MORA shell specification](docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md) · [Gaming Experience 133](docs/DAK_GAMING_EXPERIENCE_133.md) · [Release edition](docs/RELEASE_EDITION.md) · [Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md)

[Open MORA](ecosystem/mora/index.html) · [MORA desktop guide](docs/MORA_DESKTOP.md) · [Release edition](docs/RELEASE_EDITION.md) · [Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Roadmap](docs/IMPLEMENTATION_ROADMAP.md)

<p align="center"><img src="assets/readme/dak-overview.svg" alt="DAK boot foundation, policy contracts and separate MORA host desktop" width="100%"></p>

## What is available today

- **MORA desktop shell.** A local desktop environment with an application catalogue, browser workspaces and system panels. The catalogue distinguishes browser modules, MORA tools and external native applications; listing an app does not mean every underlying service is complete.
- **Native host application.** The optional Qt 6 Widgets target opens real top-level host-OS windows. It runs as a normal host application, not as a desktop launched by the DAK kernel.
- **x86-64 boot foundation.** The Stage 1 image validates the Limine firmware handoff and Boot Info v1, allocates an early 4 KiB physical frame, reports the boot marker and halts. BIOS and UEFI boot checks have passed in QEMU.
- **Reaper policy integration.** Reaper supplies reference policy contracts for system and application behavior. Reference-runtime success does not establish native kernel enforcement.
- **Native capability ledger.** DAK includes a C11 kernel/core capability-ledger implementation with its own tests and sanitizer workflow. Integration with active process, syscall, scheduler and device paths remains incomplete.
- **Federated workbenches.** Reaper, Pytyliki, OPlague and VentuSample are pinned as separate source projects with their own code, tests and license notices.

## Two separate experiences: MORA and the kernel

| Part | What it provides | Current boundary |
|---|---|---|
| MORA desktop | Local shell, app catalogue, browser workspaces and host-side application launch | User-space host integration; not a kernel compositor or isolated OS session |
| Browser reference preview | A way to inspect the shell in a browser | No native process bridge; native launch controls are unavailable |
| DAK Stage 1 kernel | Verified firmware handoff and early physical-frame allocation | Stops after the Stage 1 boot marker; no user session or general process model |

## Applications and shell command decks

The current product/application surfaces and their evidence boundaries are indexed in [apps/README.md](apps/README.md). Each app/shell folder has a three-region Folder Command Deck specification; these contracts distinguish native capabilities, browser previews, design-only concepts and host adapters that remain pending.

## Architecture

## Run MORA locally

From the DAK repository root, start the local host:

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

### Mora System Control Center — interface preview

<p align="center"><img src="assets/readme/screenshots/dak-mora-workbench.jpg" alt="DAK Mora System Control Center workbench preview; a visual interface concept, not kernel execution evidence" width="100%"></p>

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

The host binds to loopback and serves the MORA desktop with its local application-discovery and allowlisted launch interface. Native project launches depend on the corresponding repository and its documented entry point or built executable being present.

For a browser-only reference preview:

~~~sh
python -m http.server 8000
~~~

Open the local MORA page in your browser. This preview does not provide the native process bridge, so native launch controls remain unavailable.

## Build the native MORA host

## Neuro code improvement

DAK includes an optional host-side AI reviewer for committed source changes. It produces bounded findings and reviewable patch proposals; it does not execute model output, modify the kernel, commit, approve or merge changes. Build the native policy gate and configure an Chat Completions provider as described in [DAK Neuro Code Improvement v1](docs/NEURO_CODE_IMPROVEMENT_V1.md).

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --target dak_neuro_policy
python agent/neuro_improve.py --help
```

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

- [Architecture](docs/ARCHITECTURE.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Native platform notes](native/README.md)
- [Eight-repository ecosystem mesh](docs/ECOSYSTEM_MESH_V1.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

DAK's licensing status and third-party notices are described in [docs/LICENSING_STATUS.md](docs/LICENSING_STATUS.md). Do not assume that every bundled component has the same redistribution terms.

## Sovereign repository operations

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

## Governance: approvals, amounts and language choice

See [the approval, amounts and language policy](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md) and [its machine-readable profile](governance/approval-policy.v1.json). C, C++ and C# are accepted by module ownership and target constraints; no blanket migration is required. Non-zero spending remains blocked until currency, budget and approval bands are configured. Policy files do not replace verified GitHub Rulesets or CI enforcement.

## Connection FG

[Connection FG Framework v1](docs/CONNECTION_FG_FRAMEWORK_V1.md) adds a pure typed-port connection planner with version, capability and payload validation. It complements `federation/integration-graph.v1.json`; it does not execute services or grant kernel capabilities.
