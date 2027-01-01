# Modular Monolith Architecture — Kaskad

**Status:** Proposed integration baseline  
**Scope:** Kaskad research and computation environment  
**Relationship:** Complements `ARCHITECTURE.md`, the research corpus and `REPOSITORY_COMPRESSION_STANDARD.md`. Mathematical definitions and reviewed evidence remain the source of truth.

## Target shape

Kaskad is one cohesive, versioned research environment. Its mathematical corpus, exact reference algorithms and publication pipeline form one product graph; the Workbench, CLI, site and generated documents are views over that graph, not independent authorities.

```text
Foundations → Definitions → Claims → Proof Obligations
            → Proofs / Counterexamples
            → Exact Finite Computation
            → Reviewed Publication
```

This is a modular monolith of research semantics and tooling. It does not mean collapsing proofs, executable code and presentation into one undifferentiated package.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Foundation Book | Axioms, notation, conventions and dependency order | Product UI state |
| Definition Registry | Canonical definitions and stable identifiers | Duplicated prose definitions in adapters |
| Claim Ledger | Exact claims, prerequisites and epistemic status | Proof validity inferred from a passing test |
| Proof Desk | Derivations, proof artifacts and review links | Silent changes to source claims |
| Finite Lab | Exact bounded algorithms, arithmetic and experiment receipts | General theorem claims from finite samples |
| Counterexample Atlas | Minimal counterexamples and explicit scope boundaries | Unreviewed claim rewrites |
| Publication Press | Reproducible outputs projected from reviewed sources | An independent content store |
| Workbench / CLI / site | Interaction and visualization adapters | Mathematical authority or a second computation engine |

## Monolith rules

1. Each mathematical concept has one canonical record and stable identifier. UI text, tutorials and publications link to or generate from that record.
2. Claims, proofs, counterexamples and computation receipts are separate record types with explicit dependencies and statuses.
3. The reference computation core remains small, deterministic and exact where the mathematics permits. Native accelerators are adapters and must cross-check against reference vectors.
4. Integer/rational arithmetic and floating-point exploration are distinct execution modes; conversions and precision limits are explicit.
5. The Workbench, CLI, site and export tools call the same domain services and validators. No adapter may fork the claim graph or reimplement proof semantics.
6. One aggregate command orchestrates schema validation, corpus checks, claim-graph checks, tests and publication consistency. Specialized checks remain individually runnable.
7. No generic monitoring, task-management or unrelated productivity framework enters the mathematical core. Cross-project decisions are references, not imported private source.

## Migration gates

- **Inventory:** map every definition, claim, proof, algorithm, generated publication and adapter to its canonical source.
- **Canonicalize:** identify duplicate records and competing validators; resolve by stable IDs and dependency evidence, never by filename alone.
- **Integrate:** make all user surfaces projections of the same records and computation services.
- **Prove:** validate graph integrity, status transitions, exact arithmetic boundaries, deterministic receipts and publication traceability.
- **Release:** produce one reproducible Kaskad release bundle with corpus revision, algorithm versions, bounds, commands, output hashes and review state.

Finite verification must state its domain and method. Passing software tests does not prove a mathematical proposition. Open obligations and failed approaches remain preserved evidence.
