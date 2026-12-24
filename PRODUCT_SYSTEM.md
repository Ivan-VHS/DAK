> **Unified experience:** [IVHS Unified Experience 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_UNIFIED_EXPERIENCE_2027.md)
# Product System

## Product identity and main application

**Duck** is the operating-system project. **Mora** is its single desktop shell and session centre: home, application catalogue, search, launch surfaces, window/session presentation, notifications, settings and system status. Mora is a user-space application; it is not the kernel or proof of a complete native session.

## Complete system stack

```text
Mora — desktop shell and application centre
  ├─ First-party system applications
  ├─ Small utilities and diagnostics
  └─ Project workbenches via versioned manifests
User-space services — files, settings, network, package, notifications, IPC
Application frameworks — UI components, lifecycle, localization, capability SDK
DAK native contracts — ABI, runtime, device and service interfaces
DAK kernel — memory, interrupts, scheduler, processes, VFS, security, drivers
Boot and platform — boot protocol, architecture bring-up and hardware
```

## Application families

System applications own focused workflows for files, settings, devices, network, package management, monitoring, security, backup and recovery. Small utilities expose log inspection, process viewing, storage analysis, terminal access and diagnostics. Workbenches stay in their own repositories; Mora discovers them through validated manifests and never imports their private implementation.

## Visual system

Use the canonical Duck black / white / yellow design tokens. Mora owns window chrome, navigation, dialogs, menus, icons, spacing, keyboard behavior and application lifecycle presentation. Every screen defines loading, empty, failure, permission-denied, offline and recovery states. Support high contrast, keyboard focus, high-DPI scaling, localization and reduced motion.

## Security and contracts

Kernel code owns privileged mechanisms; user-space services own orchestration and presentation. Every privileged request validates caller identity, capability, parameters and resource bounds. Cross-repository integration uses versioned schemas and IPC, not direct private imports. Reaper owns language/compiler semantics; Pytyliki provides optional hardware evidence; OPlague owns supported host driver lifecycle; VentuSample owns all audio/DSP.

## Readiness gates

A feature is complete only when contract, implementation, tests, documentation and release packaging agree. Distinguish `specified`, `implemented`, `tested`, `integrated` and `release-verified`. A host mockup or catalogue entry is not a kernel feature. The operating system is not 100% complete until every required kernel, service, native desktop, recovery, security and hardware acceptance test passes on its declared target.

## Universal application access

Every application discovered or shipped through Mora is a **read/write application**. Each first-party system app and each integrated workbench MUST provide a real write workflow for its own scoped state: settings, user workspaces, records, queues, reports, backups, annotations or generated artifacts. Mora and the host services expose scoped storage and workspace capabilities; no app is globally read-only. Hardware, driver, package, firmware, network and other privileged effects remain separate brokered capabilities. If a system app lacks its write backend, that specific capability is partial/missing and the app is not release-complete.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.