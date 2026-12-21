# DAK — Operating System Architecture

## Product identity

The operating system is named **DAK**. This repository's historical GitHub slug is `DAK`; that slug is not the product name and must not appear as the OS brand in user-facing UI, documentation or package metadata.

**DAK is an experimental x86_64 operating-system foundation**, with a strict distinction between bootable kernel capabilities and host-side development surfaces.

**Mora** is the principal DAK desktop shell and user-session centre. It owns the home screen, application catalogue, search, window/session presentation, settings and system overview. Native launch is enabled only for applications with a validated manifest, compatible runtime and explicit capability policy. The browser preview links to project repositories; it does not claim to launch their native binaries.

DAK is organized as **Nest**, a capability-first system in which every privileged operation has an explicit owner, authority and audit boundary.

`DAKBoot → DAKKernel → Platform Services → Native Session → Mora`

## Component responsibilities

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

## Application families

A host-side Qt shell, browser mockup or PWA is a development surface, not proof that DAK's own kernel can run a full desktop session. Documentation and release names must label these surfaces precisely. Mora becomes a native DAK session only when the kernel, graphics stack, input routing, process model and service contracts actually support it.

Kernel code owns privileged policy and mechanisms. User-space services own orchestration and presentation. Reaper owns source-language and compiler semantics; DAK owns its ABI and target runtime. Pytyliki supplies optional hardware evidence for development and diagnostics, not a privileged dependency. OPlague owns supported host driver lifecycle operations, not DAK's kernel driver policy.

Use the canonical `design-system/` assets and Ivan-VHS black / white / yellow design language. UI consumes semantic tokens for page, surface, raised surface, text, muted text, border, focus, accent, warning and selection. Mora owns shared navigation, window chrome, dialogs, menus, icons, spacing, keyboard behavior and app lifecycle presentation. Every screen defines loading, empty, error, permission-denied, unavailable, offline and recovery states.

## Security and ownership boundaries

Kernel code owns privileged mechanisms and enforcement. User-space services own orchestration and presentation. Applications request capabilities from services; no application receives ambient kernel authority. Every privileged request validates caller identity, capability, parameters and resource bounds. Cross-repository integration uses versioned schemas and process/IPC contracts, never private source imports.

Reaper owns language and compiler semantics. Pytyliki provides optional source-attributed hardware evidence. OPlague owns supported host device/driver lifecycle. VentuSample owns audio and DSP. DAK owns the OS, kernel, system policy and integration boundary.

## First vertical slice

1. Establish one reproducible QEMU boot path and record its exact toolchain and boot artifacts.
2. Verify DAKBoot handoff and early memory ownership.
3. Define the smallest DABI64 syscall and user-entry contract that is genuinely implemented.
4. Bring up one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that exist; visibly label host-only panels.
6. Keep tests split into host unit tests, ABI conformance tests and QEMU boot/runtime tests.

## Invariants

- Product name is always DAK.
- No privileged action without an explicit capability check.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host preview is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.


## Ivan-VHS portfolio architecture

This repository follows the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md). Its local layer and ownership map is recorded in [docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md](docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md), with the machine-readable profile at [.vhs/repository-architecture.v1.json](.vhs/repository-architecture.v1.json). These are architecture and path maps, not claims that every planned capability is already implemented.
