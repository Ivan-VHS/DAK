# Kaskad Research Asset Integrity — NEXT-10

## Outcome
Use VeloraDesk-style local inventory and comparison for research files while preserving exact source material, citations, immutable provenance and the boundary between computational evidence and proof.

## Known / Inferred / Unknown
- **Known:** Kaskad has a computational evidence envelope, provenance-bearing research observations and strict requirements that computation never changes theorem/claim status.
- **Inferred:** A separate file-integrity envelope can verify research asset identity and revisions without mutating scientific material.
- **Unknown:** Canonical asset datasets, source authentication profiles and the mapping from every research artifact to existing IDs require inventory work.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define file-integrity record separate from mathematical claims | Existing evidence schemas; valid/invalid vectors | Never reuse proof status for file hashes | High | Ready |
| 2 | Record source revision, path, size and digest | Stable identity schema; digest validation | Path is locator, not authorship proof | High | Predicted |
| 3 | Detect exact duplicate corpus assets | Inventory fixtures; byte-identical/different files | Do not merge or delete sources | High | Predicted |
| 4 | Compare research corpus revisions | Snapshot/delta fixtures; changed/added/removed cases | Preserve all source revisions | Medium | Predicted |
| 5 | Link integrity records to citation/source IDs | Existing reference registry; no dangling links | Unknown IDs remain explicit | Medium | Predicted |
| 6 | Export a reproducible asset manifest | Stable sorting and checksum vectors | No inferred authorship or truth claims | Medium | Predicted |
| 7 | Add Reaper/Pytyliki validation boundary | Versioned schema and native digest adapter | Validator is not proof | Medium | Predicted |
| 8 | Add workflow for schema and record conformance | Existing research validation CI; pass marker | Avoid third-language validators | High | Predicted |
| 9 | Review provenance retention and archival policy | Source owner review; audit of retention | Do not overwrite cited source files | Medium | Predicted |
| 10 | Publish limitations and exact reproducibility evidence | Stages 1–9; clean report | Keep theorem statuses unchanged | High | Predicted |
