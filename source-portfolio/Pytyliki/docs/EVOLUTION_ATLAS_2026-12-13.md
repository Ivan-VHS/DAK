# Pytyliki — Silicon Trace 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![Pytyliki — Silicon Trace 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

Pytyliki remains a hardware-characterization and performance-evidence laboratory. This atlas extends Silicon Trace without turning the product into a tuning utility, driver manager or general systems toolbox. Measurement quality becomes as visible as the measured number.

**Design thesis:** Turn every benchmark into a qualified, replayable evidence receipt — never a naked score.

## Proposed capability package

### 1. Measurement Condition Gate

Add a preflight record for clock source, topology, observed affinity, power/thermal indicators when available, background load, OS/build identity and measurement permissions. Report facts; do not silently change affinity, clocks, voltage, firmware or scheduler policy.

**Acceptance direction:** Classify runs as `qualified`, `qualified_with_warnings`, `contaminated` or `inconclusive`, with structured reasons visible in CLI and Workbench.

### 2. Runbook and Statistical Receipt

Freeze workload version, compiler/toolchain, flags, warm-up, repetitions, sampling cadence, stop conditions and aggregation method. Store raw observations separately from median, spread and confidence summaries. Make outlier handling explicit and reversible.

**Acceptance direction:** A receipt can be re-evaluated from raw samples without rewriting the original measurement; every derived statistic records its method/version.

### 3. Comparable Evidence Desk

Compare only receipts with compatible workloads, units, ISA assumptions and relevant host facts. Show differences in CPU family, topology, build flags, thermal conditions and clock source before presenting an overlay.

**Acceptance direction:** Prefer `not directly comparable` over a misleading single-number ranking. Cross-host comparison is a qualified analysis, not a universal leaderboard.

### 4. Capability Provenance

Distinguish features reported by hardware, exposed by the operating system and actually used by a specific workload. Attach evidence source and confidence to every observation.

**Acceptance direction:** An advertised ISA feature is not proof that a particular binary used it.

### 5. Workbench Evidence Views

Provide Runbook editor, preflight warnings, raw-sample table, statistical summary, receipt diff and export inspector. Keep CLI and desktop as thin projections of the same C11 domain service.

**Acceptance direction:** The same receipt renders consistently in CLI summaries, JSON exports and Workbench.

## Versioned contracts to define

- `hardware-profile.v1` remains readable; incompatible additions get a new schema rather than silent field changes.
- `benchmark-run.v1` should include run ID, plan/profile digests, toolchain, clock source, warm-up/sample counts, raw-sample reference, summary method, validity and warnings.
- `measurement-observation.v1` separates raw value, unit, timestamp, source, validity and optional environmental context.
- `comparison.v1` records compatibility decision and the exact fields that made receipts comparable or incomparable.

## Verification and quality gates

1. Deterministic fake-clock tests for monotonicity, wrap handling and clock-source failure.
2. Repeated-run tests proving raw samples are preserved and aggregates are reproducible.
3. Property tests for units, checked conversions, overflow, empty samples and invalid durations.
4. Golden receipt fixtures across supported host profiles and toolchain configurations.
5. Comparability tests where one relevant host/run dimension differs.
6. Workbench/CLI parity tests for warnings, status and receipt rendering.
7. Failure tests proving unavailable telemetry yields `unknown`, not invented zeroes.

## Non-negotiable boundaries

- Read-only host discovery; no hardware tuning or privileged writes.
- Audio, DSP and music-generation logic belong only to VentuSample.
- A benchmark result is evidence about one recorded run, not a global ranking.

**Cross-repository ownership:** Reaper may consume a validated hardware profile as optional target input. Duck owns privileged hardware and kernel policy. OPlague owns driver-package analysis. Pytyliki must not duplicate their execution paths.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Freeze receipt additions and migration rules; add schema tests.
2. Implement preflight qualification and one representative CPU workload end-to-end.
3. Add receipt comparisons, CLI/Workbench parity and golden CI fixtures.

## Release readiness checklist

- [ ] Each proposed feature has an owner and bounded acceptance criterion.
- [ ] Existing canonical contracts and project terminology are reused where possible.
- [ ] No unsupported capability is described as shipped, stable or production-ready.
- [ ] Negative tests cover missing, stale, malformed and ambiguous inputs.
- [ ] The diagram matches the implementation boundary and has accessible text.
- [ ] CI, independent review, rights/licensing and release evidence are checked before public release.
- [ ] The default branch remains unchanged until review and required checks pass.

## Change policy

This atlas is additive. It does not silently replace existing architecture, licenses, API contracts, release workflows or safety policy. If an existing normative document conflicts with a proposal here, resolve the conflict explicitly and update the canonical source first.

---
*Prepared for the Pytyliki repository by the Ivan-VHS ecosystem content pass.*
