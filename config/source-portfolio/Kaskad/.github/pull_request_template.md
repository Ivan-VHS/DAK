## Kaskad scientific change dossier

**Branch family:** `research/<claim-id>` / `proof/<theorem-id>` / `vectors/<domain>` / `crosswalk/<source>` / `publication/<surface>`

**Change class:** definition / axiom / notation / claim / proof / theorem / counterexample / conjecture / computation / reference vector / crosswalk / publication  
**Epistemic class:** formal proof / exhaustive finite check / computational observation / numerical approximation / editorial only

### 1. Research question and scope
State the exact mathematical statement or research-corpus improvement. Identify the canonical document and its scope.

### 2. Claim and dependency impact
- Affected claim/definition/theorem IDs:
- Prerequisite and dependent claim IDs:
- Registry and dependency-graph updates:
- Does any theorem, proof, axiom, definition or epistemic status change? Explain.
- Crosswalks and citations affected:

### 3. Mathematical statement
Provide definitions, assumptions, notation, domains, quantifiers and formula reading in words. Do not rely on an undocumented symbol or implicit convention.

### 4. Proof and counterexample obligations
- [ ] Every proof obligation is explicit and complete.
- [ ] Lemmas and external results are cited and correctly scoped.
- [ ] Counterexamples and boundary cases are considered.
- [ ] A conjecture remains open unless a complete proof is independently reviewed.
- [ ] Computation is not presented as proof.

### 5. Computational reproducibility (when applicable)
| Item | Specification |
|---|---|
| Exact arithmetic/domain | |
| Algorithm and version | |
| Input/reference vectors | |
| Bounds and termination | |
| Precision/rounding/error | |
| Dataset/source revision and digest | |
| Reproduction command and output | |

### 6. Editorial and attribution integrity
- [ ] Canonical research text remains separate from generated presentation.
- [ ] Citation keys, authorship, licences and provenance are preserved.
- [ ] Book/site output links to the canonical source.
- [ ] No unverified recognition, novelty or equivalence claim is introduced.

### 7. Independent review and status
Reviewer evidence, unresolved objections, exact CI checks and limitations. Software CI validates structure and calculations; it does not certify a theorem.

## Design & UX review (required when a user-facing surface changes)

**Design impact:** (choose `UI` or `None`)  
**Surface(s) / affected screen(s):**  
**Evidence (screenshots, recording, test output, or justified N/A):**  

<!-- DESIGN_REVIEW_CHECKLIST:START -->
- [ ] **DR-01 Contrast and semantic color:** text, controls, overlays and status cues remain legible.
- [ ] **DR-02 Visual hierarchy and noise:** composition is clear; palette, tags and translucency stay controlled.
- [ ] **DR-03 Typography and localization:** glyphs, wrapping, numeric alignment, long content and 200% zoom are checked.
- [ ] **DR-04 Interaction and accessibility:** real controls, visible focus, keyboard order/shortcuts and 44×44 pt touch targets are checked where applicable.
- [ ] **DR-05 Product states and recovery:** loading, empty, error, disabled and success states plus safe retry/undo are covered.
- [ ] **DR-06 Motion:** Reduce Motion is respected and animation never blocks input.
- [ ] **DR-07 Responsive and performance:** supported compact/wide layouts, 16:9 4K/1080p, DPI scaling and long-content behavior are checked.
- [ ] **DR-08 Evidence and trust:** screenshots/tests or justified N/A are supplied; privacy, fallback and content provenance are checked.
<!-- DESIGN_REVIEW_CHECKLIST:END -->

See [DESIGN_REVIEW.md](../DESIGN_REVIEW.md) for the complete criteria, matrix and review protocol. For non-UI changes, set Design impact to `None` and explain briefly if the changed paths look like UI sources.
