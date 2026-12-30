# Modular Monolith Architecture — Pytyliki

**Status:** Proposed integration baseline  
**Scope:** Hardware characterization and performance-evidence laboratory  
**Relationship:** Complements `ARCHITECTURE.md`, the native C11 core and existing conformance/quality contracts.

## Target shape

Pytyliki is one offline-capable, headless-first measurement product. Its portable C11 measurement core is the single authority for validated plans, bounded workloads, metrics and receipts. Host discovery, CLI, optional desktop UI and export are adapters around that core.

```text
Host Snapshot → Capability Profile → Measurement Plan
              → Bounded Workload → Evidence Receipt
              → Compatible Comparison
```

The monolith is one cohesive product and one measurement model. Platform probes may remain isolated behind OS adapters; they must not fork measurement semantics.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Atlas | Stable CPU topology, ISA, cache and platform facts | Benchmark conclusions |
| Probe | Short-lived, source-attributed observations | Persistent policy or device mutation |
| Gauge | Portable C11 measurement primitives and checked units | UI, package management or arbitrary host control |
| Runbook | Versioned workloads, warm-up, repetition, affinity and stop policy | Hidden runtime defaults |
| Receipt | Inputs, host profile, version, validity and results | Unsupported derived claims |
| Compare | Statistical comparison of compatible receipts | Leaderboards across incompatible workloads |
| CLI / Workbench | Plan authoring, run orchestration and review | An alternate measurement engine |

## Monolith rules

1. Measurement semantics live in one portable native core. Language bindings and presentation layers call it; they do not reproduce formulas or validity logic.
2. Runs consume an immutable host snapshot and explicit plan. All units, dimensions, memory sizes, durations, repetitions and sample counts are checked and bounded.
3. The tool stays useful offline and headless. UI and platform integrations are optional adapters.
4. Keep detection, measurement and interpretation separate. Raw observations remain distinct from derived statistics.
5. Unknown hardware facts remain unknown. Inconclusive runs and rejected samples are valid outcomes, not coerced scores.
6. Preserve the repository's no-audio boundary: audio/DSP modules belong only in VentuSample. Pytyliki is not an operating system, compiler or privileged device controller.
7. One aggregate build/test command orchestrates native unit tests, conformance, fuzz targets, platform-adapter checks and packaging. Specialized checks remain individually available.

## Migration gates

- **Inventory:** map every hardware probe, metric, workload, adapter, receipt schema and benchmark fixture.
- **Canonicalize:** select one implementation for each metric and one schema/version for each receipt type.
- **Integrate:** move all callers to the same C11 core and make optional platforms explicit adapters.
- **Prove:** run deterministic fixtures, malformed-plan tests, bounds/cancellation checks, fuzzing and cross-host compatibility validation.
- **Release:** package one Pytyliki version with toolchain, build profile, host facts, runbook, receipt format and verification evidence.

Scores are meaningful only with compatible workloads and host evidence. A benchmark is not a hardware capability guarantee.
