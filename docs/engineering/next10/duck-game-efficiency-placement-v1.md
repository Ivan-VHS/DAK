# Duck gaming efficiency and placement — NEXT-10

**Task:** `duck-game-efficiency-placement-v1`  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feat/duck-game-efficiency-placement-v1`  
**Goal:** establish a verifiable, hardware-aware gaming placement foundation that protects frame-critical work while moving background work to energy-efficient CPU classes, and define an honest fourfold energy-efficiency qualification target.

## Known / Inferred / Unknown

- **Known:** the Reaper game-loop service currently emits `PLAN_ONLY` requests; native KAPI execution is explicitly pending. The topology contract identifies performance, efficiency and standard cores and permits up to 1,024 CPU records.
- **Known:** the native processor-control API still contains a 64-logical-CPU limit and fixed 64-bit affinity fields. This task avoids extending that legacy mask as the only representation; the new gaming contract uses caller-sized bitsets.
- **Known:** the kernel and native desktop do not yet constitute a complete interactive gaming OS. Mora browser UI and policy tests are not hardware enforcement.
- **Inferred:** separating critical threads from background work on verified hybrid topologies can reduce scheduling interference and may lower energy per frame. The magnitude is hardware- and workload-dependent.
- **Unknown:** real kernel KAPI support, production topology provider, GPU telemetry/driver path, energy-counter availability, and comparative Windows/Linux baselines on supported hardware.

## Rolling ten-stage horizon

| # | Deliverable | Reason / dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect repository policy, gaming contracts, native scheduler and build | Required before design | Source files, Reaper grammar, topology schema and ownership boundary inspected | Hardware provider evidence remains unknown | High | Verified |
| 2 | Define P/E/standard placement and fourfold efficiency benchmark gates | Must precede implementation | Hybrid placement, matched-run frames/J and quality gates documented | Hardware-specific thresholds still need qualification | High | Verified |
| 3 | Add C11 gaming helper plus 1,024-slot kernel scheduler affinity | C implementation anchor and >64 CPU support | Source and regression cases added; standalone compile/CTest pending | Must mirror v1 schema bounds exactly | High | In progress |
| 4 | Extend Reaper and kernel scheduler with separate critical/background candidate pools | Reaper owns orchestration policy | Seven-field plan added; critical P set, E/standard background pool, observe-only and degraded fallbacks | Reaper engine verification pending | High | In progress |
| 5 | Update KAPI plan contract and Reaper conformance tests | Consumers must agree on placement tuple | KAPI plan carries both pools and checks topology generation; policy test extended | Reference engine and VM runs pending | High | In progress |
| 6 | Integrate gaming helper and kernel scheduler C11 tests into the root CMake/CTest graph | Make helper buildable in normal CI | `native/gaming` and `kernel/processor` targets registered in root CMake; both CTest suites are selected by focused workflow | Build result not yet available | High | In progress |
| 7 | Add benchmark protocol and operator-facing maturity notes | Quantify rather than claim | Fourfold frames/J target, matched-run design, frame quality gates, current maturity and 65,535 topology ID limit documented | No hardware sensors in this environment | High | In progress |
| 8 | Run CI and policy engines; repair regressions | Verification gate | Focused GitHub Actions run queued for both C11 suites and Reaper reference/VM checks | Runner has not returned execution results | Medium | In progress |
| 9 | Audit changed files, ABI, overflow and failure behavior | Prevent hidden regression | Kernel affinity hot paths use compact-slot masks and sorted raw-ID mapping; no device writes or KAPI mutation; full review/CI required | Full static and runtime checks pending | High | Predicted |
| 10 | Open review PR and refresh remaining work from CI/hardware evidence | Deliver reversible reviewable change | PR and exact CI status; residual provider/kernel/hardware work recorded | No merge or performance claim without evidence | High | Predicted |

## Implementation invariants

- Reaper selects and explains policy; Pytyliki/native providers authenticate and enforce it; DAK owns OS integration.
- Critical render/physics/input/audio roles must never be starved. Background placement is a candidate pool, not an exclusive reservation.
- A read-only topology can produce diagnostics only. Native affinity changes require verified topology, user consent, capability grants, a before-state snapshot and restoration.
- No clock, voltage, firmware, driver, anti-cheat or host-security changes are part of this task.
- New CPU masks are caller-sized and support sparse logical IDs across the declared topology range; no single 64-bit mask is treated as the universal representation.
- Fourfold efficiency means at least 4.0× frames-per-joule under matched game quality and hardware conditions. It is a qualification target, not a current result or universal guarantee.

## Change log

- 2026-12-15: created a branch-local C11 topology/energy primitive, hybrid Reaper CPU pools, seven-field KAPI plan, 1,024-slot/16-word kernel scheduler affinity with sparse logical-ID mapping, scheduler tests, root CMake/CTest registration, CI workflow and qualification documentation. Execution checks remain pending; no hardware benchmark has run.
