# Kaskad — System Core

**Kaskad** is a formal mathematical research and computation environment for the K3 positional system. **Kaskad Workbench** is the primary desktop surface; canonical mathematics and evidence live in versioned research records, not in the UI or website.

## One research graph

```text
Foundations → Definitions → Claims → Proof Obligations
            → Proofs / Counterexamples
            → Reproducible finite computation → Publication
```

## Compact domain model

| Core record or service | Single responsibility |
|---|---|
| **Foundation Book** | Canonical notation, assumptions, definitions and dependency order. |
| **Claim Ledger** | Stable IDs, exact statements, prerequisites and epistemic state. |
| **Proof Desk** | Human-readable derivations and machine-checkable proof artifacts. |
| **Finite Lab** | Exact finite enumeration, arithmetic and experiments. |
| **Counterexample Atlas** | Minimal counterexamples and explicit claim boundaries. |
| **Review Frontier** | Open obligations, independent review and unresolved steps. |
| **Publication Press** | Reader-facing documents projected from reviewed source records. |
| **Workbench / CLI / site** | Different views of the same canonical records, not separate sources of truth. |

## Evidence and computation

Every claim has exactly one visible status: definition, conjecture, proved, refuted, conditional, computationally verified within a stated finite domain, or open. Finite enumeration does not prove a general theorem; passing tests verifies program behavior, not a mathematical proposition. Proof records cite their definitions and dependencies. Computation receipts retain algorithm version, domain bounds, arithmetic model, seed where applicable, command and output hash. Failed approaches and negative results remain traceable evidence.

Keep the reference implementation exact and small. Integer/rational exactness must be distinguished from floating-point exploration. Native accelerators are cross-checked against deterministic reference vectors. Every result states its method and limits.

## Product and ownership

Workbench combines K3 calculation, notation inspection, claim/proof review, finite experiments, counterexamples and publication. Services manage claims, proofs and computation; adapters provide desktop, CLI, site, documents and conformance checks. **Kaskad owns K3 definitions, claim semantics, proof records, exact finite algorithms and publications.** Reaper may provide executable research tooling; Ynifed may reference decisions/reviews, but neither replaces Kaskad's mathematical authority. No generic productivity or monitoring layer belongs in the mathematical core.

## Verification and invariants

Run the repository's package, corpus and claim-graph validators alongside tests. Arithmetic requires exact boundary and round-trip fixtures; claims require dependency/status records; computation requires reproducible bounds; publications must trace to reviewed sources.

- Definitions have one canonical source.
- Claims never lose epistemic status or proof dependencies.
- Computational bounds and numeric model are explicit.
- Open questions remain open until proof obligations are met.


## Unified research-monolith realization contract

Kaskad is one authoritative mathematical research corpus and one coherent Workbench experience. Its monolith is the canonical research graph—foundations, definitions, claims, proofs, counterexamples, finite-computation evidence and publication—not a mandate to turn scientific material into one executable or one mutable database.

- Keep each mathematical statement, proof, source citation, epistemic status and evidence record canonical exactly once. Workbench, CLI, search and publication surfaces are projections over those records.
- Preserve domain boundaries between mathematical source material, proof/evidence review, exact finite computation and presentation. A finite computation never silently promotes a conjecture to a theorem.
- Optional Reaper/Pytyliki support remains an adapter layer with versioned contracts; it must not own or rewrite axioms, proofs, theorem statements, notation or claim status.
- Compose native support through the existing root CMake graph. The supported calculators and search/workbench modules share canonical records and exact reference vectors rather than maintaining independent research state.
- Consolidate source records or tools only after identifier/link/provenance checks, exact-arithmetic fixtures, proof-review checks and generated-publication parity pass.

A unification change is complete only when every reader-facing surface resolves to the same versioned research source and every computational result retains its bounded domain, precision and evidence status.
