# AETHER-PULSE native lifecycle core

This directory contains the host-testable C11 lifecycle and bounded history core for the AETHER-PULSE contract. It is a user-space library; it is not linked into the kernel and does not access hardware directly.

## What it does

- Starts only after the caller confirms an explicit user opt-in.
- Accepts four normalized aggregate metrics: CPU, memory, thermal and I/O pressure, each in the range 0–1000. A missing metric must be marked absent and carry value zero.
- Rejects stale session generations, non-monotonic sequences and timestamps, and samples faster than the configured cadence.
- Enforces a 1–60 second sampling interval (5 seconds by default).
- Keeps at most 300 samples and expires entries older than five minutes.
- Clears retained samples and invalidates old callbacks when collection stops.
- Uses caller-owned memory only; no threads, locks, sockets, persistence, provider polling or privileged operations are created. Callers must serialize API operations.

## Build and test

From the repository root, build target `dak_aether_pulse` and run CTest test `dak-aether-pulse-contracts`. To build this module independently:

```sh
cmake -S native/aether_pulse -B build/aether-pulse
cmake --build build/aether-pulse
ctest --test-dir build/aether-pulse --output-on-failure
```

## Integration boundary

A platform adapter must independently prove that each metric comes from a supported, read-only operating-system API. Unknown values remain unavailable; this library does not synthesize them. The current change does not add Windows or Android sensor adapters, cross-device sync, a Mora UI, a background service, or hardware performance claims. A user-visible application must own the opt-in action, timer/provider lifecycle, and calls to this API.
