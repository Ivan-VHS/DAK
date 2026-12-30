# Kaskad — K3 Proof Atlas 2026

> **Status:** design/content proposal dated 2026-12-13. This document does not claim the proposed capabilities are already implemented or released.

![Kaskad — K3 Proof Atlas 2026](EVOLUTION_ATLAS_2026-12-13.svg)

## Purpose and decision

Kaskad remains a mathematical research environment for the K3 positional system. The next improvement is traceability across the theory catalogue: readers and maintainers should distinguish definitions, conjectures, proofs, counterexamples, conditional results and finite computational observations.

**Design thesis:** Keep mathematical truth, computational evidence and editorial explanation visibly separate.

## Proposed capability package

### 1. Claim Ledger and Dependency Graph

Assign stable claim IDs and store exact statement, domain, definitions used, assumptions, dependency claims, status, author/reviewer and revision. Model `depends_on`, `strengthens`, `specializes`, `contradicts` and `supersedes` as distinct edge types.

**Acceptance direction:** A claim cannot inherit proved status from a dependency or nearby computational experiment.

### 2. Proof Desk and Review Frontier

Separate informal derivation, formal proof artifact, independent review and editorial exposition. Require every proof to cite exact definitions and earlier lemmas and list unresolved obligations.

**Acceptance direction:** A proof draft remains a draft until obligations are discharged and review status is recorded.

### 3. Finite Lab Receipts

Record algorithm version, arithmetic model, domain limits, enumeration order, assumptions, result hash and reproduction command. Mark finite verification with exact bounds; never promote it to a general theorem.

**Acceptance direction:** A finite sweep supports only the stated finite domain.

### 4. Counterexample Atlas

Store minimal failing inputs, affected claim/assumptions, shrink procedure and exact reproduction record. Link refuted or corrected claims rather than deleting their history.

**Acceptance direction:** A counterexample to a conditional or misstated claim identifies the missing hypothesis.

### 5. Publication Press

Generate chapter tables, claim-status notes, diagrams and appendices from canonical data. Require a build receipt with source revision and generated artifact hashes.

**Acceptance direction:** The website and PDF are presentation outputs, not the primary source of mathematical truth.

## Versioned contracts to define

- `k3.claim.v1` stores claim identity, exact proposition, domain, assumptions, dependency references and epistemic status.
- `k3.proof-record.v1` separates derivation, formal artifact, checker version, reviewer and unresolved obligations.
- `k3.computation-receipt.v1` records algorithm, exact bounds, arithmetic mode, reproduction command and result digest.
- `k3.counterexample.v1` preserves a minimal witness, shrink strategy and affected claim/assumption references.
- `k3.publication-build.v1` links generated outputs to a source revision and canonical claim set.

## Verification and quality gates

1. Schema validation for claim, proof and computation receipts.
2. Graph checks for missing dependencies, forbidden cycles and stale references.
3. Golden finite computations using exact integer/rational arithmetic where specified.
4. Metamorphic tests for arithmetic identities and representation round-trips.
5. Counterexample replay tests and shrinker determinism.
6. Publication tests ensuring status labels and assumptions match canonical records.
7. Independent review checklist for every claim promoted to `proved`.

## Non-negotiable boundaries

- Do not infer a theorem from passing code or finite search.
- Keep assumptions, domains and exceptional cases adjacent to every statement.
- Never edit historical evidence silently; supersede it with a linked revision.

**Cross-repository ownership:** Kaskad owns mathematical definitions, claims and proof status. Other repositories may consume a result only as a versioned, scoped artifact and must not rewrite its epistemic status.

## Visual and product surfaces

The companion SVG is an architectural map for documentation, release notes and review discussion. It is deliberately labeled as a proposal. Before publishing product screenshots or feature claims, replace conceptual elements with captures from a verified build. Keep diagrams accessible, version-controlled and consistent with source contracts.

Recommended follow-on visual set:
- component map showing ownership and data flow;
- state-machine view for the primary lifecycle;
- diagnostic/evidence example with realistic values;
- storyboard for the main desktop/CLI workflow;
- verification map showing which claims are actually covered.

## Delivery sequence

1. Normalize claim status and source references in a bounded subset.
2. Add receipt-driven finite computation and counterexample replay.
3. Generate one publication slice directly from reviewed canonical data.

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
*Prepared for the Kaskad repository by the Ivan-VHS ecosystem content pass.*
