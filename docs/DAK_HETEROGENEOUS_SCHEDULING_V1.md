# DAK heterogeneous CPU placement policy v1

**Status:** implemented as a host-testable native C policy module; hardware telemetry collection and live kernel dispatch integration remain separate work.

## Purpose

Modern x86 and ARM processors may expose logical CPUs with different performance and energy characteristics. DAK's processor control plane now includes a deterministic placement selector that can consume one validated telemetry sample per logical CPU and choose an eligible CPU for a workload class.

The selector is deliberately separate from the current scheduler's context-switch mechanism. It recommends a placement; it does not start APs, migrate a running thread, change CPU frequency, read thermal sensors or perform a context switch.

## Inputs and validation

Each placement request includes:

- workload intent: interactive, deadline-sensitive, throughput, background or energy-saving;
- the caller's 64-bit CPU affinity mask;
- an optional minimum capacity and maximum utilization;
- a minimum thermal headroom;
- an optional preferred CPU used only as a deterministic tie-break hint.

Each CPU sample carries the logical CPU ID, topology generation, core class, relative capacity, utilization in permille, thermal headroom in millicelsius and a positive estimated power cost.

Before selection, DAK validates the existing processor topology, complete one-sample-per-CPU coverage, unique logical IDs, generation equality, capacity and utilization bounds, the affinity mask and the request limits. Offline and draining CPUs are never selected. A sample from an older topology generation is rejected rather than silently reused.

## Selection policy

Interactive work prefers performance-class cores and favors lower current utilization. Deadline-sensitive and throughput work prefer performance-class cores and prioritize capacity. Background and energy-saving work prefer efficiency-class cores, then lower estimated power cost. All workloads enforce the caller's utilization, capacity and thermal-headroom limits. Remaining ties are resolved by thermal headroom, the optional preferred-CPU hint and finally logical CPU ID.

The policy is bounded, allocation-free, deterministic and accepts the full 64-CPU affinity width already defined by the processor-control ABI. It introduces no additional CPU-count ceiling.

## Build and tests

The module is part of the existing \`dak_processor_control\` static library. Its CTest target covers workload placement, performance/efficiency core preference, thermal exclusion, utilization limits, affinity, preferred-CPU tie-breaking, stale topology samples, duplicate telemetry, malformed values and logical CPU 63.

## Remaining integration work

This module does not yet make the freestanding Stage 1 kernel heterogeneous-core aware. The following evidence is still required before that claim is appropriate:

1. A platform adapter that reads and validates CPU capacity, topology, frequency, thermal and power telemetry on supported hardware.
2. A refreshed telemetry snapshot with a documented sampling interval and stale-data policy.
3. Integration with the actual ready-queue / dispatch path, including migration and cache-locality policy.
4. Hardware and QEMU qualification for topology discovery, hot-plug, thermal throttling and scheduler fairness.

The attached platform-modernization proposal also describes hypervisor isolation, COW storage, neural inference, advanced GPU composition, low-power standby and device hot-plug. Those capabilities are not implied by this placement module and must retain their own implementation status and evidence.
