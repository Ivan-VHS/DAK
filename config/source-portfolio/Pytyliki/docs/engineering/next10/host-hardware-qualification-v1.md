# Host Hardware Qualification v1 — NEXT-10

**Repository:** `Ivan-VHS/Pytyliki`  
**Primary workstream:** Hardware & Native Engineering  
**Primary language:** C11  
**Task:** `host-hardware-qualification-v1`  
**Branch:** `feat/host-hardware-qualification-v1`

## Outcome

Add a repeatable native qualification command that performs bounded work on the current host CPU, allocates process-owned memory, writes deterministic patterns, reads every byte back, verifies the result, records provenance fields, and optionally leases CPU affinity for the calling thread with mandatory restoration.

This is a real host workload, not a physical DIMM certification, a kernel driver, a firmware utility or a general physical-device backend.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Route task and inspect current processor, memory, affinity and build contracts | Required before touching native ABI or hardware policy | Workstream map, router, feature matrix, source and tests inspected | Existing modules may cover more than README says | High | Verified |
| 2 | Define bounded host workload and side-effect boundary | Prevent accidental escalation from host tests into device writes | Config limits, memory ownership, affinity scope and explicit exclusions in API/docs | Host load can affect responsiveness; defaults kept modest | High | Verified |
| 3 | Implement C11 qualification API | Single reusable entry point for CLI and tests | Profile, active benchmark, heap-memory write/readback, cleanup and stable result state | Allocation or host API can fail; errors remain explicit | High | In progress |
| 4 | Add regression tests | Prove successful workload, invalid bounds and rejected CPU id | CTest executable passes on supported host | Scheduling noise affects timing, so tests assert correctness, not speed | High | Ready |
| 5 | Add CLI and machine-readable evidence | Make the workload directly runnable on real host hardware | Strict argument validation, JSON result, non-zero exit on failure | Output must remain valid on all failure paths | High | Ready |
| 6 | Integrate CMake and CI | Make command and tests part of the supported build | Release and sanitizer workflow build/test target | Platform-specific affinity may vary; no affinity test needs privileges | Medium | Ready |
| 7 | Publish operator documentation and feature-matrix status | Avoid overstating the claim | Exact commands, limits, touched resources and explicit non-goals | Memory test is cache-visible host memory, not DIMM diagnostics | High | Ready |
| 8 | Run CI and inspect the resulting revision | Establish actual Linux CI evidence | GitHub Actions result for this branch/PR | Network or CI permissions may block; report exact state | Medium | Predicted |
| 9 | Add target-specific provider only after hardware is named | Physical operations need stable device identity and recovery model | Named CPU/board/device, vendor docs, capability policy, tests and rollback | Unknown hardware/firmware can brick devices; retain read-only discovery | Low | Predicted |
| 10 | Integrate DAK only through a versioned OS boundary | DAK owns kernel enforcement; Pytyliki owns bounded mechanism | Versioned ABI, kernel-side tests, emulator boot and hardware-specific test evidence | Existing DAK has no complete device model/driver loader | Medium | Predicted |

## Known / Inferred / Unknown

### Known
- Pytyliki already has C11 processor discovery, bounded CPU/memory/matrix benchmarks and reversible current-thread affinity APIs.
- The low-level MMIO/DMA/IRQ contract currently has a fake/test backend; it is not a physical device driver.
- DAK's x86-64 kernel is early bring-up and does not yet ship a general device model or driver loader.

### Inferred
- An executable host workload and per-byte readback test are the safest next step that turns existing processor foundations into a repeatable operational check.
- A temporary affinity lease can improve workload reproducibility when the OS permits the selected CPU.

### Unknown
- The physical CPU, motherboard, firmware version, PCI devices, sensors, memory configuration and available hardware documentation on the target user's machine.
- Whether the user's eventual goal requires DAK kernel drivers, Windows device management, firmware work, or only host-level processor/measurement tooling.

## Safety and evidence contract

- Host CPU work and process-owned heap-memory writes are intentional and bounded.
- Optional affinity changes only the calling thread and must be restored before the command returns.
- No writes to persistent host settings, MMIO, DMA descriptors, firmware, MSRs, voltage or frequency registers.
- A passing run proves only the exact host, build, parameters and execution that produced the report.
- This task does not certify physical RAM, thermal stability, overclocking, ECC, PCIe links or any device.
