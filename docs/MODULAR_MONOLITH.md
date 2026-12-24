# Modular Monolith Architecture — Duck

**Status:** Proposed integration baseline  
**Scope:** DAK repository; operating-system product name: **Duck**  
**Relationship:** Complements `ARCHITECTURE.md`, `ECOSYSTEM_BOUNDARIES.md` and `REPOSITORY_COMPRESSION_STANDARD.md`. Those documents remain authoritative for domain ownership and existing constraints.

## Target shape

Duck is one cohesive operating-system product with one canonical system graph and one release identity. Its implementation is organized as strongly owned modules, not as a collection of competing desktop shells, kernels or service frameworks:

```text
Boot / Platform
    → Kernel
    → DABI64 + native contracts
    → User-space service host
    → Mora session and compositor
    → First-party applications
```

The monolith is a product and integration boundary, **not a requirement to run privileged kernel code, user services and desktop applications in one address space**. Kernel privilege, process isolation, driver containment and capability checks remain hard security boundaries.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Boot / Platform | Boot handoff, architecture setup, early hardware facts | User-session policy |
| Kernel | Scheduling, memory, interrupts, VFS, syscall enforcement | Desktop presentation |
| DABI64 / Contracts | Stable ABI, syscall and service contracts | Kernel implementation duplicated in clients |
| Service Yard | IPC, settings, packages, notifications, lifecycle | Privileged mechanisms bypassing the kernel |
| Mora | Session, compositor/window policy, navigation and shared chrome | Application domain logic |
| First-party apps | Focused user-facing workflows | A second desktop or private system service stack |
| Workbench adapters | Manifest-based integration to separately owned products | Private source imports from other repositories |

Reaper owns language/compiler semantics; Pytyliki owns optional host characterization; OPlague owns its device/driver lifecycle product; VentuSample owns audio/DSP. Duck consumes versioned contracts and evidence, never another repository's private implementation.

## Monolith rules

1. One canonical implementation per kernel mechanism, ABI contract, service capability and desktop primitive.
2. Dependencies flow from applications to service contracts, services to kernel contracts, and platform code to lower-level mechanisms. No reverse dependency from kernel to UI.
3. Keep module boundaries visible at compile time. Shared code must have a named owner and documented consumers.
4. Mora is the only desktop/session centre. Alternative shell prototypes remain explicitly experimental until a reviewed migration replaces the canonical path.
5. System services may be separate processes when isolation, failure containment or lifecycle requires it; they are still part of one product and are versioned/released together.
6. Use the existing top-level CMake/Make entry points as the aggregate build surface. Profiles may select targets, but must not create competing definitions of the system.
7. Do not move, delete or flatten directories just to make the tree look uniform. Consolidate only after call sites, generated status, ownership and tests are known.

## Migration gates

- **Inventory:** map each active module to an owner, public contract, implementation, tests and build target.
- **Canonicalize:** resolve duplicate definitions in favor of the owning module; retain compatibility shims only with an explicit expiry or migration note.
- **Integrate:** make the aggregate build/test graph consume the canonical modules; remove parallel product entry points only after parity evidence.
- **Prove:** run boot, ABI, kernel, service, compositor, app and host-adapter tests independently and through the aggregate gate.
- **Release:** publish one Duck system release record with exact component revisions, toolchain, configuration and test evidence.

A phase is complete only when the repository records the changed paths, compatibility impact and reproducible verification result. Host preview or emulator smoke tests are not evidence of a native kernel desktop session.
