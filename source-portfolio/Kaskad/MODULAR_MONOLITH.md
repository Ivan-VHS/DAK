# Kaskad — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

Kaskad is one mathematical research and computation product. Canonical definitions, assumptions, claims, proof obligations, counterexamples and computational receipts live in one authoritative research graph. Workbench, CLI, website, book and publication are projections or adapters over that graph.

## Canonical modules

1. **Foundation Book** — definitions, notation, assumptions and dependency order.
2. **Claim Ledger** — stable identifiers, exact statements, prerequisites and epistemic state.
3. **Proof Desk** — derivations, proof obligations and machine-checkable artifacts.
4. **Finite Lab** — exact finite arithmetic, enumeration and reproducible experiments.
5. **Counterexample Atlas** — minimal counterexamples and claim boundaries.
6. **Review Frontier** — unresolved obligations, independent review and provenance.
7. **Publication Press** — reader-facing views generated from reviewed canonical records.
8. **Workbench Adapters** — desktop, CLI, site, book and export.

These are cohesive modules over one record model, not separate research databases or competing calculation engines.

## Monolith rules

- Keep one canonical source for every definition, claim, proof, assumption and result.
- Store links by stable identifiers; do not duplicate canonical mathematics in UI, website or publication output.
- Preserve epistemic distinctions: proved, refuted, conditional, conjectural, finite-domain verified and open are not interchangeable.
- Keep exact integer/rational reference algorithms authoritative; accelerator implementations must cross-check deterministic vectors.
- Reaper may provide executable research tooling but does not own Kaskad's mathematical claims or proof status.
- Cross-repository references use versioned artifacts and stable IDs, never peer private source imports.

## Build and verification gate

Build the reference package and supported presentation surfaces from one canonical data model. Required checks: schema validation, dependency-cycle checks, exact arithmetic fixtures, proof-record integrity, claim-status transitions, finite-domain bounds, deterministic computation receipts and site/book generation reproducibility. A passing program test does not prove a general mathematical theorem.

## Migration sequence

1. Inventory research records, code, generated pages, data copies and publication sources.
2. Designate one canonical record for each definition, claim and proof.
3. Route Workbench, site and book outputs through the canonical model.
4. Consolidate duplicate arithmetic and query implementations behind the reference APIs.
5. Remove generated or duplicate sources only after provenance and reproducible-generation checks pass.

## Acceptance invariants

- One canonical research graph and stable identifier registry.
- Every claim exposes its epistemic status and dependencies.
- Finite computation states its domain, arithmetic model and limits.
- Generated publication surfaces never become a second source of truth.
- Research history, negative results and provenance remain traceable.
