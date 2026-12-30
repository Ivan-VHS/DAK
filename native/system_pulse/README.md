# DAK System Pulse — JSON export

The JSON exporter adds a stable machine-readable representation for an already-built dak_system_pulse_snapshot_v1.

It is intended for the Mora System Monitor, diagnostics tools and test/reporting adapters. It does not collect observations, query the kernel, inspect devices or control services. The existing Pulse builder remains the read-only aggregation boundary; the exporter only formats the supplied snapshot.

## Contract

- Schema identifier: dak.system-pulse.v1.
- C11 implementation with caller-owned storage and no dynamic allocation.
- Output includes every snapshot counter, a trailing newline and a NUL terminator.
- Invalid snapshots are rejected before output is touched.
- A short output buffer is detected before copying; the caller receives the exact required capacity and the supplied buffer remains unchanged.
- The serializer is a user-space/tooling adapter because it uses the C library snprintf; it is not a freestanding kernel routine.

## Build and test

From the DAK repository root:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_system_pulse_tests dak_system_pulse_json_tests
ctest --test-dir build --output-on-failure -R dak-system-pulse
~~~

The public API is in include/dak/system/pulse_json.h and the implementation is in pulse_json.c.
