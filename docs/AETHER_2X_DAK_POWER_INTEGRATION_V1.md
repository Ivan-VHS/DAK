# AETHER-2X — DAK kernel power integration v1

**Status:** native C11 policy engine integrated into the x86_64 Stage 1 kernel build and boot initialization. The boot path registers no privileged platform adapter; automatic apply remains disabled. This is a real policy/control boundary, not a completed hardware power driver.

## What was integrated

- A DAK-owned kernel ABI in `kernel/include/duckos/power.h`.
- A bounded, freestanding-compatible policy manager in `kernel/power/power_manager.c`.
- Normalized CPU, memory, thermal, I/O and battery telemetry descriptors with explicit validity bits. Missing metrics stay unavailable; they are not converted to zero.
- Deterministic profile selection: thermal guard, latency-sensitive performance, low-battery survival, high-pressure eco, balanced fallback.
- Bounded software timer slack, explicitly scoped to DAK-owned software timers.
- Optional execution budgets for DAK-owned non-critical worker groups only. This never freezes or reprioritizes arbitrary user processes.
- Idle admission checks for runnable/current work, interrupt activity, locks, preemption, DMA leases, activity blockers and the next wake deadline.
- Capability-bearing platform callbacks. Policy application is opt-in or requires user confirmation; callback failure preserves the prior active state and raises a fail-safe marker.
- A pure Reaper policy contract and negative/positive policy fixtures.
- CMake and Stage 1 freestanding build integration. The boot entry initializes the policy manager with no platform backend and logs its observe-only availability.

## Explicit boundaries

The current boot image has a bootstrap CPU path only. It does not yet have a production local-APIC timer path, SMP dispatch, ACPI processor power topology, platform thermal provider or CPU idle-state backend. Consequently this change does **not** issue HLT/monitor instructions from the manager, program APIC timers, manipulate package C-states, write MSRs, or control device power.

There is no AETHER custom Ring -1 hypervisor, VM-exit IRQ gate, MSR/SMU/PMIC undervolting, machine-check-triggered voltage adjustment, PCIe L1.2 controller, NVMe write-back filter, NDIS/XDP network filter, GPU/display panel self-refresh controller or NPU predictor in this patch. Each requires its own architecture-specific, signed/qualified adapter and independent hardware tests.

The implementation deliberately rejects unsupported privileged operations rather than emulating them through guessed registers or opaque firmware mailboxes. The generic callback ABI is not proof that any adapter exists.

## Why some specification mechanisms are constrained

- IRQ coalescing cannot defer keyboard, pointer, audio, timer, storage-completion or network events based on a generic 16–250 ms window. It can break deadlines and real-time audio. DAK currently has no qualified external-interrupt routing path for a device-aware implementation.
- Automatic undervolting is not enabled. Corrected machine-check events are not a real-time stability oracle for every voltage domain; writes to undocumented or platform-varying mailboxes risk data corruption and boot failure. Vendor-supported controls must be exposed by a verified firmware/driver API with rollback.
- Blanket process freezing is not part of the kernel manager. Lock ownership, futex/IPC dependencies and device waits are not comprehensively represented in the current kernel runtime. Only DAK-owned workers can be considered by this contract.
- Write-back buffering of arbitrary filesystem writes is excluded until DAK has a crash-consistent journal, flush barriers and power-loss-protection evidence.

## Verification claims

The C11 manager source is freestanding-safe by construction and has a host-test target, including observe-only default, profile priority, invalid/missing telemetry, stale sequence rejection, owned-worker scope, callback rollback and idle admission.

The Stage 1 link now includes the manager and boot initializes it without touching hardware. No ISO/QEMU build or physical-device test was executed as part of this change. There is no measured battery-life result. The 50–62% energy reduction and 2.4–2.6x battery-life figures in the input specification remain unverified targets, not DAK performance claims.

## Next qualification stages

1. Run the full DAK CMake configure/build/CTest suite and standalone freestanding compilation.
2. Build the Stage 1 ISO and run existing BIOS/UEFI QEMU smoke tests.
3. Define ACPI/SMBIOS and CPU idle topology discovery with strict firmware-input validation.
4. Add a read-only x86_64 CPUID/MSR capability inventory through a narrowly scoped native adapter (no writes).
5. Integrate scheduler idle-entry callbacks only after timer/IPI and critical-section invariants are established.
6. Add vendor-qualified frequency/thermal adapters with explicit rollback and capability generations.
7. Add device-specific I/O and network power policy only after crash-consistency and realtime latency tests.
8. Add battery telemetry providers for target laptops and validate missing/stale data behavior.
9. Run controlled power benchmarks on declared hardware/firmware/OS workloads; report distributions and confidence intervals.
10. Consider predictive scheduling only after deterministic baselines and user-consent/privacy review.


## Adjacent kernel resource policy

The resource-pressure and subsystem-degradation manager is implemented separately in `kernel/resource/resource_manager.c` with its ABI in `kernel/include/duckos/resources.h`. It consumes frame allocator counters and emits bounded decisions in observe-only mode. It does not claim to implement reclaim, swap, scheduler quotas, filesystem writeback, network transport or hardware power control. See `docs/DAK_KERNEL_RESOURCE_AUTOMATIONS_V1.md` for its exact integration boundary.
