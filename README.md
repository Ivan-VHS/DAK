# DAK — experimental x86_64 operating-system foundation and MORA shell

DAK is an experimental x86_64 operating-system project that combines an early Limine-based kernel boot path, native system contracts, a host-native MORA desktop and a touch-first mobile web shell. The kernel, host desktop and browser/PWA interfaces are separate execution surfaces; building a shell does not demonstrate kernel or device-service support.

## Project surfaces

| Surface | Current purpose | Implementation boundary |
|---|---|---|
| x86_64 boot path | Limine BIOS/UEFI Stage 1, owned GDT/TSS/IST and IDT, physical frames, owned CR3/page tables, NX/CR0.WP, bounded buddy pool and linked BSP scheduler core | Experimental Stage 1; timer/preemption, ring 3, process isolation, syscalls, filesystem and general drivers remain unavailable |
| Native contracts | Boot metadata, memory invariants, descriptor tables, frame/buddy allocators, scheduler/context tests, capability ledger and event journal | Host tests and linked primitives are not a complete kernel service |
| MORA host desktop | Native Qt 6 desktop/workbench | Runs under the host OS, not as the DAK kernel compositor |
| Browser desktop | Local web shell and application panels | Does not boot the kernel or execute privileged operations |
| Mobile shell | Touch-first PWA under mobile-dak/ | Browser/PWA foundation, not a native mobile OS or Android ROM |
| Virtualization Lab | MORA host app using QEMU System and Android Emulator | Separate host runtimes; external QEMU/Android SDK installation; VM tests are not kernel services |
| Reaper policy | Versioned reference contracts for system policy | Reference-runtime contracts are not native kernel enforcement |

## Desktop and mobile previews

The images below are Chromium captures of the actual checked-in browser interfaces. They show host/browser UI only; they are not screenshots of a running DAK kernel.

## Run the browser desktop shell

## Virtualization Lab

The native MORA desktop includes a host-side Virtualization Lab for QEMU x86-64/ARM64 guests and Android Emulator AVDs. It configures virtual CPU, RAM, VirtIO devices, QCOW2 disks, optional NAT networking and test-mode snapshots. QEMU and Android SDK/Emulator are installed separately on the host.

See [Virtualization Lab v1](docs/VIRTUALIZATION_LAB_V1.md) for prerequisites, commands, test-mode semantics and the current DAK boot boundary. The VM manager does not turn the current early-boot kernel into a complete OS or make the Android companion shell into a bootable mobile OS.

## Run the browser desktop

From the repository root:

```sh
python -m http.server 4173 --bind 127.0.0.1
```

Open [http://127.0.0.1:4173/desktop/](http://127.0.0.1:4173/desktop/). Stop the server with `Ctrl+C`.

The shell includes the application catalogue, panels, local appearance and motion settings, and a command palette. The «Вечерний курьер» newsroom reads from the local DAK Newsroom API; it does not call publisher domains directly from the browser.

### Optional local newsroom service

In a second terminal, from the repository root:

```sh
PYTHONPATH=native/services python -m duckos_services news serve
```

The service binds to `127.0.0.1:8765`, reads public RSS/Atom feeds and keeps a local cache. The browser shell can be opened without this service; it must not substitute invented headlines for unavailable feed data.

## Install the mobile PWA shell

Serve the repository root:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/` on a phone or desktop browser. HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install the shell.

The PWA provides touch-sized navigation, app search, local appearance preferences, reduced motion, a web app manifest and an offline static-asset cache. Its cards do not execute host processes, and it does not collect private user data or telemetry.

## Approval Workflow v1

DAK includes a Reaper-owned user-space approval policy with a shared C11 fixed-point money ABI and scoped C++17 / .NET 8 consumers. Monetary values use integer minor units, explicit scale and currency; the C# and C++ adapters call the same native implementation instead of duplicating calculations.

See [DAK Approval Workflow Polyglot v1](docs/APPROVAL_WORKFLOW_POLYGLOT_V1.md) for architecture, JSON contracts, security boundaries, build instructions and the current integration limits.

## Build and test

### JavaScript shell tests

**Requirements:** Node.js 18 or newer.

```sh
npm test
```

### Native kernel and service tests

**Requirements:** Clang and LLD (`clang` and `ld.lld`), Python 3 and Make.

```sh
make -C native kernel initramfs test
```

The kernel target builds the experimental freestanding x86_64 image. The initramfs target creates a deterministic newc CPIO archive. The test target runs the native security-foundation checks and Python tests.

### Host-native Qt desktop

**Requirements:** CMake 3.21 or newer, a C++20 compiler and Qt 6.4 or newer with Core, Gui, Widgets and Concurrent.

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
```

## Boot and kernel status

The Stage 1 path validates firmware handoff, installs owned CPU tables and exception gates, takes over page tables, checks W^X permissions, runs the bounded buddy-pool self-test and initializes the BSP scheduler core. It still halts before user mode: no timer preemption, SMP task execution, ring-3 processes, syscall services, native filesystem or general driver stack is shipped.

Process management, a complete scheduler, syscall execution, virtual memory and page-table lifecycle, VFS and filesystem drivers, device enumeration, native networking, full driver loading and a complete graphics stack are not implied by the host shell or the early boot image. Consult the implementation status before treating any subsystem as available.

## Repository map

| Path | Responsibility |
|---|---|
| `kernel/` | Early kernel implementation and build |
| `foundation/` | Boot information, low-level descriptors and shared contracts |
| `native/` | Native kernel, initramfs, compositor and platform utilities |
| `desktop/` | Browser reference desktop and newsroom |
| `desktop-native/` | Qt host-native desktop |
| `mobile-dak/` | Mobile PWA and native integration scaffolding |
| `projects/` | Integrated peer project sources |
| `docs/` | Architecture, implementation status, policy and release documentation |

## Documentation

- [Documentation index](docs/README.md) — system, kernel, service and integration catalog.
- [DAK Component Fabric v1](docs/DAK_COMPONENT_FABRIC_V1.md) — unified component registry, dependency graph validation and safe integration plans.
- [Documentation control](docs/DOCUMENTATION_CONTROL.md) — publication, evidence and naming rules.
- [Compression and integrity standard](docs/DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation maintenance.
- [Architecture](docs/ARCHITECTURE.md)
- [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md)
- [Implementation status](docs/IMPLEMENTATION_STATUS.md)
- [Implementation roadmap](docs/IMPLEMENTATION_ROADMAP.md)
- [Native platform notes](native/README.md)
- [MORA desktop](docs/DAK_DESKTOP.md)
- [Mobile shell](mobile-dak/README.md)
- [Native platform notes](native/README.md)
- [Virtualization Lab v1](docs/VIRTUALIZATION_LAB_V1.md)
- [Contributing](CONTRIBUTING.md)
- [Security](SECURITY.md)

## Contributing and license

## Reaper OS component surface

- [Complete OS component inventory](docs/DAK_OS_COMPONENT_INVENTORY_V1.md) — stable IDs and ownership boundaries for all 1,853 source entries.
- [Reaper/kernel integration](docs/DAK_REAPER_OS_COMPONENT_INTEGRATION_V1.md) — capability admission, service lifecycle and native implementation gates.
- [Kernel authority policy](policy/specs/kernel/os_component_authority.rpr)
- [Policy conformance tests](policy/tests/os_component_authority_tests.rpr)

The inventory is not an implementation claim: privileged effects still require native DAK providers, while the desktop, applications and UI controls remain user-space.

## Shared visual system

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.
