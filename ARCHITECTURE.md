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

## 128-Level Logical Address Fabric and Runtime VM

DAK's logical address namespace is a path-compressed radix-512 tree with 128 nine-bit components plus a 12-bit page offset (1,164 bits total). It is a structured logical key, not a pointer or an integer that can be cast to `uintptr_t`. The C11 resolver is in `foundation/dak_address_fabric.*`; branches occur only where full 128-component keys diverge, so a single mapping uses one leaf metadata node.

The active x86-64 address-space manager is `kernel/arch/x86_64/address_space.*`. It binds each logical key to a 4 KiB physical frame and a normal 64-bit CPU virtual address in a per-process mapping window beginning at 64 TiB. The default window is bounded to 4,096 pages (16 MiB). Map zeroes the frame, installs a PTE in that process's private page-table root, then commits the logical binding. Resolve cross-checks the logical record against the hardware PTE before returning the linear address.

Each process owns a distinct four-level PML4 root. Supervisor-only kernel PML4 subtrees are borrowed from the kernel root; process operations cannot mutate or free them. The kernel remains their owner and may update shared supervisor mappings. User PML4 slot 128 is reserved for the private mapping window and must be empty in the kernel template. The same logical key in different process roots may use the same CPU virtual slot but resolves to a different physical frame. W+X is denied; when NX is unavailable, writable user mappings are denied rather than silently becoming executable.

The x86-64 hardware backend still walks four levels and 48-bit canonical addresses. It detects and rejects active LA57 rather than pretending the logical 128 levels are hardware page levels. CR3 activation switches roots; the current activation tracker is single-CPU and serialized. SMP per-CPU root tracking, TLB shootdown, scheduler context-switch wiring and user CPL3 launch are follow-on work. DABI64 pointer layout remains unchanged.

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
