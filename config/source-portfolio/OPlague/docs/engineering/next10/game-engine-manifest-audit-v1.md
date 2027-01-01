# NEXT-10: Game Engine Manifest Audit v1

**Scope:** OPlague OPL validation of versioned DAK game-engine subsystem metadata.  
**State:** first audit vertical slice submitted on `feature/game-engine-manifest-audit-v1`.

| Stage | Outcome / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Add a versioned subsystem manifest | JSON parses and contains exact schema ID | Status can be mistaken for implementation; use explicit maturity field | High | Ready |
| 2 | Add OPL scalar audit | `oplague.lang` compiles and runs the audit | OPL grammar is deliberately read-only | High | Implemented |
| 3 | Add negative safety regression | unsafe flag causes diagnostic | Runtime semantics must be exercised, not just parser | High | Implemented |
| 4 | CI execution | OPlague test suite passes on PR head | CI queue may delay evidence | Medium | Pending |
| 5 | Cross-repo source verification | manifest references point to actual PR/source files | Peer branch drift | Medium | Predicted |
| 6 | Extend schema validation | JSON Schema for subsystem keys and status enums | Existing OPL only inspects JSON config | Medium | Predicted |
| 7 | Add per-repo build provenance | Manifest pins source commit and test run IDs | No trusted receipts yet | Low | Predicted |
| 8 | Audit compatibility and ownership | every subsystem has one owner and maturity | architecture may change | Medium | Predicted |
| 9 | Release evidence bundle | audit JSON + artifact hashes + source pins | OPL report is not a signature | Medium | Predicted |
| 10 | Final quality review | complete PR diff, CI, docs and test evidence | pending CI | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** OPL v1 supports read-only inspection of JSON/INI and typed scalar checks. It does not execute inspected content.
- **Known:** this manifest is metadata, not a game-engine implementation.
- **Inferred:** later subsystem contracts can be added as scalar fields or separately versioned manifest files.
- **Unknown:** final runtime/backend maturity until the peer PRs and target-specific verification complete.
