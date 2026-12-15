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
| 1 | Inspect repository policy, gaming contracts, native scheduler and build | Required before design | Source files and ownership boundary inspected | Incomplete provider evidence; keep unknowns explicit | High | Verified |
| 2 | Define P/E/standard placement and fourfold efficiency benchmark gates | Must precede implementation | Versioned semantics; no hardware-side effects | Avoid implying universal results | High | Ready |
| 3 | Add a C11 native helper with caller-sized CPU bitsets and validated energy-window math | C implementation anchor and >64 CPU support | Standalone tests cover sparse IDs above 64, malformed topology, degraded paths and frames/J | C helper is a provider primitive, not scheduler enforcement | High | Ready |
| 4 | Extend Reaper planner with separate critical/background CPU sets | Reaper owns orchestration policy | P-core set for critical roles; E/standard pool for background; stale/read-only fallback | Preserve current profile/session gates | High | Predicted |
| 5 | Update KAPI plan contract and Reaper conformance tests | Consumers must agree on placement tuple | Updated tuple shape, generation binding, degraded and observe-only cases | Keep versioned contracts explicit | High | Predicted |
| 6 | Integrate the new C11 target and test into the existing CMake/CTest graph | Make helper buildable in normal CI | Target builds with warnings; CTest registration | Full build may be host-limited | High | Predicted |
| 7 | Add benchmark protocol and operator-facing maturity notes | Quantify rather than claim | FPS/J, J/frame, p99 and 0.1%-low rules documented | No hardware sensors in current environment | High | Predicted |
| 8 | Run CI and policy engines; repair regressions | Verification gate | Passing C11, CTest and Reaper checks on branch | Remote runner availability | Medium | Predicted |
| 9 | Audit changed files, ABI, overflow and failure behavior | Prevent hidden regression | Diff review; no 64-bit mask truncation in new API; no device writes | Native hardware qualification still unavailable | High | Predicted |
| 10 | Open review PR and refresh remaining work from CI/hardware evidence | Deliver reversible reviewable change | PR link, commit and exact check outcomes; residual gaps recorded | No merge or performance claim without evidence | High | Predicted |

## Implementation invariants

- Reaper selects and explains policy; Pytyliki/native providers authenticate and enforce it; DAK owns OS integration.
- Critical render/physics/input/audio roles must never be starved. Background placement is a candidate pool, not an exclusive reservation.
- A read-only topology can produce diagnostics only. Native affinity changes require verified topology, user consent, capability grants, a before-state snapshot and restoration.
- No clock, voltage, firmware, driver, anti-cheat or host-security changes are part of this task.
- New CPU masks are caller-sized and support sparse logical IDs across the declared topology range; no single 64-bit mask is treated as the universal representation.
- Fourfold efficiency means at least 4.0× frames-per-joule under matched game quality and hardware conditions. It is a qualification target, not a current result or universal guarantee.

## Change log

- 2026-12-15: initial evidence-backed horizon created after repository reconnaissance; implementation not yet verified.
