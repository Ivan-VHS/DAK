# AETHER-2X host power control

**Shared telemetry ABI:** 0x00040200  
**Implementation:** native C11 host collector and bounded policy  
**Status:** initial safe host-side implementation; not a kernel driver or hypervisor

## Implemented

- Versioned telemetry snapshot aligned with Reaper's ReaperAetherTelemetry field layout: ABI version, structure size, monotonic timestamp, flags, valid-metric mask, package and battery power, residency counters, battery percentage and online CPU count.
- Read-only power-source and battery collection. Windows uses GetSystemPowerStatus and GetActiveProcessorCount. Linux reads /sys/class/power_supply and sysconf(_SC_NPROCESSORS_ONLN).
- Validity flags for every optional metric. Unsupported package power, C10/C6, GPU RC6 and NVMe PS4 residency remain unavailable instead of being estimated.
- Bounded policy evaluation for Balanced, Eco-2X, Ultra-Survival, Performance and Quiet. The caller supplies fresh interaction, audio/network, thermal and idle-prediction context.
- Reversible CPU affinity lease for the calling thread only, implemented through the existing processor-affinity adapter. The target CPU must be selected from fresh, trusted topology evidence; this API does not infer P-core/E-core classes. Restore must occur on the same thread.
- Read-only CLI snapshot: pytyliki-aetherctl --snapshot --json.

## Operational boundary

This code is not a Ring -1 hypervisor, kernel scheduler or device driver. It does not write MSR/PMIC registers, alter voltage or frequency, modify system-wide scheduling, freeze other processes, intercept interrupts, map physical memory, configure PCIe ASPM, or command display/NVMe/Wi-Fi power states. It does not include an NPU predictor and does not claim a 2x battery-life result.

The affinity helper is an explicit reversible operation, not an autonomous policy actuator. Callers must handle errors and restore the lease. A topology snapshot alone does not prove a CPU's power-efficiency class.

## Build and verify

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target pytyliki-aetherctl pytyliki-aether-power-tests
ctest --test-dir build -R 'aether-' --output-on-failure
build/pytyliki-aetherctl --snapshot --json
~~~

On Windows, build the same targets with the configured MSVC generator and run CTest from the build directory.

## Next qualified stages

1. Add signed, platform-specific read-only PMU and residency providers with source provenance and unit validation.
2. Add a reviewed EcoQoS or scheduler-hint adapter scoped to the current application/thread, with explicit capability, rollback and latency-SLA tests.
3. Add filesystem and network batching only behind separately tested OS adapters with durable-write, cancellation and real-time-audio bypass guarantees.
4. Treat hypervisor, firmware and voltage control as a separate security-reviewed deliverable with hardware-in-the-loop qualification.
