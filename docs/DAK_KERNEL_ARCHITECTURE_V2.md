# DAK Kernel Architecture v2

**Primary machine target:** x86-64 Intel/AMD  
**Native implementation language:** freestanding C11 plus x86-64 assembly  
**Policy and conformance language:** Reaper  
**Execution model:** kernel-owned hardware control; policy is descriptive until a native enforcement adapter is connected.

This document defines the intended kernel as a coherent machine authority. It does not mark unfinished subsystems as implemented.

## Architectural law

The kernel is the only component that may commit hardware-visible system state. User processes, desktop services, language runtimes and drivers request effects through versioned kernel contracts. A request is not permission, and permission is not an effect: admission, resource reservation, effect execution and completion evidence are separate stages.

The kernel owns these boundaries:

- physical and virtual memory;
- CPU discovery, per-CPU state, interrupt entry and scheduling;
- process identity, address spaces and context switching;
- syscall dispatch and DABI64 object handles;
- capability issuance, attenuation, accounting and revocation;
- driver/device access, DMA and interrupt ownership;
- IPC, event streams and service supervision;
- storage, VFS, network, graphics and audio service boundaries;
- audit evidence, failure containment and recovery epochs.

## Layer graph

~~~mermaid
flowchart TB
  FW["Firmware / Limine / DAKBoot handoff"] --> BOOT["Boot contract validation"]
  BOOT --> CPU["CPU, GDT/TSS, IDT, per-CPU state"]
  BOOT --> PMM["Physical frame allocator"]
  CPU --> VM["Owned page tables / virtual memory"]
  PMM --> VM
  VM --> PROC["Process and address-space manager"]
  CPU --> SCHED["Preemptive scheduler and timer"]
  PROC --> ABI["DABI64 syscall and object handles"]
  SCHED --> ABI
  ABI --> CAP["Capability ledger and resource leases"]
  CAP --> DRV["Driver domains / device broker"]
  CAP --> IPC["Bounded IPC and event streams"]
  DRV --> IO["Storage, network, graphics, audio"]
  IPC --> SERVICES["Init and supervised system services"]
  IO --> SERVICES
  SERVICES --> SESSION["Kernel-owned user session and desktop services"]
  CAP --> AUDIT["Evidence journal and recovery epochs"]
  DRV --> AUDIT
  SERVICES --> AUDIT
~~~

## Subsystem contracts

### Boot and machine ownership

The firmware adapter must normalize firmware-specific responses into a versioned Boot Info record. All ranges are overflow-checked, sorted, non-overlapping and classified before they can become allocator inputs. Kernel-owned GDT/TSS and IDT are installed before enabling maskable interrupts. The kernel verifies its own executable/read-only/writable section permissions after page-table takeover.

The current bootable path is Stage 1. It is not a completed process kernel.

### Physical and virtual memory

Physical frames have one explicit owner. Allocation and release are transactional; a failed request does not partially mutate allocator state. Reserved, bad and MMIO memory never enter the RAM allocator. Page-table pages are kernel-owned; mapped data frames remain caller-owned unless ownership is explicitly transferred.

The target virtual-memory service will add address-space objects, page permissions, copy-on-write, guard regions, lazy demand mapping, bounded page-fault recovery and TLB shootdown acknowledgements. Executable pages must be non-writable; writable pages must be non-executable wherever hardware supports NX. DMA mappings are separate typed leases and never inherit ordinary user virtual permissions.

### CPU, interrupts and scheduling

Every online CPU owns its GDT/TSS, IST stacks, interrupt state, scheduler queue and local accounting. AP startup is a state transition with a bounded handshake; a CPU is not schedulable until its local tables and interrupt paths are verified.

Interrupt top halves are bounded and non-blocking. They acknowledge the device, capture minimal state and enqueue deferred work. No filesystem, allocation-heavy path or blocking IPC runs in interrupt context.

The scheduler combines runnable state, affinity, deadline, priority and service budgets. It is deterministic at each decision boundary. Performance predictors may recommend a queue or warn about a deadline miss, but cannot manufacture runnable state, bypass an invariant or grant resource rights.

### Process identity and DABI64

A process is identified by a monotonically generated identity, not a PID alone. Every process-owned handle binds to both process ID and process generation. Exit, restart and generation rollover invalidate the previous process's handles, pending waits and IPC endpoints.

DABI64 requests use versioned fixed-width records. No user pointer is trusted because it appears in a structure. Every pointer/offset/length tuple is validated against the current address space, alignment, integer overflow and permitted direction. Kernel object references are opaque user handle-table indices; raw kernel slot references never cross the privilege boundary.

System calls follow the sequence:

1. validate ABI version, request size and caller identity;
2. resolve user handles to kernel objects;
3. verify capability rights, object generation, range and deadline;
4. reserve quotas and queue capacity;
5. perform the operation through the owning subsystem;
6. commit or abort the reservation;
7. publish a versioned result and completion evidence.

### Capability and resource authority

The native C11 Capability Ledger v1 is the first implemented subsystem in this architecture. It provides:

- fixed-capacity, heap-free capability and reservation tables;
- object-generation and principal-generation binding;
- root issuance limited to a configured kernel authority;
- child delegation with strict rights/range/expiry attenuation;
- byte and operation budgets escrowed down the delegation tree;
- monotonically sequenced admissions to reject duplicate or skipped requests;
- reserve/commit/abort accounting;
- subtree revocation, expiry reaping and global epoch invalidation.

Its complete contract is in [DAK_CAPABILITY_LEDGER_V1.md](DAK_CAPABILITY_LEDGER_V1.md). The Reaper policy mirror is [dak/kernel/capabilities.rpr](../dak/kernel/capabilities.rpr).

A capability is not merely a boolean permission. It is a lease over a particular object generation and resource range, bounded in time and resource cost. The authority graph can be revoked as a subtree without relying on process-name or PID lookups.

The Stage 1 boot path now statically links and initializes this ledger before processing firmware state. It also initializes the fixed-capacity event journal and records boot milestones using a boot-local monotonic sequence counter. This establishes an in-memory authority/audit foundation without allocating memory or enabling interrupts. The bootstrap epoch and kernel authority identity are local to this boot instance; they are not persistent identities.

This does **not** issue capabilities to processes, connect the ledger to DABI64, authorize drivers, or provide durable audit storage. The journal is a single-writer early-boot buffer; it must not be reused by interrupt or multi-CPU callers until synchronization and overflow/recovery semantics are implemented.

### Drivers and device ownership

Drivers are admitted as isolated resource consumers, not ambient kernel authorities. A device lease names the device generation, permitted MMIO/port range, IRQ set, DMA domain, operation rights and expiry. Hardware ownership is serialized through the device broker. The broker verifies that DMA buffers are pinned and mapped to the intended device domain before submission, and that interrupts are routed only to the owning driver endpoint.

Driver failure revokes its device and DMA leases, quarantines outstanding queues, preserves a failure record and prevents the next driver generation from inheriting stale descriptors. A predictor may increase scrutiny or recommend quarantine; only authoritative validation can allow a device transition.

### IPC and services

IPC channels are bounded by message count, bytes, sender identity, receiver generation and backpressure policy. A full channel reports pressure; it does not silently overwrite messages. Shared memory uses explicit ownership and mapping leases.

The init/service supervisor owns service generations, restart budgets, dependency readiness and health state. Restarting a service creates a new generation and invalidates old endpoints. Dependency cycles are rejected or require an explicit cycle-breaking contract.

The planned [RMSP v1 Mesh Sync service](DAK_MESH_SYNC_PROTOCOL_V1.md) is a user-space service above the network/socket provider and authenticated IPC boundary. The kernel remains responsible for socket/IPC admission, process identity, capability enforcement, resource quotas and protected system state; the RMSP service owns session protocol, durable operation exchange and conflict-policy orchestration. QUIC, TLS, CBOR, BLAKE3 and CRDT processing are not added to the freestanding kernel by this contract. RMSP remains specified-only until the native network path, service lifecycle and durable providers are implemented and qualified.

### Storage and filesystems

Block I/O is asynchronous and completion-based. Every request binds to a device generation, queue generation and buffer lease. The VFS namespace, mount tree, filesystem driver and storage scheduler are separate contracts. Writes that affect persistent state use a journal/transaction boundary with readback or device completion evidence before publishing a durable result.

No host filesystem or shell process is treated as the DAK kernel filesystem.

### Graphics, audio and the user session

The target desktop is a kernel-supervised service graph, not a privileged application. The compositor owns display resources only through device capabilities; windows and surfaces are process-owned objects; input routing is delivered over generation-bound endpoints. Audio devices and DSP queues use independent audio capabilities and bounded real-time buffers.

The existing host-native Mora application remains a host application until the DAK process, syscall, compositor and device-service paths exist.

### Kernel application-session control plane

The bounded C11 application-session manager v1 is now implemented as a host-testable kernel control-plane library. It owns session membership and generation-safe application-instance records after a process supervisor has created and admitted a process. It provides supervisor-only attach/start/finish/restart transitions; owner-scoped inspection, focus/background, suspend/resume, stop and graceful close; one foreground application per session; boot-epoch-bound handles; bounded restart budgets; and an ordered, lossless lifecycle event queue with explicit acknowledgement and transactional backpressure.

The manager is exposed through `dak_app_session`, composed into the boot-contract interface for future adapters, and tested by `dak-kernel-app-sessions`. Its policy mirror is `dak/kernel/app_sessions.rpr`; the implementation boundary and integration plan are documented in [DAK Kernel Application Sessions v1](DAK_KERNEL_APP_SESSIONS_V1.md).

This is a lifecycle/control-plane implementation, **not yet a complete runnable user session**. It is not wired to the current freestanding Stage 1 process path, a qualified process manager, ELF mapping, Ring 3 entry, DABI64 syscall enforcement, real preemptive scheduling, a service supervisor, IPC event consumption or the kernel compositor. The current host-native Mora shell does not gain kernel process-launch ability merely by linking this library.

## Integrated capabilities beyond conventional permission bits

The design's unusual property is the combination of five mechanisms in one resource-authority path:

1. **Escrowed authority:** delegating a child capability removes its byte and operation budget from the parent immediately. A child cannot overspend by multiplying descendants.
2. **Transactional effect tickets:** resource effects must reserve quota before execution. Commit consumes actual usage; abort returns unused authority.
3. **Generation-and-epoch identity:** process reuse, object replacement, slot reuse and kernel-wide authority reset invalidate stale references independently.
4. **Subtree revocation:** device, driver, process or service authority can be revoked through its lineage, with unused escrow returned only to a still-live parent.
5. **Predictor non-authority:** risk models may request more checks or cause conservative denial, but cannot issue, widen or restore a capability.

This is a DAK-specific integrated architecture proposal, not a claim that no other operating system has ever implemented any individual mechanism.

## Failure and recovery model

Every privileged transition has a precondition, bounded state mutation and terminal state. A failed transition leaves the prior committed state intact or moves the affected object into an explicit quarantined/recovery state. There is no implicit success after timeout, missing evidence or partial writes.

Recovery uses monotonically increasing object/service epochs. Recovery does not reuse old identities, replay unfinished tickets or silently adopt buffers from a failed generation. Audit evidence records the operation ID, object generation, authority epoch, outcome and source subsystem; it excludes secret material and user payloads unless an explicit data policy allows it.

## Maturity register

| Area | Current state | Evidence boundary |
|---|---|---|
| x86-64 Stage 1 boot and Boot Info validation | PARTIAL | Firmware boot evidence; not a user session |
| Physical frame allocator and early page-table foundation | PARTIAL | Native contracts and boot checks; not a full VM |
| GDT/TSS/IST and exception IDT | PARTIAL | Bootstrap CPU only; no complete APIC/SMP path |
| Capability Ledger v1 | IMPLEMENTED BOOTSTRAP CORE | Freestanding Stage 1 image links and initializes the bounded ledger; native contract tests; no process/DABI64 or driver callsite |
| Boot event journal | IMPLEMENTED BOOTSTRAP | Fixed-capacity, no-allocation journal records boot milestones in memory; boot-local ordering only, not persistent or multi-writer safe |
| Process isolation and ring-3 transition | MISSING | Design only |
| Preemptive SMP scheduler and timer delivery | MISSING/PARTIAL | Existing policy/model pieces do not prove hardware scheduling |
| DABI64 syscall enforcement | MISSING | ABI integration remains required |
| MMIO/DMA/IRQ driver broker | MISSING | Resource types are defined; hardware broker is not shipped |
| VFS, block and network stack | MISSING | Separate future native subsystems |
| Kernel app-session lifecycle control plane | IMPLEMENTED HOST-TESTABLE CORE | Bounded C11 session/app lifecycle manager, generation-safe handles and lossless event queue; no real process-launch callsite yet |
| Kernel-owned compositor and full user desktop session | MISSING | Host-native Mora is not a kernel session; app-session control plane is not wired to process/IPC/device services |

## Implementation order

1. Extend the boot-local capability ledger into process-generation ownership and per-process DABI64 handle tables; add kernel-authenticated callsites.
2. Add synchronized multi-CPU audit writers and a durable audit provider only after the storage and service boundaries exist.
3. Implement ring-3 entry/return, syscall entry, fault-safe user-copy and address-space isolation.
4. Add AP startup, interrupt-controller routing, timer source and preemptive scheduling.
5. Add the device broker with MMIO, IRQ and DMA ownership, followed by storage queues and VFS.
6. Add IPC/service supervision and networking.
7. Move graphics, input and audio into kernel-supervised services, then launch the Mora session through the DAK process model.

Each step requires native tests and a matching emulator/hardware evidence path. Policy-only success never changes an implementation status from SPEC to DONE.

## Reaper extended-kernel admission policies (2026-12-05)

DAK now has an incremental Reaper policy slice for the VFS / ELF64 / userspace / network / framebuffer concerns raised in the extended-kernel proposal. The implementation and explicit limitations are recorded in [DAK Extended Kernel Reaper Integration v1](DAK_EXTENDED_KERNEL_REAPER_INTEGRATION_V1.md).

New DAK-owned files:

- `policy/specs/kernel/elf64_exec.rpr` — bounded static x86_64 ELF64 `ET_EXEC` descriptor validation; `ET_DYN`, interpreters, dynamic tables and relocations remain rejected.
- `policy/specs/kernel/user_exec.rpr` — process-exec descriptor, user-range, `rw` stack and syscall-buffer admission policy; does not enter Ring 3 or modify page tables.
- `policy/specs/kernel/extended_core.rpr` — composes these rules with the existing VFS, IPv4, TCP, UDP, DNS, endpoint and framebuffer policies.
- `policy/tests/extended_kernel_core_tests.rpr` — positive, negative and boundary policy fixtures.

The Reaper policy suite is checked and executed in both reference and VM lanes by `.github/workflows/reaper-os-heritage.yml`. These tests establish policy behavior only. They do not change the kernel maturity register for user processes, DABI64 syscall enforcement, VFS/block drivers, native network stack, device broker or GPU/display service.


## Capability ownership and contract boundary

The bounded authority ledger is the only active capability-grant implementation. Its source and public C11 contract live under `kernel/security/`; the former `foundation/capability_broker` prototype duplicated grant/delegation semantics while depending on Reaper's system-operation ABI and was not part of the build graph. It is removed. Kernel services consume the ledger through explicit, generation-checked handles and resource-scoped grants; the host-test executable exercises attenuation, quotas, replay rejection, reservation/commit/abort and revocation semantics.
