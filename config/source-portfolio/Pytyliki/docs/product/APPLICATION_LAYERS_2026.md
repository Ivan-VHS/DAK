# Pytyliki Workbench — Application Layers 2026

**Scope:** product expansion for the existing C11 measurement engine and Windows Workbench. This document defines target behavior; it does not claim planned screens or services are already implemented.

## Product outcome

Turn the Workbench into a complete hardware-characterization laboratory: identify a machine, choose a trustworthy measurement plan, run it safely, understand the result, compare it with compatible baselines, and produce a reproducible evidence package.

## User-facing layers

1. **Lab Home and onboarding.** First-run system check, supported-platform notice, recent workspaces, pinned runbooks, setup checklist and a clear explanation of what Pytyliki can and cannot measure.
2. **Host Atlas.** CPU topology, instruction-set capabilities, memory/cache facts, clock sources and platform provenance. Every value carries its source, unit, collection time and availability state.
3. **Runbook Designer.** Reusable benchmark plans with workload selection, warm-up, repetition count, duration and resource ceilings. Provide safe presets (quick check, thermal-neutral, memory, compute, regression) and a dry-run preview.
4. **Execution Desk.** Live phase, elapsed time, cancellation, sample validity, resource use and failure reason. A cancelled or invalid run must never be presented as a successful benchmark.
5. **Results Observatory.** Distribution view, percentiles, variance, outliers, confidence intervals where supported, and side-by-side comparison. Reject comparisons with incompatible workload versions, units, clocks or machine conditions.
6. **Baseline and Drift Vault.** Named hardware profiles, pinned reference runs, regression thresholds, annotations and provenance from every chart back to its receipt.
7. **Report Studio.** Reproducible HTML/JSON/CSV reports, portable evidence bundle, checksums and a human-readable limitations section.
8. **Preferences and support.** Profiles, units, privacy controls, accessibility, localization, self-diagnostics and a redacted support bundle.

## Domain services and records

Add explicit services for workspace lifecycle, runbook validation, execution orchestration, result normalization, compatibility checks, baseline management, report generation and evidence verification. Keep the native measurement engine authoritative for timing and statistics.

Versioned records should cover workspace, hardware profile, runbook, benchmark run, measurement series, baseline, annotation and evidence receipt. Store configuration, engine/adapter versions, clock source, warm-up policy, repetitions, units, host conditions, validity flags and output hashes.

## End-to-end workflows

- **First run:** detect host → explain coverage → save hardware profile → choose a guided plan.
- **Measure:** validate plan → show dry-run limits → execute → inspect validity → save receipt.
- **Compare:** select runs → verify compatibility → normalize only supported values → explain differences and uncertainty.
- **Share:** select report fields → redact machine/user identifiers → export bundle → verify bundle checksum.

## Product quality gates

Cancellation, timeouts and resource ceilings are tested. No benchmark runs without a valid clock source and declared measurement policy. Invalid, partial and incomparable measurements remain visibly distinct. Reports can be verified without access to the original workstation. Accessibility, keyboard operation, high-DPI rendering and reduced motion are covered. Hardware inventory and performance measurement remain diagnostic; no privileged tuning or device mutation is introduced.

**Delivery:** P0 onboarding, host provenance, runbook validation, execution state and receipt review. P1 baselines, compatible comparison, report studio and support bundle. P2 reusable profile packs, opt-in scheduling and cross-machine views where privacy and adapter contracts permit.

**Definition of complete:** a clean install can take a user from first launch through a valid, reproducible, independently verifiable measurement report, including cancellation and failure paths.