# NEXT-10 — Kaskad native research Workbench command deck

**Task:** formalize the existing Win32/C11 three-zone read-only Workbench as a folder-level operator contract.

## Known / Inferred / Unknown

- **Known:** Kaskad Workbench is a Windows x64 native Win32/GDI application with a source Library, central read-only Workbench and provenance/boundary Inspector.
- **Known:** only the existing `document-search` function registry action is executable, and it searches one explicitly selected file.
- **Known:** mathematical source records remain canonical; finite computations do not prove conjectures.
- **Inferred:** a folder-level command deck can improve capability discovery and clarify evidence labels without changing numerical semantics.
- **Unknown:** no additional native action, proof engine or persistent write workflow is evidenced by the current app contract.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect README, workbench implementation contract and C11 catalog APIs | Avoid duplicating or overstating behavior | Native folder, source catalog and search scope reviewed | None | High | Verified |
| 2 | Define the folder deck against the current three-zone UI | Reuse the implemented native structure | Library, Workbench and Inspector mapped | Keep document names aligned with current UI | High | Ready |
| 3 | Map canonical mathematical sources | Preserve source-of-truth hierarchy | Index, theory, syntax, registry, proof framework, development status | None | High | Predicted |
| 4 | Map the one explicit executable command | Preserve narrow action registry | document-search request/summary/error states | No recursive indexing | High | Predicted |
| 5 | Define evidence-state and provenance display | Separate source, computation and proof | Observed/Derived/Pending/Unknown labels | Do not synthesize theorem verdicts | High | Predicted |
| 6 | Specify bounded file/query and UTF-8 rules | Preserve C11 library contract | 4 MiB viewer ceiling and native search bounds documented | Do not broaden search scope | High | Predicted |
| 7 | Link the deck from the existing Workbench specification | Discoverability | Link and no contradictory claims | None | High | Predicted |
| 8 | Check links and folder paths | Avoid dead navigation | All referenced implementation paths verified | None | High | Predicted |
| 9 | Review Kaskad AGENTS scope | Preserve math-first and language rules | Documentation-only patch; no new third-language logic | None | High | Predicted |
| 10 | Review diff and docs checks | Delivery gate | Focused doc changes only | CI evidence may remain queued | High | Predicted |

## Invariants

- No mathematical definition, proof, theorem, claim status or exact arithmetic implementation changes.
- The Workbench remains read-only and explicit-file only.
- Only actions actually available in the C function registry are described as executable.
- Computational output never becomes a proof status.
