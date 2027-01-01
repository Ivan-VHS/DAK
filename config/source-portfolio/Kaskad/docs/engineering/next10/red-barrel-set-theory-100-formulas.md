# NEXT-10 forecast — Red Barrel Set Theory v1

**Status:** task-local research/documentation forecast  
**Branch:** `feat/red-barrel-set-theory-100-formulas`  
**Base revision:** `15dae9436c2b8702caeab9737b3f229f69adb138` (latest `main`, merged into the task branch)  
**Scope:** add an independent mathematical research note with 100 dimensionally explicit formulas and register it in Kaskad navigation.  
**Non-goal:** changing K3 axioms, positional semantics, the K3 claim registry, or executable tooling.

## Known / Inferred / Unknown

- **Known:** Kaskad requires mathematics-first documentation, explicit domains/units, distinct epistemic statuses, and separation of independent axiomatics. The repository has a dedicated independent-theory section, a documentation guide, and a research index.
- **Known:** the user's supplied model defines a planar barrel state, asymmetric handle, wavy crown, red-medium parameter, path geometry, and two calibration anchors (0_z) and (0_2).
- **Inferred:** the barrel model is an independent research track, not a consequence or extension of base-1000 K3 arithmetic.
- **Unknown:** no external literature review, independent proof review, empirical data, or computational experiment has been supplied for this theory.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect repository contract, documentation standards, applied-models catalogue, branch and current revision | Read `AGENTS.md`, `CONTRIBUTING.md`, scientific standard, index and applied-models README | If a stronger domain-specific contract appears, it takes precedence | High | Verified |
| 2 | Freeze the scope boundary: independent `\mathcal B_{red}` model; no mutation of K3 semantics | Explicit non-interference statement in the research note | Avoid using K3's (B), (k), or positional claims as barrel-model definitions | High | Verified |
| 3 | Define typed state, local geometry, units, anchors, and normalization | State/domain types, two-anchor embeddings, dimensioned step law and symbol disambiguation are in the research note | Raw `ell = theta` is dimensionally ambiguous; use `ell = L_* theta_2` with relative heading error | High | Verified |
| 4 | Derive and organize exactly 100 complete formulas in ten groups | Structural check confirms ordered unique IDs RB-001…RB-100, ten sections with ten formulas each, and display equations for all entries | Mark modeling assumptions explicitly; do not overstate derived results | High | Verified |
| 5 | Assign epistemic classes and state proof/evidence limitations | Formula labels D/M/I/H, open obligations and classical crosswalk are explicit | Do not describe the formula catalogue as 100 theorems | High | Verified |
| 6 | Add one canonical research document at `docs/RED_BARREL_SET_THEORY.md` | File includes scope, notation, assumptions, 100 equations, classical crosswalk, boundaries and open obligations | Keep the independent theory outside the K3 applied-models catalogue | High | Verified |
| 7 | Integrate links into `docs/INDEX.md`, `docs/README.md`, `README.md`, and `README.ru.md` | The independent-theory index and all reader entry points link to the single canonical source | Keep the theory document as the sole source of formula definitions | High | Verified |
| 8 | Validate formula count, section count, links, and dimensional conventions | Exact sequential count and ten-by-ten grouping verified; relative paths resolve; dimensional and notation checks completed | Structural verification is not a mathematical proof | High | Verified |
| 9 | Review the resulting diff for scope, status, notation consistency and provenance | `main...head` is ahead-only with six intended files; K3 axiom, K3 claim registry, executable code and unrelated main changes are untouched/preserved | If an equation is under-specified, downgrade it to a hypothesis or remove it | High | Verified |
| 10 | Open a focused pull request and report verified versus unverified evidence | PR #276 is open against current `main`; GitHub reports mergeable with CI workflows queued/in progress; no merge or proof approval is claimed | GitHub review is not independent academic proof review | High | Verified |

## Acceptance criteria

- Exactly 100 unique formula IDs, RB-001 through RB-100, in ten groups of ten.
- Every symbol is defined before or at first use; all dimensional couplings are coherent.
- (0_z) and (0_2) are identified through explicit embeddings into a common calibration space.
- Fundamental anchor equivalence is separated from the per-step calibration tolerance.
- The theory is linked as independent research and does not modify K3 axioms or statuses.
- Formula statuses are honest: definitions and model assumptions are not promoted to theorems.
- The Git diff and repository links are checked before the PR is reported as complete.
