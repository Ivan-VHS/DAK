# DAK System Pulse v1

**Status:** implemented host-testable C11 aggregation core and contract tests. Live adapters from the kernel, Service Yard, Device Fabric and Mora are not included. This module is not yet a live system monitor.

## Purpose

System Pulse creates one bounded, deterministic health snapshot from two evidence sources:

- service observations: stable service ID, generation, state, required/optional flag, observation tick and last transition tick;
- layer assessments: the canonical `dak_layer_matrix` assessment for each supplied DAK layer.

The result is intended for a Mora / System Monitor adapter. It reports the evidence supplied to it; it does not discover services or inspect hardware itself.

## Health semantics

| Health | Meaning |
|---|---|
| `healthy` | Every supplied service is running and fresh; supplied layers have passed target and applicable hardware gates. |
| `degraded` | Optional service is unavailable/stale, a service is transitioning, evidence is absent, a layer is not target-tested, or required physical-hardware qualification is missing. |
| `blocked` | A required service is unavailable/stale, or a required layer has not reached `integrated`. |

No observation is silently promoted. Target-tested and hardware-qualified counts are derived only from the canonical layer-matrix assessment. Hardware qualification is required only for layers whose canonical profile declares it.

## Contract and bounds

- C11, caller-owned arrays, no dynamic allocation and a maximum of 64 services and 64 layers per snapshot.
- Service IDs and generations must be nonzero; IDs must be unique in one snapshot.
- Service state, flags, ABI sizes/versions, reserved fields and timestamps are validated.
- `observed_at_tick` cannot be in the future; `last_transition_tick` cannot exceed the observation tick.
- Staleness is measured from `observed_at_tick`. `stale_after_ticks == 0` disables age-based stale detection.
- Layer IDs must exist and be unique. Submitted maturity and missing-evidence fields are recomputed from the canonical matrix and rejected if inconsistent with the evidence bits.
- On any validation error, the destination snapshot is left unchanged.
- Empty service or layer input is treated as degraded rather than silently reported healthy.
- The aggregator classifies supplied records. It cannot infer that a named service is missing unless an authoritative expected-service catalogue is supplied by a future adapter.

## Build and test

The top-level build registers `dak_system_pulse` and the `dak-system-pulse-contracts` CTest target.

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

The aggregator is read-only. It does not start, stop, restart, quarantine, authorize, configure or otherwise actuate services or hardware. Runtime integrations must provide authenticated, generation-pinned observations from their owning subsystem and preserve the kernel/user-space trust boundary.

Passing the host contract tests proves only the deterministic aggregation and validation behavior. It does not prove that a booted kernel, scheduler, service manager or physical device is publishing live observations.
