# DAK

**A new operating system, built from first principles—and one verifiable layer at a time.**

[Open Mora](mora/index.html) · [Release edition](docs/RELEASE_EDITION.md) · [Architecture](docs/ARCHITECTURE.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md)

<p align="center">
  <a href="mora/index.html">Open Mora</a> ·
  <a href="docs/RELEASE_EDITION.md">Release edition</a> ·
  <a href="docs/ARCHITECTURE.md">Architecture</a> ·
  <a href="docs/IMPLEMENTATION_STATUS.md">Implementation status</a> ·
  <a href="docs/IMPLEMENTATION_ROADMAP.md">Roadmap</a> ·
  <a href="docs/CORE_MVP_V1.md">Core subsystem MVP</a> ·
  <a href="docs/REAPER_VHS_GPU_PROTOCOL_V1.md">Reaper-VHS GPU protocol</a>
</p>

- **Mora desktop shell:** responsive browser workspace, app launcher, interactive windows, dock, local preferences, reduced-motion mode, local app data and scoped offline cache.
- **Reaper:** native C17 command-line compiler/toolchain foundation and its reference runtime/tooling.
- **Pytyliki:** native C11 compute, profiling, diagnostics and host-inspection tools.
- **OPlague:** read-only user-space device/driver evidence and compatibility workbench.
- **VentuSample:** native C++20 audio/DSP workbench with optional Qt 6 desktop.
- **DuckOS kernel foundation:** x86_64 firmware boot through Limine, Boot Info v1 validation and an early monotonic physical-frame allocator.

The four project sources are pinned by exact Git commits, retain their individual licenses and are included under projects/. The release pipeline builds/tests their host tools and packages those results with the full source and Mora assets. Host binaries are not kernel binaries. The Mora workbench panels provide documentation and build/test guidance; browser code does not execute external commands.

## Run the desktop shell

For a quick preview in a browser, open mora/index.html. For offline install/cache support and to view the bundled project documentation, use the local static server.

Linux:

    ./scripts/run-mora.sh

Windows PowerShell:

    .\scripts\run-mora.ps1

| Area | Present today | Boundary |
|---|---|---|
| **Mora desktop shell** | Responsive local browser workspace, launcher, interactive windows, dock, local preferences, reduced-motion mode, local app data and scoped offline cache | Runs on the host browser; not a native kernel compositor |
| **Reaper policy layer** | Startup, memory-range, scheduling, bounded IPC, capabilities, service-restart and other deterministic reference contracts | Reference-runtime policy; not yet a privileged native kernel runtime |
| **Core subsystem MVP** | 40 additional Reaper contracts for process, VM, VFS, network, graphics, audio, MAC, architecture/device, init and accessibility policy; tree-walk and VM contract suite | Policy validation only; no implicit process creation, page mapping, filesystem driver, network stack or hardware enforcement |
| **Reaper-VHS GPU protocol** | Reaper GPU-memory tier accounting, lossless VHS Codec v1, security-domain dedup/COW, HyperSwap, telemetry bridge and OEM-bounded thermal policy | Reaper reference-runtime contracts plus OPlague read-only NVIDIA snapshot; no native GPU driver, physical VRAM virtualization or clock/voltage writes |
| **x86_64 boot foundation** | Limine handoff, Boot Info v1 validation, early monotonic physical-frame allocation and serial boot marker | Stage 1 only; no process or service session |
| **Ecosystem payload** | Pinned source, documentation, schemas, licenses, Mora assets and tested host tools | Host tools are not DuckOS kernel executables |
| **Release pipeline** | Source-pin validation, project builds/tests, SHA-256 inventory, hybrid BIOS/UEFI ISO and QEMU boot checks | Preview source-and-tools distribution, not a complete installable OS |

Run the shell contract suite with Node.js 18+:

    npm test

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
cmake -S . -B build/dak-native -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_DESKTOP=ON
cmake --build build/dak-native --target dak_desktop_native --parallel
ctest --test-dir build/dak-native --output-on-failure
~~~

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

**Can it run user applications or drivers?** Not in the current kernel stage. Process, syscall, filesystem and driver services remain open work.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md). Architecture changes require an ADR when they alter ownership, public contracts or system invariants. Report security issues through [SECURITY.md](SECURITY.md). Build inputs and host requirements are listed in [DEPENDENCIES.md](DEPENDENCIES.md).

**License status:** a root project license has not yet been selected. Do not assume the repository is cleared for external redistribution. See [licensing details](docs/LICENSING_STATUS.md).
