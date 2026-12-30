# DAK System Pulse v1

**Status:** host-testable C11 aggregation contract. The aggregator is implemented and unit-tested; live adapters from the kernel, Service Yard, Device Fabric and Mora are not included in this slice.

## Purpose

System Pulse creates one bounded, deterministic snapshot from two existing evidence sources:

- service observations: stable service ID, generation, state, requirement flag and last transition tick;
- layer assessments: the existing `dak_layer_matrix` maturity result for each DAK layer.

The snapshot gives Mora/System Monitor one compact view of service availability, stale observations, required-layer integration, target-test evidence and physical-hardware qualification.

## Health semantics

| Health | Meaning |
|---|---|
| `healthy` | Every supplied observation satisfies the implemented gates. |
| `degraded` | Optional service unavailable, transition in progress, stale optional observation, absent service or layer data, untested target layer or missing hardware qualification. |
| `blocked` | Required service is unavailable/stale, or a required layer has not reached `integrated`. |

No observation is silently promoted. A layer only counts as target-tested or hardware-qualified when the supplied layer-matrix assessment says so. Hardware qualification is counted only for layers whose canonical profile requires physical hardware.

## Contract and bounds

- C11, fixed-size caller-owned input arrays and no dynamic allocation.
- At most 64 services and 64 layers per snapshot.
- Service IDs and generations must be nonzero; IDs must be unique in one snapshot.
- Layer IDs must exist in the canonical layer matrix and be unique in one snapshot.
- Unknown service/layer flags, invalid enum values, future timestamps, ABI-size mismatches and over-capacity input are rejected.
- On validation failure, the destination snapshot is left unchanged.
- `stale_after_ticks == 0` disables age-based stale detection.
- The aggregator is read-only: it does not start, stop, restart, quarantine, authorize or configure anything.

## Build and test

The top-level build registers the `dak_system_pulse` library and `dak-system-pulse-contracts` CTest target.

~~~sh
cmake -S . -B build
cmake --build build --target dak_system_pulse dak_system_pulse_tests
ctest --test-dir build -R dak-system-pulse-contracts --output-on-failure
~~~

## JSON wire format

`dak_system_pulse_write_json` exports a validated snapshot using the stable
`dak.system-pulse.snapshot.v1` schema. The output contains the health label,
flags, observation tick, and service/layer counters in deterministic key order.
It is suitable for a Mora/System Monitor adapter without coupling the UI to the
C structure layout.

The API uses caller-owned storage. Call it with a null buffer and zero capacity
to query the required size (including the NUL terminator), then call again with
that capacity. An undersized buffer returns `DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL`
without modifying any byte. Malformed snapshots and unknown flag bits are
rejected before serialization. No allocation, file I/O, network I/O, or live
kernel/device probing is performed.

## Runtime boundary

A successful host test proves the deterministic aggregator contract only. It does not prove that a booted kernel, scheduler, service manager or physical device is publishing live observations. Integrations must pass authenticated, generation-pinned observations from their owning subsystem and keep kernel/user-space trust boundaries intact.


## JSON export

The additive v1 serializer exposes a stable JSON wire shape for Mora and diagnostic
consumers. See [DAK System Pulse JSON Export v1](SYSTEM_PULSE_JSON_EXPORT_V1.md)
and the schema at `schemas/dak-system-pulse-snapshot.v1.schema.json`.
