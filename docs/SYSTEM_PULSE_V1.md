# System Pulse v1

**Status:** host-testable C11 telemetry aggregation core. It does not sample hardware or claim that a native provider is connected.

## Purpose

System Pulse gives System Monitor and Mora one bounded, consistent view of subsystem-reported health. Producers publish versioned observations for components such as the kernel, memory manager, device fabric, storage, network, Service Yard and Mora.

The core is intentionally small: fixed-capacity storage, no heap allocation, no I/O, no syscalls and no implicit clock access. The caller supplies timestamps and owns synchronization.

## API

The public ABI is \`include/dak/system/pulse.h\`.

- \`dak_system_pulse_init\` initializes a registry with a freshness window.
- \`dak_system_pulse_publish\` inserts or replaces the latest sample for one component.
- \`dak_system_pulse_find\` returns a read-only pointer to a published sample.
- \`dak_system_pulse_snapshot\` derives aggregate health and per-state counts at a caller-supplied monotonic time.

Each producer supplies a stable component ID, a non-zero generation, a bounded name, a state and a monotonic timestamp. A newer generation represents a restart/replacement. Older generations are rejected, and observation timestamps must remain monotonic even across a restart.

## Aggregate rules

1. Any failed component makes the overall state \`failed\`.
2. Degraded, unavailable or stale observations make it \`degraded\`.
3. Unknown or starting components keep the state \`unknown\` until evidence is complete.
4. The state is \`healthy\` only when at least one component is present and every published component is healthy and fresh.

The summary preserves counts for every state, stale samples, and the oldest/newest observation timestamps. A stale sample remains visible in its original state count and is also counted as stale.

## Build and test

From the repository root:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_system_pulse_tests --parallel
ctest --test-dir build -R dak-system-pulse-contracts --output-on-failure
~~~

## Boundaries

System Pulse is an aggregation mechanism, not a sensor, scheduler, watchdog, capability broker or recovery controller. It cannot grant authority or infer that source code is booted. Only trusted subsystem providers should publish observations, and Mora must preserve the distinction between unavailable, stale and healthy evidence.

All calls that mutate or read a registry must be externally serialized. Producers must use the same monotonic time domain as the snapshot caller.
