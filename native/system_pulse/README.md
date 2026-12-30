# DAK System Pulse history

This module extends the existing `dak_system_pulse` readiness snapshot with a bounded in-memory history for Mora/System Monitor trend views.

- Stores complete validated service/layer readiness snapshots in a fixed-capacity ring of up to 120 entries.
- Supports newest-first reads, suitable for a recent readiness timeline and small health-history charts.
- Requires strictly increasing monotonic observation ticks.
- Overwrites the oldest item when full and increments a saturating dropped-sample counter.
- Rejects unknown flags, invalid health values, inconsistent aggregate counters and malformed ABI headers.
- Uses caller-owned memory only; it does not allocate, poll services, access hardware, write files or synchronize threads.

The caller selects the sample cadence and owns synchronization. The history is volatile memory, not persistent telemetry storage. It summarizes evidence already supplied to `dak_system_pulse_build`; it does not prove a booted kernel or live hardware readiness.

Build and run the focused test from the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_system_pulse_history_tests --parallel
ctest --test-dir build -R dak-system-pulse-history --output-on-failure
```
