# NEXT-10 — Kaskad exact arithmetic and independent evidence

## Known / Inferred / Unknown

- **Known:** Kaskad has a canonical base-1000 K3 syntax and exact arithmetic implementation; Kaskad must keep axioms, claims, proofs and provenance stable.
- **Known:** Reaper/Pytyliki may provide independent executable validators, but computation never substitutes for mathematical proof.
- **Inferred:** a Reaper-authored coefficient-vector implementation can be compared differentially with the existing K3 reference.
- **Unknown:** the new implementation has not yet been executed against the Python reference corpus or an independent Pytyliki checker.

## Ten stages

| # | Stage / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect K3 canonical grammar, radix conventions, arithmetic and research safeguards | Base-1000 ordering and terminal separator verified | Do not alter axioms/proofs or notation | High | Verified |
| 2 | Define a bounded coefficient-vector representation | Coefficients are 0..999, least-significant first | Integer overflow; never fold whole values into host ints | High | Verified |
| 3 | Implement parse/format and exact add/subtract/multiply | Canonical words and carry/borrow fixtures | Reaper integer width; only bounded per-digit operations | Medium | In progress |
| 4 | Add positive, malformed and negative-word tests | All K3 Reaper fixtures pass | Runtime/parser compatibility | Medium | Ready |
| 5 | Differential-test against existing K3 reference | Identical canonical output for generated vectors | Reference implementation is not a proof | Medium | Predicted |
| 6 | Add independent Pytyliki exact arithmetic checker | Cross-engine coefficients and outputs agree | Independent implementation must not share hidden state | Low | Predicted |
| 7 | Preserve source and computation provenance in reports | Every result links to input and algorithm version | No theorem status promotion from computation | Medium | Predicted |
| 8 | Add property tests and grammar fuzzing | Parse/format round trip for bounded random words | Keep resource budget explicit | Medium | Predicted |
| 9 | Benchmark large coefficient vectors | Reproducible time/memory curves | Avoid performance claims before running | Low | Predicted |
| 10 | Update research docs only with verified executable evidence | Math review distinguishes computation from proof | Formal review remains separate | High | Predicted |

## Boundary

The module is an exact arithmetic implementation over bounded coefficient vectors. It does not prove K3 theorems, rewrite research statements, or promote computed observations into formal claims.
