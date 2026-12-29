# Kaskad — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** Kaskad  
**Primary domain:** K3 mathematical definitions, claims, proof obligations and exact finite computation  
**Architecture mode:** knowledge_system  
**Local centre:** K3 Proof Atlas

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Keep foundations, claim status, proofs, counterexamples, finite computation and publication traceable from one canonical corpus.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | adapted / mapped | formal/, research/, book/ | Canonical notation, assumptions, definitions and dependency order. |
| contracts | adapted / mapped | schemas/, formal/ | Claim records, proof states, experiment metadata and source references. |
| systems | adapted / mapped | src/, formal/, research/ | Claim graph, proof obligations and exact finite research workflows. |
| frameworks | adapted / mapped | formal/, tools/ | Reusable derivation, computation and publication conventions. |
| subroutines | adapted / mapped | src/, tools/ | Exact calculation, enumeration and reproducible report operations. |
| applications | adapted / mapped | desktop/, site/ | Research workbench and publication views where supported. |
| tools | adapted / mapped | tools/, scripts/ | Calculation, proof support and corpus validation. |
| design | adapted / mapped | design-system/, assets/ | Publication layout, notation and readable figures. |
| coordination | adapted / mapped | research/, formal/, book/ | Dependency tracking between definitions, claims, proofs and publications. |
| flagship | adapted / mapped | site/, book/ | Research book and site over canonical source material. |
| delivery | adapted / mapped | CMakeLists.txt, pyproject.toml, tests/ | Corpus validation, finite computation and publication evidence. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Reaper — incoming, candidate:** Declared research workflow and structured report contracts
- **Pytyliki — incoming, candidate:** Bounded exact arithmetic and deterministic numeric kernels with parity checks
- **Pytyliki — outgoing, candidate:** Reference vectors and numeric boundary cases
- **Ynifed — outgoing, candidate:** Decision/review references and claim-source provenance
- **SAM — incoming, candidate:** Reproducible publication-build and release-gate patterns
- **MEMENTO — incoming, candidate:** Optional reminders for open proof obligations; no task duplication
- **OPlague — incoming, not_applicable:** Device/package lifecycle records do not supply mathematical proof evidence; preserve only source provenance when relevant.
- **VentuSample — incoming, candidate:** Deterministic signal and sample vectors may serve as bounded finite-computation fixtures, never as a proof of general claims.
- **DAK — incoming, candidate:** Boot/ABI numeric boundaries may supply exact finite test cases for arithmetic claims; no kernel semantics are imported.
- **Kungen — outgoing, candidate:** Claim-source and evidence-status discipline can strengthen authored historical/technical statements in the curriculum.
## Local guardrails

- Kaskad owns mathematical definitions and claim status.
- Finite computation is not proof of a general statement.
- Never change research claims as a side effect of software migration.
- Preserve exact arithmetic, citations, finite bounds and reproducibility.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
