# Mora Pulse v1

**Status:** implemented as a bounded, host-testable C11 health-aggregation core. Live kernel counters, device sensors and Service Yard heartbeat transport are not connected by this module.

## Purpose

Mora Pulse gives the System Monitor one compact, versioned snapshot for resource pressure and user-space service health. Providers publish samples; the core validates freshness and monotonic timestamps, applies provider-owned warning/critical thresholds, and composes an overall state.

## Contract

Public API: \`include/dak/system/pulse.h\`.

- CPU load, memory pressure, storage pressure and swap pressure use a normalized \`0..1000\` scale (permille).
- Thresholds travel with each metric sample; the core does not invent hardware-specific limits.
- Service identities are stable non-zero IDs. A provider publishes \`running\`, \`degraded\` or \`stopped\`, its last heartbeat and a restart counter.
- All timestamps must use one monotonic clock domain. Regressing or future timestamps fail closed.
- Samples older than \`stale_after_ms\` become \`unknown\`; stale data is never silently presented as healthy.
- A stopped service is critical even when its last heartbeat is old. Degraded services are warnings while their heartbeat is fresh.
- Overall health is the worst known state. When no critical/warning state exists, any stale or missing evidence yields \`unknown\` rather than a false green state.

## Bounded trend history

The optional \`include/dak/system/pulse_history.h\` contract stores compact snapshots in a fixed-capacity ring of up to 120 samples. Mora can read the newest sample or walk backward by offset to populate sparklines and short-window charts.

- History stores normalized metric values/statuses, overall status, service-state counts and restart totals; it does not duplicate full service records.
- Appends require strictly increasing monotonic capture timestamps.
- When full, the ring overwrites the oldest sample and increments a saturating dropped-sample counter.
- Capacity is selected at initialization. The implementation performs no allocation, filesystem writes, syscalls or locking.
- This is an in-memory trend buffer, not persistent telemetry storage. The caller owns sampling cadence and synchronization.

## Resource and execution bounds

The aggregation core uses fixed arrays for four resource metrics and 24 service records. The trend history uses at most 120 compact samples. Both perform no allocation, I/O, syscalls, threading, locking or privileged work. Callers own synchronization and provider collection; take a snapshot from a consistent copy or while holding the caller's lock.

## Build and test

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_mora_pulse_tests dak_mora_pulse_history_tests --parallel
ctest --test-dir build -R "dak-mora-pulse-(contracts|history)" --output-on-failure
~~~

## Integration boundary

This is the aggregation and in-memory history contract, not a live collector. A later integration slice must add read-only CPU/memory/storage providers, a Service Yard heartbeat adapter, capability-checked IPC to Mora and an explicit \`unavailable\` state when a provider is absent. It must not infer kernel or hardware support from host-side samples or mock providers.
