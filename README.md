# DAK

**A new operating system, built from first principles—and one verifiable layer at a time.**

## Reaper application suite

DuckOS integrates the Reaper language workbench as a user-space tool and exposes its 15 first-party JSON applications through the native workbench and CLI. The OS does not embed a second interpreter or grant device/kernel privileges to these services.

```sh
duckos reaper status
duckos reaper apps list
duckos reaper apps describe telemetry_guard
duckos reaper apps run telemetry_guard --input ./telemetry.json
```

See [Reaper integration](docs/REAPER_INTEGRATION.md) for capability detection, input/output limits and trust boundaries.
## Product direction

The work brings together an x86_64 boot foundation, Reaper-based reference policy contracts and a native desktop application. Its defining idea is engineering transparency: each layer has a clear responsibility, every boundary is explicit, and a prototype is never presented as a finished subsystem.

## Federated source workspace

DuckOS keeps the four specialist Ivan-VHS projects as independent, commit-pinned Git submodules under `projects/`: [Pytyliki](https://github.com/Ivan-VHS/Pytyliki), [Reaper](https://github.com/Ivan-VHS/Reaper), [OPlague](https://github.com/Ivan-VHS/OPlague) and [VentuSample](https://github.com/Ivan-VHS/VentuSample). The checked-in registry records their source pins, licenses, roles and integration boundaries.

Clone the complete source workspace with `git clone --recurse-submodules https://github.com/Ivan-VHS/DuckOS.git`. For an existing checkout, run `python tools/federate_repositories.py sync`; it initializes only the commits pinned by DuckOS and refuses to overwrite local submodule changes. Imported projects are source checkouts, not automatically built, launched, loaded as drivers or claimed as boot-ready OS services. Reaper is the explicit exception for user-approved source checking and Studio launch through the [native Reaper workbench](docs/REAPER_INTEGRATION.md); this does not grant kernel or device privileges. See [Repository federation](docs/REPOSITORY_FEDERATION.md).
## Mora desktop

[Boot guide](docs/BOOTABLE_IMAGE.md) · [Desktop backend](docs/DAK_SHELL_BACKEND.md) · [Kernel status](docs/IMPLEMENTATION_STATUS.md) · [Architecture](docs/README.md) · [32 software types](docs/DAK_SOFTWARE_TAXONOMY_V1.md) · [Dependencies](DEPENDENCIES.md) · [Security](SECURITY.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Policy status](policy/POLICY_STATUS.md) · [Repository zoning](docs/REPOSITORY_ZONING.md)

## One architecture. Clearly separated realities.

## Engineering system

See [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [architecture decisions](docs/adr/README.md), [mathematical invariant map](math/README.md) and the [architectural restructuring program](docs/ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) for ownership, source-of-truth and evidence rules.

## Native Reaper workbench

Reaper is integrated into the native **Duck Desktop** maintenance workspace as DuckOS's systems-language workbench. The independently versioned, commit-pinned `projects/reaper` checkout supplies its Python reference runtime, CLI/REPL, Studio, static type checker, LSP/DAP and experimental scalar C17 AOT path. DuckOS owns the host adapter and explicit user-space process boundary; it does not embed Reaper's interpreter into the OS process.

Initialize the specialist checkout and inspect the integration:

```sh
git submodule update --init projects/reaper
duckos reaper status
duckos reaper studio
duckos reaper check projects/reaper/examples/flow.rpr
duckos reaper typecheck projects/reaper/examples/flow.rpr
duckos reaper modules projects/reaper/examples/flow.rpr
duckos reaper toolchain
```

The same controls are available in the **Reaper** tab of the native Duck Desktop window (`duckos desktop gui`), including the Jora request-to-project builder. The browser-based Mora shell only exports the request and does not launch host processes; native generation is handled by Duck Desktop and the DuckOS CLI. See [Native Reaper integration](docs/REAPER_INTEGRATION.md).


## Jora application store and factory

Jora is the platform and application store, not the name of generated applications. Each application receives its own independent product name, without the word Jora. Select an app name, capability packs, locales, naming style and graph topology; the composer generates reproducible graph alternatives before exporting a versioned request. The Reaper generator resolves dependencies and creates a statically checked user-space project scaffold.

Example: Text Editor + Audio Editor + Translator = Jora.

The first integrated feature packs are specification-only; they do not yet provide a working text editor, audio engine or translation service. Reaper is the only code-generation target currently implemented. Java, Kotlin, Python, TypeScript, Rust and C are labelled as pending adapters when selected. The generated scaffold is not installable, and Mora browser code never starts a host process.

The naming engine provides compact, balanced, descriptive and formula-style candidates for independent application identities. Its graph engine offers layered, pipeline, hub-and-spoke, plugin-mesh, event-driven and hybrid structures, with 1–6 reproducible variants ranked for balance, low latency, modularity, extensibility or minimal complexity. Hard dependencies stay acyclic; event feedback is asynchronous and bus-mediated. Each generated project contains `jora.graphs.json` with typed nodes, edges, signatures and compatibility metrics.

After exporting the request JSON, run the native command from the DuckOS environment:

    duckos jora build ./jora-request.json ./Jora

Use an explicit specialist checkout when needed:

    duckos jora --root ./projects/reaper build ./jora-request.json ./Jora

See [Jora store integration](docs/JORA_STORE_INTEGRATION.md) and [Reaper application factory](https://github.com/Ivan-VHS/Reaper/blob/main/docs/JORA_APPLICATION_FACTORY.md).

## Visual system and offline support

- **Boots a verified kernel stage.** The x86-64 Stage 1 path validates the Limine handoff and Boot Info v1, installs exception IDT entries for vectors 0–31 and allocates early 4 KiB physical frames.
- **Records bounded system evidence.** The C11 event journal assigns monotonic sequence numbers to validated boot/kernel/host events in caller-owned memory; event producers are not connected yet.
- **Tests the boot path.** The declared BIOS and UEFI configurations are exercised in QEMU.
- **Defines system policy.** Reaper-based contracts describe planned subsystem behavior; native kernel enforcement remains separate work.
- **Provides a host-side desktop surface.** The Qt 6 Widgets desktop is a native application running on the current operating system—not a session launched by the Stage 1 kernel.
- **Provides reusable native shell services.** The C++17 host backend adds bounded local file search, host/process inspection, confirmed snapshots and rollback, PE inspection, explicitly confirmed executable launch, local notifications and privacy preferences. These run in the host desktop process, not in the kernel.
- **Keeps a visual reference separate.** The browser demo illustrates interface concepts; it is not a kernel compositor or live hardware telemetry.

**Requirements:** CMake, a C++ toolchain, Qt 6 Widgets and the dependencies described in the build documentation.

| Available now | Not provided by the current kernel stage |
|---|---|
| x86-64 Stage 1 boot and Boot Info validation | Process isolation and user processes |
| Exception IDT entries for vectors 0–31 | Scheduler and syscall ABI |
| Bootstrap allocation of 4 KiB physical frames | Complete page-table and memory-management services |
| QEMU BIOS/UEFI boot checks | Filesystem, driver loading and networking |
| Host-native Qt desktop and reference policy contracts | Kernel-owned desktop session and production-ready OS |

**DAK is not yet a daily-driver operating system.** The host desktop, browser preview and policy specifications must not be confused with kernel capabilities. See [the implementation ledger](docs/IMPLEMENTATION_STATUS.md) for the current evidence and open work.

## Build and verify Stage 1

On Linux x86-64, install CMake 3.21+, a C11 toolchain, Make, binutils, curl, tar, xorriso and sha256sum. The preset keeps Qt desktop dependencies out of the kernel build.

```sh
cmake --preset dak-stage1
cmake --build --preset dak-stage1-host --parallel 2
ctest --preset dak-stage1-tests
cmake --build --preset dak-stage1-iso --parallel 2
```

For BIOS and UEFI boot verification (install QEMU and OVMF first):

```sh
boot/test-qemu.sh \
  --iso build/dak-stage1/DAK-Stage1-x86_64.iso \
  --ovmf-code /path/to/OVMF_CODE.fd \
  --ovmf-vars /path/to/OVMF_VARS.fd
```

The QEMU runner checks the BIOS and OVMF UEFI serial markers. Without the OVMF arguments it runs BIOS only. See [the boot guide](docs/BOOTABLE_IMAGE.md) for firmware package paths and test limits. Policy maturity is tracked in [the policy status ledger](policy/POLICY_STATUS.md).

## Build the host desktop

Requirements: CMake and a C++ toolchain. Qt 6 Widgets is optional; when unavailable, CMake reports the missing component and does not register `dak_desktop_native`.

```sh
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

The desktop target is optional and is skipped when Qt 6 Widgets is unavailable.

## Explore DAK

DAK keeps four concerns distinct: boot and kernel execution, host-side applications, versioned policy contracts and reproducible source/build inputs. The [system documentation](docs/README.md), [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [architecture decisions](docs/adr/README.md), [mathematical invariant map](math/README.md) and [federation map](federation/repositories.v1.json) describe ownership, interfaces and evidence.

The [browser reference preview](desktop/demo/index.html) can be launched locally. It illustrates interface concepts; it is not a kernel compositor.

## The DAK principle

Build the foundation before the spectacle. Keep policy separate from enforcement. Keep the host desktop distinct from the kernel. Make each capability earn its place through an explicit contract and a reproducible check.

**Can it run user applications or drivers?** Not in the current kernel stage. Process, syscall, filesystem and driver services remain open work.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md). Architecture changes require an ADR when they alter ownership, public contracts or system invariants. Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

**License status:** a root project license has not yet been selected. Do not assume the repository is cleared for external redistribution. See [licensing details](docs/LICENSING_STATUS.md).
