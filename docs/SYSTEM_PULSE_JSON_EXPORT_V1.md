# DAK System Pulse JSON Export v1

**Status:** additive C11 serializer for the existing System Pulse snapshot. The serializer is host-testable and does not collect live kernel, service or hardware observations.

## Purpose

Mora, diagnostic tools and external workbenches need one stable way to consume the System Pulse result. `dak_system_pulse_format_json_v1` exposes the existing snapshot as a compact JSON document without adding a second source of system state.

## Contract

- Wire schema: `dak.system-pulse.snapshot.v1` (`schemas/dak-system-pulse-snapshot.v1.schema.json`).
- No dynamic allocation, file I/O, syscalls, locks or device access.
- Output is locale-independent and deterministic.
- `observed_ticks` is a decimal JSON string, not a JSON number, so a JavaScript consumer cannot silently round an unsigned 64-bit value.
- `required_size` includes the trailing NUL byte.
- Calling with `output == NULL` and `output_capacity == 0` returns the required size.
- A short output buffer returns `DAK_SYSTEM_PULSE_BUFFER_TOO_SMALL` and remains byte-for-byte unchanged.
- A malformed snapshot is rejected before any output is written.
- The serializer validates count relationships and known flags before formatting; it does not assume every caller-owned struct is trustworthy.

## Example

```json
{
  "schema": "dak.system-pulse.snapshot.v1",
  "health": "degraded",
  "flags": 4,
  "observed_ticks": "18446744073709551615",
  "services": {
    "seen": 3,
    "online": 2,
    "transitioning": 0,
    "stopped": 0,
    "failed": 1,
    "quarantined": 0,
    "stale": 1,
    "required_unavailable": 0
  },
  "layers": {
    "seen": 4,
    "integrated": 3,
    "target_tested": 2,
    "hardware_qualified": 1,
    "required_unintegrated": 1
  }
}
```

## Build and test

The serializer is part of the existing `dak_system_pulse` library and the existing
`dak-system-pulse-contracts` CTest target. No new root build target is introduced.

```sh
cmake -S . -B build
cmake --build build --target dak_system_pulse dak_system_pulse_tests
ctest --test-dir build -R dak-system-pulse-contracts --output-on-failure
```

## Runtime boundary

JSON export only serializes observations already supplied to System Pulse. It does not create a live adapter, prove that a kernel or service manager is running, or elevate host-side test evidence into target or hardware qualification.
