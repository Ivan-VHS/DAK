# Legacy adoption — Kaskad mathematical research

## Canonical role

Kaskad remains the mathematical research corpus and source of truth for its theories, definitions, notation, claims, proofs, counterexamples, computational evidence and publication material. Older K3 and cross-repository mathematics work is retained in its current canonical sources rather than copied into DAK, Reaper or Pytyliki as a competing theory.

## Current source of truth

- `docs/K3_CANONICAL_FOUNDATIONS_AND_ALGEBRA.md`, `docs/K3_CANONICAL_SYNTAX.md` and `docs/K3_CLAIM_REGISTRY.json` — core mathematical definitions, notation and claim IDs.
- `docs/FORMAL_EPISTEMIC_AND_PROOF_FRAMEWORK.md` — definition, conjecture, proof, counterexample, finite check and heuristic status.
- `docs/KASKAD_MATHEMATICAL_SYSTEM_ARCHITECTURE_V1.md` — ownership and traceability of mathematical objects and evidence.
- `docs/08-computational-evidence/README.md` and `src/kaskad_k3/` — reproducible computational evidence and current K3 implementation.
- `docs/K3_25_EXTENDED_MODELS_114_STAGE_*.json` and accompanying conformance/audit docs — the multi-stage extension programme, retained as staged claims and gates.
- `docs/DAK_K3_ALIGNMENT_AND_TRACEABILITY.md`, `docs/REAPER_K3_INTEGRATION.md`, `docs/PYTYLIKI_TO_K3_MATHEMATICAL_MAP.v1.json` — current cross-repo boundaries.

## Cross-repository adaptation

| Consumer | Permitted role | What remains owned by Kaskad |
|---|---|---|
| DAK | OS host packaging and traceability references | Definitions, claims, proofs and mathematical maturity |
| Reaper | Expression/policy/typed-language tooling and workbench integration | Mathematical semantics and proof obligations |
| Pytyliki | Bounded native K3 arithmetic and finite computational checks | Mathematical correctness claims and canonical vectors |
| SAM | Queue/orchestration metadata and read-only K3 project records | All theory and proof source |
| VentuSample | Explicitly sourced offline sonification of data | Mathematical meaning and evidence provenance |

## Hard epistemic boundaries

- A finite test can refute a universal claim but proves it only when the domain is finite and exhaustively specified.
- A successful build or numerical experiment is not a theorem.
- A claim registry entry is not a proof.
- A schema and a workbench design are not a running theorem prover.
- The K3 radix/arithmetic model must retain its explicit type, divisibility and non-field boundaries; do not silently import ordinary prime-adic assumptions.
- Extended models and 114-stage plans remain at the maturity level recorded by their own status artifacts. Do not promote them because they are listed in a catalogue.

All downstream integrations reference immutable claim IDs and source revisions. No consumer may create a conflicting definition under the same K3 identifier.
