# DAK System Core 55 — Reaper integration v1

**Status:** integrated contract registry and targeted policy additions. This is not a claim that all 55 subsystems are hardware-qualified or complete.

## What changed

The 55-flow source proposal has been reconciled with the existing DAK implementation instead of being copied into a parallel set of handlers. Canonical modules remain the owners of their domains:

- DAK/kernel: boot information, processor, memory, VM, threads, scheduler, atomic ordering, synchronization, IPC, syscall and DABI64 policy.
- DAK/security: capability broker, explicit grants, mandatory-access policy and trust decisions.
- DAK/drivers: device lifecycle, DMA admission and firmware-image trust gates.
- DAK/storage: path, VFS, block requests and journal policy.
- DAK/network: endpoint, IPv4, TCP, UDP and DNS policy.
- DAK/services and DAK/system: initialization, supervision, recovery, telemetry and updates.
- DAK/graphics, DAK/input and DAK/ui: framebuffer/compositor, input, session and font contracts.

DAK/system/core55_registry.rpr is the single 55-entry ownership and dependency map. Each row points to the actual Reaper module, native source anchor and evidence file where those exist. It also records an owner and a conservative maturity class. The registry has stable IDs 1–55, rejects duplicate IDs/keys, rejects invalid or forward dependencies and exposes a plan-only integration function.

## New and extended policy slices

| File | Responsibility added |
|---|---|
| DAK/kernel/console.rpr | Bounded early-console routing, interrupt-context deferral and ring backpressure. |
| DAK/storage/block.rpr | Checked block request shapes, safe adjacent-request merge rules and completion transitions. |
| DAK/drivers/firmware.rpr | Firmware signature, target, maintenance-window and rollback admission. It does not flash firmware. |
| DAK/ui/font.rpr | Font atlas limits and checked glyph rectangles before native rasterization. |
| DAK/kernel/watchdog.rpr | Heartbeat, deadlock report and bounded recovery decisions. It does not pet a hardware watchdog. |
| DAK/kernel/vm.rpr | Copy-on-write fault admission for shared, exclusive and pinned pages. |
| DAK/kernel/ipc.rpr | Process-authorized asynchronous notification admission. |
| DAK/kernel/arch/x86_64.rpr | Kernel-only, online-target and vector-range validation for IPI requests. |

The test file tests/reaper/system_core_55_tests.rpr checks the full registry, path references, dependency completeness, plan-only behavior and the new boundary cases.

## Boundaries retained

- The first-stage bootloader remains the documented Limine dependency; DAK validates its handoff but does not pretend to own a new firmware boot ROM.
- COW policy does not replace native page copying, page-table edits or TLB shootdown.
- IPI admission does not send hardware IPIs; an architecture backend must still do that.
- Firmware admission is not a flashing implementation. A separately reviewed backend, explicit maintenance window and recovery image remain required.
- Block/VFS policy does not imply a qualified persistent filesystem driver or physical storage controller.
- Network policy does not imply a qualified NIC datapath.
- A framebuffer contract does not imply a booted native Mora session or vendor GPU driver.
- Watchdog policy consumes trusted monitor observations; it does not control a hardware watchdog.
- Audio PCM remains owned by VentuSample. No audio implementation was added to DAK.
- Host tests and source-path checks do not prove a successful boot or hardware support.

## Run checks

From the repository root:

~~~sh
python -m reaper --check DAK/system/core55_registry.rpr
python -m reaper tests/reaper/system_core_55_tests.rpr
python -m reaper --check reaper-ops/platform_federation.rpr
python -m reaper reaper-ops/test_platform_federation.rpr
~~~

Then run the relevant native tests with the existing CMake build:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

A successful Reaper policy test or host C test is evidence only for that contract and host target. Hardware qualification still requires the exact boot image, firmware, architecture, device and test record.
