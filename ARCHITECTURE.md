# DAK — Operating System Architecture

## Product identity

**DAK** is an experimental x86_64 operating-system foundation. Its bootable kernel, native contracts, host-side desktop, browser reference shell and mobile PWA are distinct execution surfaces. A host application or browser preview is never evidence that the kernel already supports a native interactive session.

## Primary application

**Mora** is the principal DAK desktop shell and user-session centre. It owns the home screen, application catalogue, search, window/session presentation, settings and system overview. Native launch is enabled only for applications with a validated manifest, compatible runtime and explicit capability policy. The browser preview links to project repositories; it does not claim to launch their native binaries.

## Canonical architecture

```text
Mora — desktop shell and user-session centre
  ├─ First-party system applications
  ├─ Small utilities and diagnostic clients
  └─ Project workbenches through versioned manifests
User-space services — session, IPC, files, settings, notifications and packages
Application frameworks — UI components, lifecycle, localization and capability SDK
DAK native contracts — ABI, runtime, device and service interfaces
DAK kernel — memory, interrupts, scheduling, processes, VFS and authority enforcement
DAK boot and platform — boot protocol, architecture setup and hardware discovery
```

## 128-Level Logical Address Fabric

DAK's software address namespace uses a 128-level radix-512 hierarchy. Each logical key contains 128 nine-bit components (1,152 path bits) and a 12-bit offset within a 4 KiB page, for a 1,164-bit logical descriptor. This descriptor is a structured key, not a machine pointer.

The native C11 contract is implemented by `foundation/dak_address_fabric.*`. Its sparse tree supports bounded node allocation, physical-frame mapping, offset-preserving translation, permission changes, branch pruning and transactional rollback on allocation failure. Reaper declares the canonical depth, index width, fanout and offset contract in `kernel/address_fabric.rpr`.

The logical depth is intentionally independent of hardware page-walk depth. x86-64 processors use four-level paging for 48-bit linear addresses or optional five-level paging (LA57) for 57-bit linear addresses. A platform adapter resolves a DAK logical key to a physical frame and then maps that frame through the native page tables supported and enabled by the processor. The existing four-level x86-64 helper and early PML4/PDPT/PD/PT boot walk remain hardware-specific; this change does not yet route the boot kernel's raw-pointer address space through the 1,164-bit descriptor. DABI64 pointer layout remains unchanged.

## Component responsibilities

| Component | Responsibility |
|---|---|
| **DAKBoot** | Boot protocol handoff, validated boot information and early memory setup. |
| **DAKKernel** | CPU setup, memory, interrupts, scheduler, process model, syscall dispatch and kernel invariants. |
| **DABI64** | Stable 64-bit native application and system-call ABI. |
| **Capability Ledger** | Explicit authority grants and revocations; a handle never implies global privilege. |
| **Device Fabric** | Bus/device discovery and driver-binding contracts. |
| **Service Yard** | User-space service lifecycle and IPC. |
| **Mora** | Canonical desktop shell and native-session experience, gated by implemented kernel capabilities. |
| **DAKBridge** | Compatibility and launch boundary for supported foreign applications and games. |

## Application families

Mora is the only desktop centre; it does not absorb domain logic from its applications. First-party system applications provide files, settings, device management, network, package management, monitoring, backup/recovery and security. Small utilities provide log inspection, process viewing, storage analysis, terminal access and diagnostics. Project workbenches stay in their own repositories and are discovered through versioned manifests.

## Visual system

Use the canonical `design-system/` assets and Ivan-VHS black / white / yellow design language. UI consumes semantic tokens for page, surface, raised surface, text, muted text, border, focus, accent, warning and selection. Mora owns shared navigation, window chrome, dialogs, menus, icons, spacing, keyboard behavior and app lifecycle presentation. Every screen defines loading, empty, error, permission-denied, unavailable, offline and recovery states.

## Security and ownership boundaries

Kernel code owns privileged mechanisms and enforcement. User-space services own orchestration and presentation. Applications request capabilities from services; no application receives ambient kernel authority. Every privileged request validates caller identity, capability, parameters and resource bounds. Cross-repository integration uses versioned schemas and process/IPC contracts, never private source imports.

Reaper owns language and compiler semantics. Pytyliki provides optional source-attributed hardware evidence. OPlague owns supported host device/driver lifecycle. VentuSample owns audio and DSP. DAK owns the OS, kernel, system policy and integration boundary.

## First vertical slice

1. Reproduce one QEMU boot path and record toolchain and boot artifacts.
2. Verify DAKBoot handoff and early memory ownership.
3. Define the smallest implemented DABI64 syscall and user-entry contract.
4. Start one user process and one user-space service through the same documented ABI.
5. Connect Mora only to capabilities that actually exist; label host-only panels.
6. Keep host unit tests, ABI conformance and QEMU boot/runtime tests separate.

## Invariants

- Product and user-facing OS name is **DAK**.
- No privileged action occurs without explicit capability enforcement.
- Interrupt and early-boot paths are bounded and allocation-safe.
- A host preview is never described as a kernel feature.
- Each ABI change has a versioned contract and conformance fixture.
- Release readiness requires implementation, tests, documentation and target-specific evidence.
