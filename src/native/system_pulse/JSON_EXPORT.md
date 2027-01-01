# System Pulse JSON export

The JSON export is a deterministic serializer over a validated
`dak_system_pulse_snapshot_v1`. It does not collect hardware metrics or inspect
the running machine. It serializes only evidence already supplied to
`dak_system_pulse_build`.

## Guarantees

- C11 implementation with no heap allocation, I/O, locks, syscalls or hardware access.
- Validates the snapshot version, structure size, known flags, count bounds and
  consistency of service-state totals before encoding.
- Uses a two-pass writer so callers can query the exact output capacity first.
- A short destination buffer is not modified.
- Capacity includes the terminating NUL byte; output is compact and deterministic.

## Sizing and encoding

Call `dak_system_pulse_json_encode_v1(snapshot, NULL, 0, &required)` to obtain
the required capacity. The function returns
`DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL` for this sizing-only call. Then pass a
buffer of at least `required` bytes. A successful call returns
`DAK_SYSTEM_PULSE_JSON_OK`.

## Schema

Schema identifier: `dak.system-pulse.v1`.

The root fields are:

- `schema`, `version`, `health`, `flags`, `observed_ticks`;
- `services`: seen, online, transitioning, stopped, failed, quarantined,
  stale and required-unavailable counts;
- `layers`: seen, integrated, target-tested, hardware-qualified and
  required-unintegrated counts.

The aggregate-only payload is suitable for Mora/System Monitor, IPC diagnostics
and external observability tools without exporting per-service private data.

## Boundary

This module is a serializer, not a live platform collector. It does not prove a
successful native boot, running services or physical hardware support. A real
collector must obtain trusted observations through the existing service,
platform and layer contracts, then pass those observations to System Pulse.
