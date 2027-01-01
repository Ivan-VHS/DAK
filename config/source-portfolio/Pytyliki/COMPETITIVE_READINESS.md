# Pytyliki — Competitive Readiness and Release Qualification

**Baseline:** 2026-12-15. This plan qualifies the documented Workbench scope; it does not claim new measurement modes are already implemented.

## Product promise

Pytyliki Workbench should let a user inspect a host, run a bounded and repeatable measurement, understand its validity, compare only compatible runs and export an evidence record. Pytyliki characterizes hardware; it does not overclock, tune firmware or silently change system settings.

## Current documented scope

The repository describes read-only processor inventory, ISA capability reporting, bounded CPU/memory/numerical workloads, repeated runs, checksums and the versioned pytyliki.report.v1 JSON envelope. The published Workbench path uses a focused native C11 adapter and a Windows x64 portable release. Historical or opt-in paths must remain clearly separated from the supported path.

## P0 — Make results trustworthy

- Include host identity, OS/build, CPU identity, logical topology, memory facts, executable version, compiler/build options, workload version, run parameters, clock source and timestamps in each receipt where available.
- Distinguish detected ISA capability from proof that an instruction was executed.
- Validate warm-up, repetition count, cancellation, timeouts, overflow and checksum behavior.
- Report sample count, units, min/median/mean/spread and validity warnings; do not collapse incompatible machines or workloads into one universal score.
- Record unavailable sensor fields as unavailable; never invent temperature, power or frequency values.
- Keep all tests bounded and make destructive/privileged tuning explicitly out of scope.

**Acceptance:** identical build, host, seed and workload configuration produce structurally comparable receipts; repeated runs expose variance; malformed and over-limit requests fail safely.

## P0 — Complete the user workflow

Qualify: launch Workbench → inspect host → select a named suite → review configuration and limits → run/cancel → inspect results and warnings → compare compatible receipts → export JSON.

The UI must distinguish no data, unsupported platform, failed probe, cancelled run and invalid comparison. A user must be able to understand why two runs are not comparable.

**Acceptance:** clean Windows x64 install and first-run walkthrough pass without a developer checkout; exported report validates against the published schema.

## P1 — Broaden evidence carefully

- Add versioned benchmark profiles with transparent workload definitions.
- Add a receipt verifier and stable schema migration policy.
- Add CPU-generation/OS compatibility fixtures and reference datasets.
- Offer CSV or human-readable export only as a view over canonical receipts.
- Add benchmark regression tests with tolerance bands and environment metadata, not brittle absolute thresholds.

## P1 — Distribution and support

Verify clean install, launch, upgrade, uninstall, offline behavior and recovery of user exports. Release assets need version, source revision, SHA-256 checksums and clear supported OS/architecture. Document the native CLI/Workbench boundary and exclude superseded GUI paths from the supported release.

## Release gate

- [ ] Host facts are source-attributed and read-only.
- [ ] Every workload has bounds, units, validity rules and cancellation behavior.
- [ ] Receipts preserve configuration and provenance.
- [ ] Comparisons reject incompatible inputs with a useful reason.
- [ ] Clean-install and first-run tests pass.
- [ ] Release artifact and checksum are verified.
- [ ] Documentation avoids universal performance rankings and unsupported hardware claims.

## Metrics

Record clean-install success, workflow completion, receipt validation rate, cancelled-run responsiveness, invalid-comparison rejection rate, test coverage by workload, and reproducibility/variance on named reference hosts. Establish numeric targets only after baseline collection.
