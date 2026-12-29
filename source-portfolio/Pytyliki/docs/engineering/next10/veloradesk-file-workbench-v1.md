# Pytyliki File Evidence Primitives — NEXT-10

## Outcome
Own the bounded native mechanisms required by the file-workbench family: streaming digest support, metadata snapshots and safe path/archive boundary validation. Keep current C11 sources inside their bootstrap/compatibility boundary until equivalent Pytyliki mechanisms and conformance gates exist.

## Known / Inferred / Unknown
- **Known:** Pytyliki already has a SHA-256 implementation/reference test and an atomic bounded snapshot store (16 MiB payload cap).
- **Inferred:** These primitives can support reproducible file evidence without introducing an unrelated filesystem manager.
- **Unknown:** A native Pytyliki filesystem execution API and semantic runtime for Iron Syntax v2 are not established by the current parser-only profile.

## Ten stages
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define file-evidence adapter contract and capability boundary | Existing SHA/snapshot ABI; schema and ownership review | Do not imply parser = execution | High | Ready |
| 2 | Reuse streaming SHA-256 for bounded evidence records | Existing digest vectors; multi-block vectors | Keep streaming API deterministic | High | Ready |
| 3 | Define metadata snapshot fields and validity rules | File identity adapter; malformed-record tests | Metadata may race with mutation | Medium | Predicted |
| 4 | Add path component validation to native adapter | Host-specific path rules; traversal fixtures | Unicode normalization varies by host | Medium | Predicted |
| 5 | Add archive-entry path and resource-bound validation | Archive format owner; traversal and quota fixtures | Do not extract in the parser | Medium | Predicted |
| 6 | Define directory inventory streaming interface | Bounded iterator; large-directory fixtures | Avoid full tree in RAM | Medium | Predicted |
| 7 | Port eligible support behavior into Pytyliki-native source | Versioned language/runtime semantics; parity vectors | C11 remains compatibility until parity | Low | Predicted |
| 8 | Add independent conformance against Reaper plan contract | Reaper contract release; cross-runtime vectors | Avoid circular proof | Medium | Predicted |
| 9 | Add fuzz/boundary and resource-usage gates | Stable native API; sanitizer/fuzz corpus | Keep tests offline | Medium | Predicted |
| 10 | Update migration profile and declare exact support level | Stages 1–9; verified CI evidence | No premature retirement of C ABI | High | Predicted |
