# Kaskad — Competitive Readiness and Research Qualification

**Baseline:** 2026-12-15. This plan distinguishes exact finite computation from mathematical proof and does not promote computational evidence into a theorem.

## Product promise

Kaskad Workbench should let a researcher explore the K3 positional system, perform exact finite operations, run bounded experiments, inspect counterexamples and publish claims with traceable evidence. The canonical research records—not the website or a presentation—remain the source of truth.

## Current documented scope

The repository describes a Python reference implementation for finite K3 parsing, formatting, normalization, exact integer arithmetic, comparison and serialization; exact rational finite-measure operations; native C utilities; a desktop research workbench; a static website; and structured records for definitions, claims, proof obligations, counterexamples and computation. Continuous integrals and floating-point approximations are outside the exact finite API.

## P0 — Protect mathematical semantics

- Publish canonical definitions for radix, coefficient bounds, separators, normalization, zero handling and serialization.
- Test parse/format round trips, leading and internal zero groups, maximum coefficient, negative/large values, malformed separators and overflow boundaries.
- Differentially compare Python and native implementations on shared generated fixtures.
- Keep integer and rational exactness explicit; reject silent floating-point conversion in exact APIs.
- Version schemas and preserve old records through deterministic migrations.

**Acceptance:** identical fixtures produce identical canonical values across supported implementations; every mismatch fails CI with a minimized reproducible case.

## P0 — Make evidence status impossible to misread

Every research statement must be classified as one of: definition, conjecture, proved, refuted, conditional, finite computational verification or open. Record assumptions, dependencies, proof obligations, reviewer/source, computation bounds and the exact algorithm used.

Finite enumeration proves only the examined finite domain. A hash is an integrity identifier, not a proof or a digital signature. The interface and exported publication must display the evidence status next to each claim.

## P1 — Complete the researcher workflow

Qualify: open a research workspace → inspect notation → calculate exact values → run a bounded experiment → inspect counterexamples → classify a claim → export a reproducible receipt/publication. The Workbench must distinguish missing source, invalid notation, resource-limit termination, empty search, finite verification and reviewed proof.

Receipts should record algorithm/version, arithmetic model, bounds, input, command, environment and output hash. Add a verifier that recomputes receipts where possible.

## P1 — Publish responsibly

- Every published claim links to its canonical record and cited sources.
- Mark unreviewed, conditional and open results clearly.
- Separate historical context from authorial definitions and hypotheses.
- Include a limitations page for finite experiments and exact arithmetic boundaries.
- Add keyboard, screen-reader, notation rendering and export checks to the Workbench/site release tests.

## Release gate

- [ ] Canonical K3 operations pass boundary and round-trip tests.
- [ ] Python/native conformance is measured on shared fixtures.
- [ ] Every claim has a visible evidence status and source/assumption trail.
- [ ] Finite computational results disclose bounds and method.
- [ ] Receipt verification is reproducible.
- [ ] Clean install and first research workflow pass.
- [ ] Public materials do not imply proof where only computation exists.

## Metrics

Track arithmetic conformance, receipt recomputation rate, percentage of claims with complete provenance, counterexample reproduction rate, first-workflow completion and accessibility defects. Do not use the number of conjectures or generated pages as a measure of mathematical progress.
