# DAK — System Core

**DAK** is an experimental x86_64 operating system. **Mora** is its single desktop shell and session centre. Kernel, native contracts, user-space services and host interfaces are separate execution layers; a browser or host desktop preview is never proof of a native kernel session.

The operating system is named **DAK**. This repository's historical GitHub slug is `DAK`; that slug is not the product name and must not appear as the OS brand in user-facing UI, documentation or package metadata.

**DAK is an experimental x86_64 operating-system foundation**, with a strict distinction between bootable kernel capabilities and host-side development surfaces.

**Mora** is the principal DAK desktop shell and user-session centre. It owns the home screen, application catalogue, search, window/session presentation, settings and system overview. Native launch is enabled only for applications with a validated manifest, compatible runtime and explicit capability policy. The browser preview links to project repositories; it does not claim to launch their native binaries.

DAK is organized as **Nest**, a capability-first system in which every privileged operation has an explicit owner, authority and audit boundary.

`DAKBoot → DAKKernel → Platform Services → Native Session → Mora`

- **Boot/platform:** boot handoff, architecture setup, hardware discovery and early memory ownership.
- **Kernel:** CPU state, memory, interrupts, scheduling, processes, VFS, syscall dispatch and enforcement.
- **Native contracts:** DABI64, runtime, device, service and capability interfaces.
- **Services:** IPC, files, settings, network, packages, notifications and system lifecycle.
- **Mora:** home, catalogue, search, window/session presentation, settings and system overview.
- **Applications:** focused system apps, diagnostics and separately owned project workbenches.
- **DAKBridge:** a bounded compatibility/launch boundary for explicitly supported foreign applications and games.

| Component | Responsibility |
|---|---|
| **DAKBoot** | Boot protocol handoff, validated boot information and early memory setup. |
| **DAKKernel** | CPU setup, memory, interrupts, scheduler, process model, syscall dispatch and kernel invariants. |
| **DABI64** | Stable 64-bit native application and system-call ABI. |
| **Capability Ledger** | Explicit authority grants and revocations; a handle never implies global privilege. |
| **Device Fabric** | Bus/device discovery and driver-binding contracts. |
| **Service Yard** | User-space service lifecycle and IPC. |
| **Mora** | The canonical DAK desktop shell and user session. |
| **DAKBridge** | Compatibility and launch boundary for supported foreign applications and games. |

DAKBoot validates handoff data and establishes early boot state. DAKKernel owns privileged mechanisms. DABI64 defines the stable 64-bit application/syscall boundary. The Capability Ledger grants and revokes explicit authority. Device Fabric owns device discovery and driver-binding contracts. Service Yard owns user-space service lifecycle and IPC. Mora presents only capabilities that are actually implemented. Workbenches are discovered through versioned manifests; they are not imported as private source.

A host-side Qt shell, browser mockup or PWA is a development surface, not proof that DAK's own kernel can run a full desktop session. Documentation and release names must label these surfaces precisely. Mora becomes a native DAK session only when the kernel, graphics stack, input routing, process model and service contracts actually support it.

Kernel code owns privileged policy and mechanisms. User-space services own orchestration and presentation. Reaper owns source-language and compiler semantics; DAK owns its ABI and target runtime. Pytyliki supplies optional hardware evidence for development and diagnostics, not a privileged dependency. OPlague owns supported host driver lifecycle operations, not DAK's kernel driver policy.

Mora Pulse is the bounded C11 aggregation contract behind the System Monitor: resource providers publish normalized samples, Service Yard adapters publish service heartbeats, and Mora consumes one freshness-aware snapshot. The aggregation core does not collect host/kernel metrics itself; providers and capability-checked IPC remain explicit integration work.

## Authority and repository boundaries

Kernel code enforces privilege; services orchestrate; applications request capabilities. Every privileged request validates caller, capability, parameters and resource bounds. Cross-repository exchange uses versioned schemas and IPC, never private source imports. **Reaper** owns language/compiler semantics; **Pytyliki** supplies optional hardware evidence; **OPlague** owns supported host device/driver lifecycle; **VentuSample** owns audio/DSP. DAK owns the OS, kernel policy and integration boundary.

## Language implementation map

The versioned language ownership, current maturity and promotion gates for all 19 platform layers are recorded in [DAK language stack v1](docs/DUCK_LANGUAGE_STACK_V1.md). The native catalogue is exposed through `include/dak/platform/language_stack.h` and validated by the `duck-language-stack-contracts` CTest target. A language assignment is not proof of a complete compiler backend, driver or hardware-qualified subsystem.

1. Establish one reproducible QEMU boot path and record its exact toolchain and boot artifacts.
2. Verify DAKBoot handoff and early memory ownership.
3. Define the smallest DABI64 syscall and user-entry contract that is genuinely implemented.
4. Bring up one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that exist; visibly label host-only panels.
6. Keep tests split into host unit tests, ABI conformance tests and QEMU boot/runtime tests.

DAK is the host and application platform for the current Ivan-VHS portfolio. The eleven external repositories are pinned in `federation/repositories.v5.json` and are exported as ordinary source snapshots under `source-portfolio/<RepositoryName>/`. Their source history and licenses remain attributed to their upstream repositories; these files are not copied into the kernel.

- Product name is always DAK.
- No privileged action without an explicit capability check.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host preview is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.


## Ivan-VHS portfolio architecture

This repository follows the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md). Its local layer and ownership map is recorded in [docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md](docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md), with the machine-readable profile at [.vhs/repository-architecture.v1.json](.vhs/repository-architecture.v1.json). These are architecture and path maps, not claims that every planned capability is already implemented.
