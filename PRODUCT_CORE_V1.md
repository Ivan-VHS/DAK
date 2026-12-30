# DAK — One Native System, One Coherent Session

**Document type:** Product Core contract v1  
**Status:** System integration target. The current early x86_64 boot/kernel maturity described in the repository remains authoritative; the full end-to-end desktop path is not claimed as complete.

## Signature feature

DAK is the canonical operating-system integration repository. Its defining feature is **one traceable native platform path** from firmware handoff and kernel foundations through DABI64, user-space services and the Mora desktop session.

## Canonical system flow

1. Firmware and the Limine boot path provide a bounded boot handoff.
2. DAK validates the handoff and establishes the early machine state.
3. The kernel's Platform Core owns CPU, memory, exception, scheduling and time foundations.
4. The Execution & Trust Core owns processes, synchronization, IPC, privilege transitions, capabilities, syscall dispatch, DABI64 and executable loading as those facilities mature.
5. The Device & I/O Fabric owns device lifecycle, DMA/IOMMU, storage, filesystem, networking, input, display and recovery boundaries.
6. Versioned native contracts expose qualified services to user space.
7. The service/session layer starts Mora and its native application surfaces.

## One OS product core

- **Kernel core:** owns privileged machine state and the kernel invariants registered in the canonical subsystem registry.
- **DABI64 and native contract layer:** define the stable boundary between the kernel, services, drivers and applications.
- **System services:** own user-space lifecycle, policy and shared system capabilities; they do not duplicate kernel authority.
- **Mora:** owns the desktop/session experience and composes system services through native contracts.
- **First-party applications:** remain separate logical modules and least-privilege clients of the platform.
- **Peer project sources:** remain independently owned products. Their materialized copies under `source-portfolio/` support traceability and integration; they are not permission to embed every peer runtime into the kernel.

## Integration rules

- Treat DAK as a modular monolith at the product/release level, not as one privilege domain or one giant executable.
- Preserve clear kernel, ABI, service, session and application boundaries.
- Give each capability one canonical owner; other modules consume its versioned contract instead of creating a duplicate implementation.
- Make backend, core, kernel, system layer and tray/session state use coherent contracts and one authoritative data flow.
- Keep the desktop native; do not introduce HTML/CSS/JavaScript as application-runtime UI.
- The 55-subsystem registry describes ownership and dependencies; it is not evidence that all registered subsystems are complete or hardware-qualified.
- Add a new subsystem only when an existing owner and contract cannot cover a demonstrated missing capability.

## Acceptance gates

- Boot handoff validation rejects malformed maps and invalid machine state before dependent initialization.
- Kernel interfaces and DABI64 contracts have ABI-level fixtures and version checks.
- Service startup, failure and recovery are observable through one lifecycle model.
- Mora and first-party apps consume service contracts rather than bypassing them.
- Privilege transitions, device access and recovery paths are tested independently from visual UI tests.
- Integration status distinguishes implemented, experimental, stubbed and planned behavior.

## Product boundary

DAK is the operating system and its canonical integration spine. It is not a claim that the current kernel already provides a complete process model, production driver stack or fully integrated desktop session. Those milestones require native implementation and host/hardware verification.
