# NEXT-10 — DAK Resource Orchestrator v1

**Task:** implement the requested resource-orchestration capabilities as a bounded C# host adapter.  
**Baseline:** DAK is Reaper-first; C11 is the low-level implementation anchor; host services remain distinct from the freestanding kernel.  
**Delivery branch:** `codex/dak-resource-orchestrator-v1`.  
**Maturity:** experimental; CI and .NET compilation remain the final validation gates.

## Known / inferred / unknown

- **Known:** repository architecture separates host code from privileged kernel mechanisms; user explicitly requested C#.
- **Known:** this execution environment has no .NET SDK, so a local C# build cannot be claimed.
- **Known:** C11 native policy source and regression executable compile locally; the regression test reports PASS.
- **Inferred:** requested functions can be delivered as a host-user-mode adapter without pretending to implement page tables, swap, raw device I/O or kernel scheduling.
- **Unknown:** production service supervisor, authenticated DABI64 peer identity, final OS-level sandbox policy and hardware telemetry are not available in this branch.

## Forecast and evidence

| # | Stage / outcome | Acceptance gate | Risk / contingency | Status |
|---:|---|---|---|---|
| 1 | Reconcile language and privilege boundaries | Read architecture, task-language and runtime rules; register C# adapter manifest | Keep C# host-only; do not add it to the kernel | Verified |
| 2 | Add native policy anchor | C11 hysteresis and worker scoring with invalid-input tests | Deterministic pure functions; no physical memory API | Verified locally |
| 3 | Implement planning, task concretization and balancing | C# .NET 8 source plus C11 P/Invoke | .NET SDK absent locally; CI must compile the adapter | Source added; CI pending |
| 4 | Implement archive, file and stream recovery | Bounded state, SHA-256 verification, confined paths and atomic replacement | Filesystem path checks still require OS-level sandbox | Source added; CI pending |
| 5 | Add capability and diagnostic contracts | Versioned adapter manifest, source map, deny-by-default grants | No privileged capabilities exposed | Added |
| 6 | Add Reaper admission policy and fixture | Resource budget, sample and capability admission checks | Reaper execution depends on available project toolchain | Added; runtime test pending |
| 7 | Add native and managed conformance tests | CTest plus .NET runner | Native test passed locally; managed runner awaits CI | Partial verification |
| 8 | Add GitHub Actions workflow | Build C11 bridge, run CTest, build .NET and run conformance | Fix any compiler, ABI or test failures before production use | Added; CI pending |
| 9 | Document operational limits and integration gaps | Explicitly distinguish host behavior from kernel and hardware capabilities | No physical SSD/HDD equivalence or direct RAM management claims | Added |
| 10 | Review and deliver branch | Inspect changed files, CI checks and PR metadata | Keep experimental until CI and service-manager gates pass | In progress |

## Execution notes

The memory-wave controller consumes ordered samples from an external telemetry provider; it does not poll hardware itself. The SSD/HDD layer provides a shared file API with explicitly selected profiles; it does not equalize physical throughput or latency. The RAM revolver is a bounded LRU cache, not a page allocator or swap manager.

A green C# conformance suite would validate only host-adapter behavior. It would not qualify a kernel memory manager, service-supervisor sandbox, DABI64 identity path, storage driver or hardware scheduler.
