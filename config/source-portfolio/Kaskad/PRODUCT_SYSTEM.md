# Product System

## Product identity and main application

**Kaskad** is a formal mathematical research and computation environment for the K3 positional system. **Kaskad Workbench** is the main application, with the existing desktop entry at `desktop/kaskad_desktop.py`.

## Complete stack

```text
Kaskad Workbench — research home, calculator, evidence, publication
  ├─ K3 Calculator
  ├─ Foundation Book / notation browser
  ├─ Claim Ledger / Proof Desk
  ├─ Finite Lab and Counterexample Atlas
  └─ Publication Press
Application services — project, claim, proof and computation workflows
Mathematical frameworks — canonical K3 values, exact arithmetic, invariants
Research modules — definitions, claims, obligations and finite experiments
Persistence — versioned records, source references and computation receipts
Adapters — desktop UI, CLI, documents and conformance tests
Helper tools — corpus validator, finite enumerator, proof receipt checker
```

## Evidence and design discipline

Every claim is labelled definition, conjecture, proved, refuted, conditional, finite computational verification or open. Finite enumeration does not prove a general theorem. Receipts record algorithm, bounds, arithmetic model, command and output hash. Use the shared Ivan-VHS black / white / yellow visual system while keeping exact notation and evidence status semantically distinct.

## Completion gates

Arithmetic needs exact boundary and round-trip tests; claims need dependency/status records; computation needs reproducible bounds; publication must trace to reviewed sources.

## Application access and writable research

Kaskad Workbench is a **read/write research application**. Users MUST be able to create research workspaces, drafts, conjectures, claim records, computation jobs, experiment receipts, annotations and publication exports. Canonical mathematical definitions, proof provenance and reviewed source records retain explicit revision/authority controls; user-owned drafts and proposed changes provide the writable surface without silently rewriting accepted results. Finite computation evidence remains distinct from proof.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.