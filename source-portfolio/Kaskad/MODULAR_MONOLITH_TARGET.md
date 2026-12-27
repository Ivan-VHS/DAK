# Kaskad — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md`, K3 foundations and claim/proof model  
**Product boundary:** canonical K3 mathematical definitions, claims, proofs, exact computation and publications.

## Target shape

One canonical research model feeds all workbench and publication surfaces:

```text
Foundation Book
      |
Canonical Definitions + Notation
      |
Claim Ledger ↔ Proof Obligations
      |                 |
Proof Desk        Counterexample Atlas
      |                 |
      └──── Finite Lab ─┘
               |
       Evidence Receipts
               |
      Review + Publication
               |
      Workbench / CLI / Site / Export
```

The UI, generated documents and website are projections of canonical records, never independent authorities.

## Module ownership

- **Foundation Book:** axioms, assumptions, notation and dependency order.
- **Claim Ledger:** stable claim IDs, exact statements and epistemic state.
- **Proof Desk:** derivations and machine-checkable proof artifacts.
- **Finite Lab:** exact finite enumeration and bounded experiments.
- **Counterexample Atlas:** minimal counterexamples and scope boundaries.
- **Review Frontier:** open obligations and independent review.
- **Evidence Receipt:** algorithm, domain, arithmetic model, command and output hash.
- **Publication Press:** reader-facing projections of reviewed records.
- **Workbench / CLI / site:** views and workflows over the shared research services.

## Monolithization rules

1. One canonical definition and notation registry.
2. Stable IDs and dependency links for claims, proofs and computation receipts.
3. Epistemic status is mandatory and explicit: definition, conjecture, proved, refuted, conditional, finite-domain computationally verified or open.
4. Finite computation never silently promotes a general claim to proved.
5. Exact integer/rational arithmetic is distinguished from floating-point exploration.
6. All frontends use the same claim, proof and computation services.
7. Generated publications trace back to reviewed canonical records.

## Repository consolidation sequence

1. Inventory duplicate claim, definition, notation and publication sources.
2. Select canonical record schemas and one claim dependency graph.
3. Route Workbench, CLI and site through shared application services.
4. Consolidate proof and finite-computation receipts with reproducible bounds.
5. Make all publication formats deterministic projections of reviewed records.
6. Retire duplicate copies only after link integrity and publication parity tests pass.

## Acceptance gates

- Every claim has one canonical ID, statement, status and dependency set.
- Proof artifacts reference exact definition versions.
- Computation receipts state method, domain bounds and numeric model.
- Counterexamples remain linked to the claims they refute or constrain.
- Open questions stay open until proof obligations are satisfied.
- Publications can be regenerated and traced to canonical records.

## Safety of migration

Do not conflate software tests, finite enumeration and mathematical proof. Consolidation must preserve uncertainty, failed approaches and negative results.
