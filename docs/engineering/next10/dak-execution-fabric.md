# DAK Execution Fabric — NEXT-10 Forecast

**Date:** 2026-12-10  
**Task:** `dak-execution-fabric-v1`  
**Baseline:** `main` at `244a565de0ecf979e5c28d64578c079a9d95aacb`  
**Execution branch:** `feat/dak-execution-fabric-v1`

## Known / Inferred / Unknown

- **Known:** DAK already has C11 kernel scheduler/invariants, DABI64, DAK-owned codegen, C17 `dak_system_runtime`, tensor shape validation, dependency ordering and an SPSC log ring.
- **Known:** Reaper owns the general language frontend/compiler; DAK owns its OS-specific ABI/backend integration.
- **Inferred:** Bounded host-side synchronization and compute primitives are the safest first reusable slice because they can be independently tested without changing boot or syscall ABI.
- **Known:** Both new libraries pass strict C17 compilation and the isolated Release+ASan/UBSan CTest configuration (2/2); the full DAK root build has not yet run in this environment.
- **Unknown:** Whether the final primitive designs will meet real SMP/IRQ latency requirements on target hardware; host tests cannot answer that.
- **Unknown:** Whether any target machine exposes a physical quantum processor. This work makes no such assumption.

## Ten-stage horizon

| # | Outcome | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Generation-tagged atomic state and bounded synchronization | Existing C17 runtime contract; needed before worker/pipeline coordination | Strict C17 tests cover stale generation, overflow, non-owner unlock, semaphore bounds and duplicate barrier arrivals | Atomics may not be lock-free on all targets; keep host-only until target qualification | High | Implemented on branch; isolated host tests green, root CI pending |
| 2 | Worker lifecycle and SPSC work queue | Stage 1 primitives; reusable for worker pools and event/poll loops | Wraparound, full/empty, ordering and invalid transition tests | SPSC misuse by multiple producers/consumers; document and enforce caller topology | High | Implemented on branch; isolated host tests green, root CI pending |
| 3 | Checked F32 vector and matrix execution | Existing tensor descriptor validation does not perform arithmetic | Numeric test vectors, capacity/shape/alias rejection and fixed traversal | Floating-point results can vary by target; no bitwise portability promise | High | Implemented on branch; isolated host tests green, root CI pending |
| 4 | Bounded state-vector quantum simulator | Uses complex math conventions; demonstrates qubit/superposition/entanglement without hardware claims | Bell-state, unitarity, normalization and deterministic measurement tests | Exponential memory growth; hard cap at 10 qubits and caller storage | Medium | Implemented on branch; isolated host tests green, root CI pending |
| 5 | Scheduler adapter for worker states | Existing `kernel/processor/scheduler.c` remains the thread owner | Contract tests map worker IDs/generations to scheduler TIDs | Avoid two competing schedulers; adapter only, no replacement | Medium | Predicted |
| 6 | IRQ/preemption/SMP lock qualification | Required before kernel-side lock use | Target-specific interrupt/preemption tests and QEMU boot evidence | Host try-lock is not a kernel lock; keep boundary separate until verified | Low | Predicted |
| 7 | Runtime service/event-loop adapter | Existing system runtime operations + new SPSC queue | Service lifecycle and event ordering CTests | Queue topology and cancellation races; add explicit ownership and shutdown rules | Medium | Predicted |
| 8 | Reaper LIR/DABI64 backend conformance expansion | DAK codegen already exists; Reaper owns frontend | Object-format and ABI conformance fixtures | Do not duplicate Reaper parser/optimizer/JIT | Medium | Predicted |
| 9 | Sandbox/hypervisor enforcement adapters | Existing policy validators only describe/validate profiles | Real kernel namespace/VM isolation evidence and negative tests | Privileged device/firmware actions require hardware-specific review | Low | Predicted |
| 10 | Full qualification and release readiness | Depends on kernel, runtime, backend and isolation milestones | Complete CI, sanitizer run, target matrix and reviewed release evidence | No release claim from host-only tests | Low | Predicted |

## Execution loop

After each stage, record the actual command and result, refresh dependencies/risks/status, and select the next ready stage. Do not mark hardware, kernel, JIT/AOT or quantum capabilities complete based on catalogue entries or host-only simulation.
