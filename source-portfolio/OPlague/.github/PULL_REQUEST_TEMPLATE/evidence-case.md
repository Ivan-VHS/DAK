## OPlague evidence-case PR

**Branch family:** `inspect/<format>` / `evidence/<trust|snapshot|delta>` / `security/<parser|privacy>` / `report/<surface>`

**Change class:** intake / parser / device inventory / package metadata / signature evidence / candidate relation / snapshot-delta / report / UI  
**Inspection mode:** offline / local read-only / explicitly justified extension

### 1. Assurance question
What exact question can the inspector answer after this change? What remains outside its ability to conclude?

### 2. Evidence chain
- Input origin and exact object identity:
- Format/version and parser:
- Byte bounds, entry count, expanded-size and recursion limits:
- Normalized facts emitted:
- Digest and signature evidence:
- Candidate/provenance graph edges:
- Report schema/version:

### 3. Trust distinctions
- [ ] Hash identity is not described as publisher authenticity.
- [ ] Signature validity is distinct from signer trust and revocation status.
- [ ] Hardware-ID match is a candidate, not driver compatibility proof.
- [ ] Parser success is not a security verdict.
- [ ] Unsupported, malformed, stale and not-assessed remain explicit.

### 4. Non-interference and privacy
- [ ] No driver/package install, load, unload, extraction-to-execution or firmware/device write.
- [ ] Host services, registry and device configuration are unchanged.
- [ ] Archive paths cannot escape the inspection boundary.
- [ ] Serial numbers, credentials and personal identifiers are redacted from fixtures/reports.
- [ ] Network access is absent unless explicitly scoped and reviewed.

### 5. Adversarial test evidence
| Fixture | Threat or ambiguity | Expected behavior | Test/CI |
|---|---|---|---|
| Valid | | | |
| Malformed/truncated | | | |
| Oversized/archive bomb | | | |
| Traversal/symlink | | | |
| Conflicting/stale evidence | | | |
| Privacy/redaction | | | |

### 6. Conclusion and release boundary
Newly supported conclusion, known false positives, unsupported formats, recovery and downstream consumers:

### 7. Review
Exact commands/results; mark pending checks honestly. No PR may turn an evidence candidate into a compatibility or safety certificate.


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
