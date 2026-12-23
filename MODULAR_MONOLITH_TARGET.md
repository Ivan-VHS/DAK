# Duck OS (DAK repository) — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md`, boot/kernel contracts and Mora shell  
**Product boundary:** the Duck operating system, kernel, native ABI, services and desktop.

## Target shape

One coherent OS product and release graph, preserving strict execution boundaries:

```text
Boot / Platform
      |
Duck Kernel
      |
DABI64 + Native Contracts
      |
Service Runtime + IPC
      |
Mora Desktop Shell
      |
First-party Apps / Utilities / External Workbenches
```

This is a modular OS architecture, not a proposal to put user-space services, apps or workbenches inside the kernel.

## Module ownership

- **Boot Platform:** validated handoff, architecture setup and early memory ownership.
- **Kernel Core:** CPU state, memory, interrupts, scheduling, processes, VFS and syscalls.
- **DABI64:** stable application and syscall boundary.
- **Capability Ledger:** explicit authority grant/revoke and enforcement.
- **Device Fabric:** discovery, driver binding and device contracts.
- **Service Yard:** IPC, settings, files, network, packages and lifecycle.
- **Mora:** one desktop shell, window/session presentation and system overview.
- **App Runtime:** first-party apps and utilities using documented capabilities.
- **DuckBridge:** bounded compatibility and launch boundary for supported foreign applications.

## Monolithization rules

1. One authoritative build and release graph for Duck OS.
2. Kernel, ABI, services, shell and apps remain distinct layers with explicit contracts.
3. No duplicate syscall, capability or device model.
4. Mora is the only desktop/session centre; domain logic stays with its owning app.
5. Apps request capabilities; the kernel enforces them.
6. Cross-repository workbenches are discovered through versioned manifests, not private source imports.
7. Host demos and browser previews never count as native kernel evidence.
8. Every feature carries a maturity state: specified, implemented, tested, integrated or release-verified.

## Repository consolidation sequence

1. Inventory boot, kernel, ABI, runtime, services, Mora, apps and compatibility paths.
2. Choose one canonical source for each ABI, syscall, capability and device contract.
3. Make the native build graph compose those owners without introducing duplicate entry points.
4. Route user-space services through one service lifecycle and IPC model.
5. Route desktop and first-party apps through Mora's shared shell contracts.
6. Integrate one demonstrable vertical slice: reproducible QEMU boot → validated handoff → DABI64 entry → process → service → capability-gated Mora surface.
7. Retire redundant prototypes only after target-specific conformance tests pass.

## Acceptance gates

- Reproducible target build and boot evidence.
- ABI conformance and syscall negative tests.
- Memory, interrupt and scheduler tests remain separate from desktop tests.
- Capability denial is tested as rigorously as success.
- Service crash/restart and IPC boundaries are verified.
- No user-space code is linked into privileged kernel paths without an explicit, reviewed reason.

## Safety of migration

Do not flatten kernel, drivers, services and GUI into one privilege domain. Monolithization means one integrated Duck OS product with modular kernel and user-space boundaries—not a giant privileged binary.
