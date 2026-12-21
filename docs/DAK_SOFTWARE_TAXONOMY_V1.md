# DAK software taxonomy v1 — 32 types, five architectural layers

**Repository:** Ivan-VHS/DAK  
**Reviewed:** 2026-12-02  
**Status:** normative classification and maturity map; not a declaration that all 32 types ship in the kernel.

DAK's software ecosystem is classified from the firmware handoff to user applications. The taxonomy keeps three questions independent: **where** a responsibility belongs, **who owns it and where it executes**, and **what evidence supports its maturity state**.

The machine-readable source is [software-taxonomy.v1.json](../.architecture/software-taxonomy.v1.json), validated by [software-taxonomy.v1.schema.json](../schemas/software-taxonomy.v1.schema.json) and [validate_software_taxonomy.mjs](../tools/validate_software_taxonomy.mjs). Reaper exposes the policy-side classification in [software_taxonomy.rpr](../duckos/system/software_taxonomy.rpr). The Node validator cross-checks every Reaper category against the JSON registry by ID, order, layer and maturity, while reference contract tests run in both Reaper engines.

## The five layers

| # | Layer | Responsibility | DAK boundary |
|---:|---|---|---|
| 1 | **Boot, hardware and virtualization** | Firmware data, image loading, hardware handoff and isolation foundations | Limine and Stage 1 handoff are present; firmware is external; hypervisor and guest execution are planned |
| 2 | **Kernel and system services** | Privileged mechanisms, device lifecycle, security, storage/update services and diagnostics | Stage 1 bootstrap is verified; policy contracts exist; complete memory, process, driver, storage and network services remain open |
| 3 | **Toolchain, build and verification** | Compilation, interpretation, assembly/linking, building, debugging, profiling, IDE and VCS | Host toolchain, CMake, Git and CI exist; these are not target-side DAK services |
| 4 | **Shell, graphics, data and network** | Shell, windowing/composition, file navigation, databases and network services | Qt and browser surfaces are host-side; kernel compositor, VFS and network services are not delivered |
| 5 | **User applications and games** | Browsers, communication, office, creative/media software and games | User processes cannot yet be launched by Stage 1; external apps and target workloads remain outside the kernel |

## Classification of all 32 software types

### Layer 1 — Boot, hardware and virtualization (4)

| # | Type | Maturity | Ownership / execution | Boundary and next gate |
|---:|---|---|---|---|
| 1 | Bootloader | **Partial** | Boot / image build | Pinned Limine BIOS/UEFI image path and DAK handoff validation exist. Production boot-chain qualification and recovery evidence remain. |
| 2 | Firmware | **External** | BIOS/UEFI and device firmware | DAK consumes bootloader-provided state; it does not implement BIOS/UEFI. Handle optional platform data explicitly. |
| 3 | Hypervisor | **Planned** | Future kernel capability | No VMX/SVM monitor or guest lifecycle exists. Define VMX/SVM, EPT/NPT, VM exits and isolation tests first. |
| 4 | Virtual machine / runtime | **Partial** | Reaper reference engines on host | Reaper engines execute contract tests, not DAK user processes or guest VMs. Qualify freestanding ABI and runtime only after process/memory foundations. |

### Layer 2 — Kernel and system services (6)

| # | Type | Maturity | Ownership / execution | Boundary and next gate |
|---:|---|---|---|---|
| 5 | Operating system | **Partial** | DAK product / future system | Stage 1 is a verified foundation, not a daily-driver OS. Complete kernel services, user session and recovery. |
| 6 | Kernel | **Partial** | Native bootstrap boundary | Boot Info v1, x86-64 exception setup and early 4 KiB frame allocation exist. Page tables, reclaim, timer scheduler, user mode and syscalls remain. |
| 7 | Device driver | **Specified** | Reaper policy; native backend pending | Driver descriptors and conflict rules are policy only. Add enumeration, mock lifecycle, signed package verification and isolated loading. |
| 8 | Antivirus / EDR / anti-cheat | **Specified** | Reaper security policy | BAV format and policies do not scan, verify signatures, quarantine or enforce. These require a trusted verifier, bounded worker, broker and kernel capabilities. |
| 9 | Package and update manager | **Specified** | Reaper policy | Transaction and A/B update decisions are contracts only. Add signed packages, content store, atomic slot activation and rollback. |
| 10 | Diagnostics and monitoring | **Partial** | Host verification and reference policy | QEMU serial checks and bounded telemetry policy exist. Native sensors, tracing and target diagnostics remain. |

### Layer 3 — Toolchain, build and verification (8)

| # | Type | Maturity | Ownership / execution | Boundary and next gate |
|---:|---|---|---|---|
| 11 | Compiler | **External** | Host toolchain / Reaper ecosystem | Host compiler builds C11/C++ targets; no qualified DAK self-hosted or freestanding Reaper compiler exists. Freeze ABI and prove target codegen parity. |
| 12 | Interpreter | **Partial** | Reaper reference runtime on host | .rpr conformance suites run outside the kernel. Keep runtime limits explicit; target runtime waits for process isolation. |
| 13 | Assembler and linker | **External** | Host toolchain | External GNU tools build the freestanding image. Pin versions and verify ELF layout and entry-point invariants. |
| 14 | Build system | **Implemented** | CMake / host CI | CMake native targets, CTest and boot-image scripts exist. Preserve reproducibility and optional dependency checks. |
| 15 | Debugger | **External** | QEMU/GDB host tools | Development uses external tools; a built-in monitor is not delivered. Publish symbols and a reproducible QEMU/GDB workflow. |
| 16 | Profiler | **Planned** | Future kernel/host telemetry | Frame-time and telemetry policies are not a sampling profiler. Add clock/sampling providers, overhead calibration and reproducible reports. |
| 17 | IDE | **External** | External developer tooling | DAK does not ship an IDE. Maintain build/debug integration without coupling architecture to one editor. |
| 18 | Version control | **Implemented** | Git / GitHub host infrastructure | Git history, PRs, workflows and CI exist. Remote branch rules need independent verification. |

### Layer 4 — Shell, graphics, data and network (7)

| # | Type | Maturity | Ownership / execution | Boundary and next gate |
|---:|---|---|---|---|
| 19 | Shell / CLI / GUI | **Prototype** | Mora Qt host app and browser reference | These run on the host, not under Stage 1. A DAK shell depends on init, processes, syscalls, VFS, input, services and compositor. |
| 20 | Window manager / compositor | **Planned** | Reaper UI policy; native backend pending | Window/workspace policies exist, but no kernel compositor or renderer does. Define framebuffer, input, damage and presentation contracts. |
| 21 | File manager | **Prototype** | Mora host UI | Abriganza lists metadata in a user-selected host folder, read-only. DAK VFS and a kernel-launched file manager remain pending. |
| 22 | Database management system | **External** | External ecosystem service | Local/cloud DBMS is not a kernel primitive. Any adapter should be user-space, versioned, bounded and capability-gated. |
| 23 | Web / application server | **External** | External ecosystem deployment | Portal and application endpoints live outside the DAK kernel. Define deployable services separately from kernel networking. |
| 24 | Proxy / load balancer | **External** | External network infrastructure | Not a kernel responsibility. Keep routing and health policy in separately deployed infrastructure. |
| 25 | Network monitor / traffic analyzer | **Planned** | Future kernel/network service | Protocol policy exists; NIC, sockets and packet capture do not. Add bounded buffers and capability-scoped capture after the network backend. |

### Layer 5 — User applications and games (7)

| # | Type | Maturity | Ownership / execution | Boundary and next gate |
|---:|---|---|---|---|
| 26 | Web browser | **External** | Host application | The browser is used to view the demo; DAK does not ship one. A sandboxed package requires userland and network isolation. |
| 27 | Email / messenger | **Out of scope** | Optional user application | Not a Stage 1 or kernel requirement. Consider only after userland identity, storage and networking exist. |
| 28 | Office suite | **Out of scope** | Optional user application | Excluded from the OS foundation. Requires a separate product brief and application ABI. |
| 29 | Graphics / 3D editor | **Out of scope** | Optional user application | Not kernel scope. Depends on stable user-space graphics and storage APIs. |
| 30 | Audio/video editor / media player | **Prototype** | Independent ecosystem workbenches | VentuSample/DSP work is adjacent; Mora's waveform is visual-only. No DAK audio engine, playback or media player is claimed. |
| 31 | Game engine | **Specified** | Reaper policy / future user-space runtime | Session and resource contracts exist, not a native engine. Input, graphics, audio and user-space isolation are prerequisites. |
| 32 | Video game | **Target scenario** | Workload and acceptance fixtures | A game is a target workload, not part of the kernel. Use deterministic workloads after scheduler, graphics, input and audio become available. |

## Maturity vocabulary

- **Implemented** — executable source and tests exist for the named bounded capability; this does not imply category completeness.
- **Partial** — a real subset exists; material prerequisites or lifecycle paths remain.
- **Specified** — contracts, schemas or reference policy exist, but target implementation/enforcement is absent.
- **Prototype** — a host or visual prototype exists and is not kernel functionality.
- **External** — supplied by the host platform or an external tool/service.
- **Planned** — no qualifying implementation is currently delivered.
- **Out of scope** — not a DAK foundation milestone; a separate product decision is required.
- **Target scenario** — a workload for future verification, not an OS subsystem.

## Dependency order for native implementation

1. Preserve the pinned boot protocol and Stage 1 evidence; do not expand the kernel surface without tests.
2. Complete physical-frame reclamation, page tables and address-space permission checks.
3. Add interrupt routing, timer source, context switching, process lifecycle and syscall ABI.
4. Enforce capabilities, bounded IPC and isolated driver lifecycle; then add VFS and storage transactions.
5. Add network device/services and structured diagnostics on top of process, memory and capability primitives.
6. Add service supervision, package transactions, cryptographic trust and recovery.
7. Add native input, framebuffer presentation, compositor and init/user session.
8. Only then qualify guest/runtime environments and user applications, including browser, media and games.

Toolchain, documentation, schemas and host verification remain continuous cross-cutting gates. A layer number classifies ownership; it does not mean the upper layer is already runnable.

## Non-negotiable architectural rules

- Kernel mechanisms stay in the native privileged boundary; high-level policy and service decisions stay in Reaper.
- Host CMake, Git, Node, Qt, QEMU and GDB tooling never become kernel runtime dependencies.
- Peer repositories remain independently pinned. A submodule is not a driver, kernel module or executable user process.
- No host desktop, browser mock, policy contract or schema is evidence of a kernel-owned capability.
- Every future subsystem needs an owner, versioned interface, failure/resource limits, conformance fixtures and native/emulator evidence before maturity is raised.
- The five-layer model maps responsibilities; it does not mandate that every software category be placed inside the kernel.

## Verification

Run the deterministic taxonomy and layout checks:

    node tools/validate_software_taxonomy.mjs
    node --test tests/software-taxonomy.test.mjs
    node tools/validate_repository_layout.mjs

The repository Reaper system-platform workflow runs the Reaper contract on both reference engines. These tests verify classification semantics only; they do not boot or enable the listed subsystems.
