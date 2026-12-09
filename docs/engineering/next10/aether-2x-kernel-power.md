# AETHER-2X kernel power — NEXT-10 execution forecast

## Outcome

Integrate a safe, testable OS-level power policy foundation into DAK. Preserve the boot path and driver ABI. Hardware writes remain unavailable until a specific adapter is qualified.

## Evidence-backed horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---|---|---|---|---|
| 1 | Inspect DAK kernel, build graph, power contracts and hardware boundary | Existing scheduler, processor control plane, boot script and AETHER-PULSE separation inspected | Existing architecture confirmed / High | Verified |
| 2 | Add freestanding C11 power-manager ABI and implementation | Strict compiler build, fixed-size descriptors, missing-metric and stale-sequence checks | Single-writer serialization is caller-owned / High | Implemented; standalone verification pending |
| 3 | Add power-manager regression suite | Profile priority, adapter denial, fail-safe, idle and ownership tests | Host tests do not prove hardware behavior / High | Implemented; run pending |
| 4 | Integrate manager in CMake and freestanding image | Dedicated CMake target/test and explicit compile/link object graph | Link graph must remain synchronized / High | Implemented; full build pending |
| 5 | Initialize safely during Stage 1 boot | Init with no adapter, automatic apply off, honest serial status | No actual power changes during boot / High | Implemented; QEMU pending |
| 6 | Add pure Reaper policy contract and fixtures | No privileged functions; policy tests validate all bounds and deny paths | Reaper CI availability / Medium | Implemented; interpreter run pending |
| 7 | Publish subsystem ownership and limitations | Explicit distinction between policy core and hardware backend | Prevent overstated capabilities / High | Implemented |
| 8 | Add firmware topology and read-only provider inventory | Validated ACPI/SMBIOS tables and CPUID evidence; no register writes | Firmware diversity / Medium | Predicted |
| 9 | Add scheduler idle entry and platform backend | APIC timer/IPI, per-CPU state, lock/DMA quiescence, QEMU and target tests | Current boot supports BSP-only / Low | Predicted |
| 10 | Qualify frequency/thermal/I/O adapters and benchmark | Vendor-supported interfaces, rollback, fault injection and repeatable energy tests | Laptop/vendor variance / Low | Predicted |

## Known / inferred / unknown

**Known:** DAK has an x86_64 Stage 1 boot entry, freestanding C11 build script, bounded scheduler and processor-control capability contracts. The current boot entry does not operate a production SMP scheduler or timer/IPI path. AETHER-PULSE is a separate observe-only companion policy.

**Inferred:** a small single-writer power policy module can be boot-initialized without making hardware changes, provided the platform callback set is absent and automatic application is disabled.

**Unknown:** availability of ACPI C-state topology, package/thermal counters, vendor power-control interfaces, device-specific low-power modes and battery sensor accuracy on target hardware.

## Execution record

- Branch: `feature/aether-2x-kernel-power`
- Native implementation files and integration edits are present on the working branch.
- Standalone compiler, full CMake, Reaper interpreter, ISO and QEMU checks must be recorded after actually running them.
- No physical hardware adapter or battery benchmark is claimed complete.
