# DAK performance-core scheduler integration v1

## What is integrated

The v3 workload-weighting policy is adapted to the existing bounded SMP
scheduler in `kernel/processor/scheduler.c`. It does not create a second
scheduler and does not replace the existing CPU lifecycle, affinity, priority,
deadline, critical-section or context-switch contracts.

Selection order remains:

1. runnable state and hard CPU affinity;
2. higher existing scheduler priority;
3. earlier existing deadline;
4. lower weighted virtual runtime;
5. stable round-robin by thread ID for exact ties.

The workload boost therefore applies only within a matching
priority/deadline class. New workload classification is applied through the
explicit setter while a thread is still in CREATED state; appended accounting
fields are scheduler-owned and legacy callers need not initialize them. In low-latency mode interactive and real-time
workloads receive 3x baseline weight; in throughput mode compute workloads
receive 3x baseline weight. Nice values use the same 40-entry relative weight
table as the v3 performance core. Waiting-time aging is bounded to 2x.

One scheduler timer interrupt contributes 1024 fixed-point accounting units.
This is a normalized scheduler unit, not a claim about nanoseconds or hardware
clock frequency. Existing per-thread `quantum_ticks` remains authoritative:
automatic conversion from policy nanoseconds is intentionally not performed
until DAK exposes a calibrated timer period to this scheduler.

## Build and test integration

The root CMake build owns a freestanding-compatible C11 static target
`dak_kernel_scheduler`, containing the existing scheduler and new policy
implementation. The existing scheduler tests and new policy tests are
registered with CTest.

## Current boundary / not yet active in the Stage-1 ISO

The present `boot/build-iso.sh` source graph is a Stage-1 boot/memory bring-up
image. It does not compile or initialize `kernel/processor/scheduler.c`, and
the boot entry does not yet start the SMP task scheduler. Consequently this
change integrates and tests the kernel scheduler module in DAK's source/build
system, but does not claim that the current Stage-1 ISO already schedules
runtime tasks with these policies. Activation requires a timer/APIC calibration
contract and a boot/runtime path that initializes this scheduler.

## Hardware and safety boundary

No MSR, ACPI, PCI configuration, firmware, NVMe, GPU or power-state writes are
performed. CPU topology and device capability discovery remain owned by the
existing architecture/platform adapters. No boot protocol, DABI64, driver ABI,
syscall contract, ELF layout or on-disk format is changed.
