# DAK System Pulse JSON bridge v1

**Status:** deterministic, host-testable serializer for the existing System Pulse v1 snapshot.

## Purpose

Mora and System Monitor need a stable, small transport shape for the existing dak_system_pulse_snapshot_v1 contract. This bridge serializes that structure into a versioned JSON object without changing or duplicating the underlying health aggregation policy.

The schema identifier is dak.system.pulse.snapshot.v1. The payload carries the observed tick, aggregate health and flags, plus service and layer counters.

## API and guarantees

The public interface is dak/system/pulse_json.h:

- dak_system_pulse_json_encode writes a NUL-terminated JSON document into caller-owned memory.
- dak_system_pulse_json_status_name provides stable status labels.
- The encoder uses a bounded staging buffer, no heap allocation, no file/network I/O, no locale state and no external JSON library.
- It validates ABI/version, health range and counter consistency before encoding.
- On every error, both the destination buffer and written output remain unchanged.
- The reported byte count excludes the trailing NUL.

The maximum internal JSON payload is bounded by DAK_SYSTEM_PULSE_JSON_MAX_BYTES. A caller may provide a smaller output buffer; it receives buffer-too-small without a partial document.

## Build and test

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_system_pulse_json_tests --parallel
ctest --test-dir build -R dak-system-pulse-json-contracts --output-on-failure
~~~

## Runtime boundary

This component is only a serializer. It does not sample services, inspect hardware, start or stop processes, grant capabilities, control recovery or prove that a booted kernel is connected to Mora. Callers must pass a snapshot built from trusted, generation-pinned observations. Transport authentication and IPC ownership remain with the relevant user-space service.
