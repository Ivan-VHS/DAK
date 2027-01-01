# Mora Pulse v1

**Status:** bounded, host-testable C11 health aggregation and in-memory trend history. Live kernel counters, device sensors and Service Yard heartbeat transport are not connected by this module.

## Purpose

Mora Pulse gives the Mora System Monitor one compact, versioned snapshot for resource pressure and user-space service health. Providers publish samples; the core validates freshness and monotonic timestamps, applies provider-owned warning/critical thresholds, and composes an overall state.

## Contract

Public API: `include/dak/system/pulse.h`.

- CPU load, memory pressure, storage pressure and swap pressure use a normalized `0..1000` scale (permille).
- Thresholds travel with each metric sample; the core does not invent hardware-specific limits.
- Service identities are stable non-zero IDs. Providers publish `running`, `degraded` or `stopped`, last heartbeat and restart count.
- All timestamps use one monotonic clock domain. Regressing and future timestamps fail closed.
- Samples older than `stale_after_ms` become `unknown`; stale data is never silently presented as healthy.
- A stopped service is critical even when its heartbeat is old. Degraded services are warnings while fresh.
- Overall health is the worst known state. If no critical/warning state exists, stale or missing evidence yields `unknown`, not a false green state.

## Bounded trend history

The optional API in `include/dak/system/pulse_history.h` stores compact snapshots in a fixed-capacity ring of up to 120 samples. Mora can read the newest sample or walk backward by offset to populate sparklines and short-window charts.

- History stores normalized metric values/statuses, overall status, service-state counts and restart totals; it does not duplicate full service records.
- Appends require strictly increasing monotonic capture timestamps.
- When full, the ring overwrites the oldest sample and increments a saturating dropped-sample counter.
- Capacity is selected at initialization. The implementation performs no allocation, filesystem writes, syscalls or locking.
- This is an in-memory trend buffer, not persistent telemetry storage. The caller owns sampling cadence and synchronization.

## Resource and execution bounds

The aggregation core uses fixed arrays for four resource metrics and 24 service records. The history stores at most 120 compact samples. Both perform no allocation, I/O, syscalls, threading, locking or privileged work. Callers own synchronization and provider collection; snapshots must be taken from a consistent copy or while holding the caller's lock.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_mora_pulse_tests dak_mora_pulse_history_tests --parallel
ctest --test-dir build -R "dak-mora-pulse-(contracts|history)" --output-on-failure
```

## Integration boundary

This is an aggregation and in-memory history contract, not a live collector. A later integration slice must add read-only CPU/memory/storage providers, a Service Yard heartbeat adapter, capability-checked IPC to Mora and an explicit `unavailable` state when a provider is absent. It must not infer kernel or hardware support from host-side samples or mocks.
