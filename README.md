# DAK — Reaper-First Operating-System Architecture

**A machine authority built layer by layer. Every boundary explicit. Every capability earned by evidence.**

DAK is an experimental x86-64 operating-system project. It separates four responsibilities that must not be confused: a native boot/kernel foundation, Reaper policy contracts, host-native applications and a reproducible ecosystem payload. The current image demonstrates a verified Stage 1 boot path—not a complete desktop operating system.

[Architecture](docs/ARCHITECTURE.md) · [Kernel architecture](docs/DAK_KERNEL_ARCHITECTURE_V2.md) · [Implementation status](docs/IMPLEMENTATION_STATUS.md) · [Bootable image](docs/BOOTABLE_IMAGE.md) · [Native roadmap](docs/IMPLEMENTATION_ROADMAP.md) · [Documentation index](docs/README.md)

![DAK architecture overview](assets/readme/dak-overview.svg)

## System at a glance

- **Kernel foundation:** Limine-based x86-64 Stage 1 validates the firmware handoff and Boot Info v1, initializes the early physical-frame path, allocates and clears a 4 KiB frame, emits `DAK_BOOT_OK stage=1`, then halts.
- **Native capability ledger:** a C11 implementation provides generation-bound resource grants, attenuating delegation, escrowed quotas, replay-safe reservations, subtree revocation and epoch invalidation. This is a delivered subsystem, not evidence that process/syscall or device enforcement is complete.
- **Reaper policy:** deterministic reference contracts describe startup, memory, scheduling, bounded IPC, capabilities, service lifecycle and additional core subsystem policy. Reference-policy success is not native kernel enforcement.
- **Mora desktop:** a Qt 6 Widgets host-native application creates windows managed by the host operating system. It is not a kernel compositor, kernel-owned desktop or session launched by the current Stage 1 kernel.
- **Host hardware adapters:** optional native host-side components cover Windows GPU telemetry, bounded device controls, gamepad input, WASAPI routing and selected ONNX inference providers. They execute in the host application, not in kernel mode.
- **Reference preview:** a local browser demonstration remains available for UI exploration. It is not a native compositor and does not execute external commands.

## Architecture and authority

| Layer | Owns | Current boundary |
|---|---|---|
| Boot and kernel | Firmware handoff, Boot Info validation, early physical-frame allocation and low-level machine state | Stage 1 only; kernel halts before user mode |
| Reaper policy | Typed contracts, deterministic decisions and conformance cases | Reference runtime; no implicit privileged effects |
| Native host services | Host-OS integration, app windows and optional device adapters | Runs as a host application, outside the kernel |
| Ecosystem payload | Pinned peer sources, documentation, schemas, notices and host tools | Source-and-tools distribution, not kernel executables |

The kernel is the intended authority for hardware-visible system state. A policy decision is not an authorization by itself; admission, resource reservation, native effect execution and completion evidence must remain separate.

## Build and verify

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

Build the ecosystem preview image:

```sh
bash boot/build-release-iso.sh --work-dir build/release --output dist/DAK-Release-x86_64.iso
```

Each script exposes its exact arguments through `--help`; see [boot tooling](boot/README.md) and [bootable-image evidence](docs/BOOTABLE_IMAGE.md). Building an ISO is not proof of successful boot: the corresponding QEMU gate must pass.

## What is not complete

The current Stage 1 kernel does not start processes, a service supervisor, filesystem, user mode, driver runtime or Mora session. The following remain pending or unqualified: reusable virtual-memory/address-space management, process model, syscall ABI, kernel-enforced capability checks, scheduler and timer/IRQ paths, device/driver isolation, storage, network, graphics/audio stack, installer and a kernel-owned desktop session.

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

**Build the foundation before the spectacle. Keep policy separate from enforcement. Keep the host desktop distinct from the kernel.**
