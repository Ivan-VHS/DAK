# One Program Contract — DAK Repository

**Target product:** Duck OS  
**Single desktop/session centre:** Mora  
**Canonical product boundary:** one operating system release and application platform.

## Composition

Duck OS is one coherent product composed of strict layers:

1. Boot platform — validated handoff and architecture setup.
2. Kernel — memory, interrupts, scheduling, processes, VFS and syscalls.
3. DABI64 — the stable native application and syscall boundary.
4. Capability and device fabric — authority, discovery and driver contracts.
5. Service runtime — IPC, settings, files, network, packages and lifecycle.
6. Mora — the single desktop, session, window and application shell.
7. First-party applications and DuckBridge — user-space programs running through documented capabilities.

## Single-program rules

- The repository produces one Duck OS product; kernel, services and applications remain separate execution layers, not one unsafe kernel binary.
- Mora is the only desktop/session centre. First-party desktop tools open as Mora applications or views.
- Apps use DABI64 and documented services; no duplicate syscall, capability or device model.
- Host demos, browser previews and recovered snapshots are not independent release products.
- Do not move user-space code into the kernel to satisfy a superficial “single binary” interpretation.
- Every feature states whether it is specified, implemented, tested, integrated or release-verified.

## Migration gate

Choose one owner for each ABI, syscall, capability and device contract. Compose boot, kernel, services, Mora and first-party applications through one release graph. Retire duplicate desktop shells only after the Mora path is verified.

**Completion means:** one Duck OS product, one Mora session shell and one authoritative platform contract set.
