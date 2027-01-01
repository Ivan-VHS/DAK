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
