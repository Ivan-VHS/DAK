# NEXT-10 — DAK performance core scheduler integration

**Task:** Integrate DAK Performance Core v3 workload policy into the existing DAK bounded SMP scheduler.

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK architecture, scheduler, CMake and boot source graph | Read repository instructions, scheduler sources, tests and `boot/build-iso.sh` | Avoid assuming SMP scheduler is already in Stage-1 boot path | High | Verified |
| 2 | Define small freestanding C11 policy API | Bounded state, no hosted runtime dependency; validate policy weights | Keep v3 concepts without importing unrelated host-only code | High | Implemented |
| 3 | Attach workload class, nice and virtual runtime to thread state | Existing scheduler semantics remain valid; zero-init task remains neutral | Thread descriptor grows internally; preserve original field order | High | Implemented |
| 4 | Add mode control and workload tagging | Invalid mode/class/nice rejected; only CREATED tasks may be retagged | Prevent changing a running task's fairness history | High | Implemented |
| 5 | Integrate weighted virtual runtime into selection and timer accounting | Priority, deadline and affinity remain hard gates; verify approximate 3:1 share | Rounding/tie behavior; deterministic regression test | High | Implemented |
| 6 | Register kernel scheduler and tests in root CMake | C11 target and both scheduler/policy test suites register in CTest | Existing repository may expose latent warnings | High | Implemented |
| 7 | Add task provenance and integration documentation | Explain fixed-point ticks and boot/hardware boundaries | Prevent false claim of ×3 whole-OS acceleration | High | Implemented |
| 8 | Run GCC/Clang, CTest and sanitizer verification | Exact commands and results recorded; repair regressions | Repository is remote-only in this execution; use CI if local checkout unavailable | Medium | Pending |
| 9 | Connect timer calibration and scheduler initialization to active runtime | Runtime supplies calibrated timer period and initializes scheduler | Current Stage-1 ISO source graph does not use this scheduler | Medium | Blocked by runtime wiring |
| 10 | Benchmark QEMU and supported physical targets | Compare baseline vs policy for service share, tail latency and utilization | Results depend on hardware and workload | Low | Pending |

## Known / Inferred / Unknown

- **Known:** DAK has a bounded SMP scheduler with priority, absolute deadline, affinity, CPU lifecycle and context-switch hooks.
- **Known:** the Stage-1 ISO source graph currently does not compile or initialize the SMP scheduler.
- **Inferred:** weighted virtual runtime is the lowest-risk first integration point because it improves service share while preserving hard priority/deadline ordering.
- **Unknown:** the APIC/TSC timer calibration and active SMP runtime initialization contract. Policy code therefore accounts normalized scheduler ticks and leaves the existing quantum configuration unchanged.
- **Not claimed:** 3x whole-system speedup, measured physical latency reduction, active Stage-1 task scheduling or hardware power changes.
