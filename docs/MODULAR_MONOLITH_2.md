# Duck — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every layer is already implemented.

## Product boundary

**Duck** is one operating-system product and one source-of-truth repository. It is a cohesive system image with explicit boot, kernel, ABI, user-space, desktop and application layers. Operating-system unity does not mean collapsing all code into one privileged process: privilege boundaries, kernel/user-space isolation and process separation are required security and reliability properties.

## Canonical system layers

1. **Boot and Platform** — validated handoff, architecture setup and early memory ownership.
2. **Duck Kernel** — CPU state, memory, interrupts, scheduling, processes, VFS, syscalls and enforcement.
3. **DABI64 and Native Contracts** — stable application/syscall ABI, runtime, device and service interfaces.
4. **System Services** — IPC, files, settings, network, packages, notifications and lifecycle.
5. **Mora** — the single desktop/session centre and shared window/navigation presentation.
6. **First-party Applications** — focused clients of versioned service capabilities.
7. **DuckBridge** — the bounded compatibility and launch boundary for explicitly supported foreign applications and games.

These are internal product modules and trust zones, not independent product repositories or a microservice deployment plan.

## Monolith rules

- Maintain one canonical Duck system contract, one ABI authority and one reproducible release-image pipeline.
- Keep privileged mechanisms in the kernel; keep policy orchestration and user experience in user space.
- Never move a service or application into the kernel just to make the source tree look more monolithic.
- Keep Mora as the single desktop/session centre; domain behavior remains in the owning application.
- Discover external workbenches through versioned manifests and contracts, never private source imports.
- Reaper owns language/compiler semantics; Pytyliki owns hardware measurement evidence; OPlague owns supported host driver lifecycle; VentuSample owns all audio/DSP.
- Do not claim a native boot, driver, GPU feature or compatibility path from a browser/host preview alone.

## Build and verification gate

Use one declared top-level system build and release graph, with separate targets for boot, kernel, ABI conformance, userland, Mora and image packaging. Required checks: boot handoff validation, allocator and memory invariants, syscall/ABI fixtures, kernel tests, capability-denial tests, service contract tests, reproducible image assembly and a QEMU end-to-end boot. Every capability is labelled `specified`, `implemented`, `tested`, `integrated` or `release-verified`.

## Migration sequence

1. Inventory tracked code by privilege level, target, owner and release artifact.
2. Define the single canonical ABI and system-image dependency graph.
3. Consolidate duplicate system policy into the correct kernel, service or Mora owner without crossing privilege boundaries.
4. Make applications consume versioned service contracts and shared UI primitives.
5. Remove duplicate paths only after boot, ABI, recovery and compatibility evidence passes.

## Acceptance invariants

- OS identity is **Duck**.
- One supported system release graph; explicit kernel/user-space trust boundaries.
- No privileged action without validated capability enforcement.
- Boot and interrupt paths remain bounded and allocation-safe where required.
- No private peer-repository source is linked into the OS.
- Release readiness is target-specific and backed by native evidence.
