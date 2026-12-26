# DAK Resource Pulse v1

**Status:** implemented, host-testable C11 telemetry policy core. It complements the existing DAK System Pulse service/layer aggregator; it does not replace it. Live hardware providers and a Mora dashboard adapter are not part of v1.

## Purpose

Resource Pulse turns a caller-supplied snapshot of resource measurements into a bounded, versioned health result. It connects three existing DAK mechanisms:

- trusted platform/service providers supply measured CPU, memory, I/O and thermal counters;
- `dak_fault_guard` classifies warning conditions and returns advisory action bits;
- `dak_event_journal` records meaningful resource-health and coverage transitions.

The existing `dak_system_pulse` continues to summarize service availability and layer-integration evidence. Resource Pulse owns resource telemetry policy. A future System Monitor/Mora adapter can present both results together without mixing sensor access, service lifecycle or UI state into either policy core.

## Metric contract

Every sample carries a monotonic timestamp and an explicit `valid_metrics` bitmask. Missing metrics are unavailable, not zero and not healthy.

| Metric | Input | Default warning | Default critical |
|---|---|---:|---:|
| CPU | Busy time, 0–1000 permille | 80% | 95% |
| Memory | Available bytes / total bytes | 15% free or less | 5% free or less |
| I/O | Queue depth / queue capacity | 75% occupied | 95% occupied |
| Thermal | Provider-reported milli-degrees Celsius | 85 °C | 95 °C |

Thresholds are part of the versioned configuration and may be changed by the owning settings/provider layer. Values outside the declared ranges are rejected. Integer ratio calculations avoid overflow for large memory totals and preserve exact occupancy comparisons for small I/O queues.

The global state is `healthy`, `degraded`, `critical` or `unknown`. A partial sample with no observed warning is `unknown`, never globally `healthy`. Critical or warning conditions in the metrics that are present still surface as `critical` or `degraded`. The coverage mask remains in every result so a consumer can show exactly which providers contributed.

## Runtime behavior

`dak_resource_pulse_observe()` is a single-writer, allocation-free C11 policy call. It validates ABI size/version, reserved fields, metric ranges, timestamps and monotonic ordering before advancing its sequence.

When warning thresholds are crossed, Resource Pulse submits a warning-only observation to `dak_fault_guard` and returns its advisory action mask (for example, background throttling, cache reclamation, I/O backpressure or thermal throttling). It does **not** perform those actions. Existing capability, service and device owners remain responsible for authorization and actuation.

Resource Pulse writes a journal record on the first snapshot and when health state, warning flags or metric coverage changes. Repeated identical snapshots do not fill the journal. A full journal is reported explicitly; the new sample is still accepted and the journal's `dropped_count` records the lost transition event.

## Boundaries

- No CPU/MSR, ACPI, NVMe, SMART, filesystem, scheduler or device polling is performed here. A trusted provider supplies a snapshot.
- No kernel, driver, firmware or privileged code is generated or hot-loaded.
- No restart, throttling, memory reclaim, read-only remount or device reset is executed. Returned actions are recommendations only.
- No hosted runtime, heap allocation, thread, mutex, logging I/O or wall clock is required by the policy core.
- The instance is single-writer. Concurrent providers must serialize calls.
- The timestamp must be in the same monotonic tick domain used by the attached event journal and fault guard.
- A result is a point-in-time assessment; the provider/consumer is responsible for sampling cadence and deciding when old telemetry is stale.

## Build and test

From the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_resource_pulse_tests --parallel
ctest --test-dir build -R dak-resource-pulse --output-on-failure
```

The test target covers healthy → degraded → critical transitions, warning-policy mapping, partial coverage, coverage-change journaling, invalid samples, monotonic-time regression, journal exhaustion, very large memory totals and small I/O queue capacities.

A passing host test proves the policy library and its test fixtures, not sensor availability, native boot integration or a live Mora monitor.
