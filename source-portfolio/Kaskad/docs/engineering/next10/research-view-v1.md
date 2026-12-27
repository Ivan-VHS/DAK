# NEXT-10 — Kaskad research workspace view v1

## Known / Inferred / Unknown

**Known**
- Kaskad has an existing mathematics-first Reaper experience shell with capabilities for foundations, theory, definitions, claims, proofs, counterexamples, computational evidence, crosswalks, review and publication.

**Boundary**
- The view is a research workflow only. Formal definitions and proofs remain source material; computational evidence is not silently promoted to proof. Kaskad is not turned into an OS or general-purpose IDE.

**Unknown**
- The native toolkit and exact renderer path exercised in every supported deployment.
- Whether platform accessibility APIs and full input routing are available on all targets.
- No pixel-level or end-to-end host integration is claimed by a semantic Reaper view model.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect research shell and evidence distinctions | Use existing page, capability and evidence-kind contracts | Research page/capability matrix and proof admission rules | Preserve mathematical source unchanged | High | Verified |
| 2 | Add research semantic view tree | Give research pages, claim graph and evidence drawer stable roles | Twelve view nodes and navigation descriptors | No OS administration surfaces | High | Implemented |
| 3 | Verify page/capability mapping | Keep research workflow isolated by capability | Reaper tests for page and principal decisions | Runtime check pending | High | Written; not run |
| 4 | Connect source corpus and definition navigation | Reuse existing research indexing | Source IDs and crosswalk links remain stable | No rewrite of proofs | Medium | Predicted |
| 5 | Connect claim graph and proof inspector | Show evidence kinds and dependencies distinctly | Fixtures for proof/computation/counterexample states | Never label computation as a proof | High | Predicted |
| 6 | Expose bounded computation previews | Use explicit plan/revision/approval gate | Stale-plan and budget-negative tests | Computation remains bounded | High | Predicted |
| 7 | Add accessibility and reading modes | Keyboard, typography and focus semantics | Accessibility checks over math content | Math rendering host unknown | Medium | Predicted |
| 8 | Add publication preview | Preserve local-first export and provenance | Export-admission tests | External transfer stays denied by default | High | Predicted |
| 9 | Run research workspace suite | Combine Reaper view and mathematical validation | Reaper checks plus source corpus suite | Numerical approximations remain labeled | Medium | Predicted |
| 10 | Publish researcher-facing maturity notes | Separate semantic view from native app support | Documented host/test evidence | Do not claim native desktop app without build evidence | High | Predicted |

## Current milestone

The local semantic view source and regression fixtures have been added to the task branch. A Reaper executable was not present in the current execution environment, so runtime checks are still pending; no test pass is claimed here. Native rendering and host event dispatch remain later integration stages.
