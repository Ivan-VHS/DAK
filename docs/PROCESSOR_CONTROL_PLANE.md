# DAK Processor Control Plane v1

**Status:** DAK-owned Reaper-language policy contracts, a bounded native C11 scheduler, x86_64 CPU probe, general-register context-switch primitive, migrated processor-control validation library, and a boot-connected processor power runtime. The Limine Stage 1 boot path initializes the runtime and registers read-only x86_64 frequency and thermal adapter records; automatic policy application defaults to enabled. The records remain discovered/unqualified until a platform driver supplies validated callbacks and the power-control capability. Stage 1 ISO has passed QEMU BIOS and UEFI boot checks; this task's new boot integration still requires fresh CI/QEMU evidence.  
**Primary target:** x86_64, Intel and AMD. Elbrus remains a compatibility track, not a claimed boot target.

## Scope

DAK's processor control plane covers inventory, topology, execution blocks, CPU/core lifecycle, AP startup prerequisites, SMT, threads, affinity, preemption policy, scheduling, interrupts, local timers, cache/NUMA locality, power and thermal policy, PMU, virtualization, security and microcode provenance, debugging, verification, revision control, live update, rollback, telemetry and replay.

DAK owns the policy sources. CPU placement is defined by `policy/specs/kernel/processor.rpr`; the extended processor-control contract is `kernel/processor/processor_control.rpr`; the reliability/RAS model is `kernel/processor/reliability_core_v1.rpr`. Their fixtures are `examples/processor-control.rpr` and `examples/processor-reliability.rpr`. Reaper is the pinned language/toolchain used to validate and execute these DAK-owned modules. Native C11 scheduling remains in `kernel/processor/scheduler.[ch]`.

## Native code added

### Bounded scheduler core

The C11 scheduler provides a fixed-capacity kernel-side data model for up to 64 logical CPUs and 256 thread descriptors. It implements:

- bootstrap CPU admission and AP startup readiness gates;
- CPU lifecycle transitions: offline, starting, online, draining, quarantined and failed;
- thread lifecycle transitions and descriptor admission;
- per-CPU current-thread, interrupt, lock, preemption, DMA and quantum accounting;
- affinity filtering and deterministic priority/deadline selection;
- round-robin tie-breaking within equal priority/deadline classes;
- bounded tick accounting and a reschedule-pending signal;
- CPU drain/offline checks which reject outstanding critical sections and threads pinned exclusively to the retiring CPU;
- topology generation increments on successful CPU release;
- cooperative context dispatch through `dak_scheduler_switch`, which saves the outgoing thread's stack pointer and selects the next eligible saved context;
- an idle-context handoff, allowing a blocked or exited thread to return to its previously saved idle call frame.

The scheduler is a bounded native core, not yet a production preemptive SMP scheduler. It still needs per-CPU run queues, inter-processor interrupts, work stealing/load balancing, an interrupt-safe timer entry, wait/wake queues, priority inheritance and integration into the booted runtime.

### x86_64 architecture helpers

- `kernel/arch/x86_64/cpu.[ch]` probes CPUID vendor/family/model/stepping, logical/core counts and feature bits, including the advertised MCE and MCA capabilities (CPUID leaf 1 EDX bits 7 and 14). These bits report availability only; DAK does not yet read machine-check MSRs or handle recoverable machine-check records. AVX/AVX2/AVX-512 are reported only when OSXSAVE and the required XCR0 state are present.
- `kernel/arch/x86_64/context.[ch]` builds a bounded initial thread stack frame with a System V entry-stack alignment and an explicit initial RFLAGS value.
- `kernel/arch/x86_64/context.S` provides a real x86_64 context-switch primitive, saving/restoring the ABI-preserved integer registers, RFLAGS and stack pointer.
- `dak_x86_64_scheduler_platform` supplies the x86_64 scheduler callbacks for interrupt save/restore and the assembly context switch. Its interrupt helpers are privileged and are intended for ring 0 only.
- Hosted C tests exercise scheduler admission, topology generations, selection, drain and the assembly context-switch primitive.
- The Stage 1 ISO build script compiles and links the scheduler, CPU probe and context-switch objects. The bootstrap path initializes the bounded scheduler for BSP 0 and prints the read-only CPUID profile. QEMU validated the produced Stage 1 image through both BIOS and UEFI; this is boot validation, not SMP qualification. CMake exposes a native processor runtime target and corresponding tests.

The context-switch primitive is integer-register + RFLAGS v1. It does not yet save/restore FPU/SSE/AVX state, debug registers, full interrupt frames or address-space state. The bootstrap scheduler state and read-only CPUID probe are initialized from `kernel/boot/entry.c`; only one CPU descriptor is admitted (BSP 0). The scheduler does not yet dispatch boot tasks or perform a context switch from the boot path; compiling the switch primitive into the ELF is not equivalent to running it. The current scheduler uses a bounded shared ready table protected by one spinlock; per-CPU run queues and lock-free/work-stealing paths remain future optimization work.

## Processor ownership

DAK-owned Reaper modules define the policy vocabulary and validate descriptors. DAK's native architecture layer owns privileged operations: CPUID and future MSR access, local APIC setup, AP trampoline/SIPI, per-CPU stacks and data, context switch, interrupt routing, TSC/deadline timers, PMU and platform power controls. Pytyliki owns host-side processor discovery and measurements; it is not the DAK kernel driver.

A policy decision is not an instruction to execute. A native backend must check the same target, generation, privilege and capability again at the point of use.

## Canonical descriptors

Processor snapshot:

`[schema, snapshot_id, architecture, vendor, packages, dies, cores, logical_threads, online_threads, generation, features, source]`

Core:

`[core_id, package_id, die_id, cluster_id, class, state, online_threads, thread_ids, revision_id, generation]`

Execution block:

`[block_id, owner_core, class, width_bits, state, revision_id, generation]`

Thread:

`[tid, pid, priority, deadline_ns, stack_bytes, state, affinity, generation]`

The online-CPU count never exceeds discovered logical CPUs. Every affinity ID must resolve inside the same topology generation. Offline-to-online transitions pass through `starting`; online cores enter `draining` before they are released.

## Multiprocessor lifecycle

The target lifecycle is:

`firmware → bootstrap CPU → per-CPU resources → local APIC/timer → AP startup → scheduler admission → SMP operation`

The native scheduler refuses to admit a secondary CPU until the bootstrap CPU is online and its startup evidence includes GDT, IDT, a unique stack, per-CPU data, local controller readiness and an AP trampoline. This is a readiness gate only: the current boot path does not yet discover ACPI MADT processor entries, map/configure the local APIC, send INIT/SIPI or execute a real AP trampoline. The callback route connects scheduler state transitions to the tested stack-switch primitive, and boot now initializes the BSP scheduler descriptor. There is not yet a boot-time task-dispatch caller, AP startup, local APIC setup, timer interrupt or IPI integration.

Core removal requires zero runnable/affinity-pinned work, active interrupt handlers, held locks, preemption depth and DMA leases. Hotplug increments the topology generation and invalidates stale snapshots.

## Scheduling and parallel execution

The policy and C11 core implement deterministic priority/deadline selection, affinity filtering, round-robin selection inside equal scheduling classes and bounded quantum accounting. The tick path only sets a reschedule-pending signal. A real timer interrupt, IPI reschedule path, context-switch call site and per-CPU ready queues remain integration work.

## Power, debug and live patching

`DakProcessorPowerRuntime` is part of the freestanding Stage 1 source graph and is initialized from `kernel/boot/entry.c`. Read-only vendor-specific CPUID discovery registers separate x86_64 frequency and thermal adapter slots: Intel leaf 06H and AMD extended leaf 80000007H are decoded using their respective field definitions. The runtime starts with automatic policy application enabled and a balanced profile; it applies requests to every online CPU only through adapters promoted to `QUALIFIED` with the required callback and `DAK_PROCESSOR_CAP_POWER_CONTROL`. Discovered adapters never receive write calls, and boot reports `unsupported` for the apply attempt until at least one qualified writer exists. DAK still has no qualified vendor-specific MSR/P-state actuator or thermal-limit writer, so actual frequency and thermal hardware changes remain gated work. The Reaper adapter ABI retains bounded request validation. Hardware debug-register and signed live patch engines also remain unimplemented.

The intended live-update pipeline is immutable build → static/type/IR checks → host simulation → QEMU boot/SMP qualification → differential/stress/fault-injection tests → signature/provenance validation → quiescence → staged deployment → health window → commit or rollback. The current C code supplies staging/rollback policy and context-switch primitives, not a complete kernel text patcher.

## Current implementation boundary

The existing Stage 1 boot path validates Limine handoff data, early memory and bootstrap GDT/TSS/exception gates. The boot entry initializes one scheduler descriptor for BSP 0, runs a read-only CPUID probe, including MCE/MCA feature availability, and initializes the processor power runtime. Power discovery decodes Intel thermal/power feature bits and AMD advanced power-management bits without granting write authority; automatic policy is enabled but cannot change hardware before a real adapter is qualified. The boot entry still does not dispatch a task or start application processors. There is no production SMP execution, timer-driven preemptive scheduling, FPU/XSAVE context preservation, APIC/IPI route, kernel PMU driver, qualified power actuator, hardware debug engine or live kernel patch implementation.

## Acceptance gates

- Descriptor shape, count and generation validation.
- Core/block/thread lifecycle transition tests.
- Affinity uniqueness, pinned-thread drain and bounds.
- Deterministic scheduler selection and work conservation.
- AP startup ordering and failure-path tests.
- Context-frame bounds/alignment and actual GPR switch test.
- Interrupt, lock, preemption, DMA and runnable-thread quiescence tests.
- Scheduler fairness, deadline, starvation and priority-inversion tests.
- Revision monotonicity, ABI and signature rejection.
- Live-update fault injection and rollback recovery.
- QEMU BIOS/UEFI boot, then SMP emulator qualification; physical target matrix before release.

No capability is marked implemented solely because the Reaper policy accepts its descriptor or because a native object file links.

### AETHER-2X power policy foundation

The bounded, freestanding C11 policy manager is implemented in `kernel/power/power_manager.c` with its kernel ABI in `kernel/include/duckos/power.h`. It is compiled into the Stage 1 image and initialized in the BSP boot path in observe-only mode. No platform power adapter is registered, and automatic application is disabled. This provides profile evaluation, scoped DAK-owned timer/worker policy, idle admission and capability checks; it does not imply a working APIC timer, SMP idle dispatch, MSR/P-state, thermal, voltage or device-power driver. See `docs/AETHER_2X_DAK_POWER_INTEGRATION_V1.md` for the exact implementation boundary and qualification gates.

### Firmware inventory and gated power idle

The Stage 1 boot requests Limine RSDP and SMBIOS responses and passes them to `dak_firmware_discover`. The C11 parser checks HHDM pointer conversion, mapped-memory region types, table bounds and checksums before parsing XSDT/RSDT, MADT APIC/x2APIC processor records, IO-APIC count, FADT low-power capability flags and SMBIOS 2.x/3.x structure tables. `DAK_MEMORY_RESERVED_MAPPED` is distinct from generic reserved memory so that firmware-table access is limited to ranges explicitly mapped by the boot protocol. The existing x86_64 CPUID probe is included in the freestanding image and remains read-only.

`dak_x86_64_power_enter_idle` provides a shallow HLT backend compatible with the power-manager idle callback. It refuses admission unless LAPIC readiness, an armed local timer and a wake-IPI route are declared for the target CPU, the caller enters with IF clear, and a trusted final revalidation callback approves the wake deadline. It performs one `sti; hlt; cli` sequence; deep C-states are not implemented. No readiness mask or adapter is registered by the Stage 1 boot path. APIC initialization, timer/IPI delivery, scheduler idle call sites and SMP wakeup qualification remain prerequisites, not completed features.
