# NEXT-10 — Strict UTC evidence timestamp validation

**Task:** prevent malformed calendar and clock values from being accepted as trustworthy replica observations.

## Known / Inferred / Unknown

- **Known:** `compare_fixity` returns Verified only when digest, byte size and a provider timestamp all pass validation.
- **Known:** current `valid_timestamp` checks punctuation and digit positions but does not validate month, day, leap years, hour, minute or second ranges.
- **Inferred:** strings such as `2026-99-99T99:99:99Z` can be treated as valid observation evidence.
- **Unknown:** whether upstream providers currently emit such values; the validator must reject them regardless.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect OPlague ownership, fixity logic and tests | Preserve read-only evidence boundary | Rust module, AGENTS and workstream map reviewed | None | High | Verified |
| 2 | Bound the accepted timestamp length and grammar | Avoid oversized evidence strings and ambiguous offsets | UTC Z-only form, seconds, optional bounded fraction | Existing providers with offsets need a separately versioned profile | High | Ready |
| 3 | Validate calendar ranges and leap years | Prevent impossible dates being marked valid | Month/day/leap-year truth table | Calendar arithmetic bug | High | Predicted |
| 4 | Validate clock ranges | Reject impossible hours/minutes/seconds | Boundary tests at 00/23, 59 and out-of-range | Leap seconds are intentionally excluded in this narrow profile | High | Predicted |
| 5 | Preserve fail-closed fixity semantics | Bad timestamps must never become Verified | Malformed evidence remains Indeterminate | None | High | Predicted |
| 6 | Add positive normal/leap-date tests | Preserve valid provider data | Standard and leap timestamps accepted | None | High | Predicted |
| 7 | Add negative month/day/time/fraction tests | Close malformed-input cases | Invalid calendar/clock values rejected | None | High | Predicted |
| 8 | Run Rust unit tests and formatting | Verify behavior and style | `cargo test -p oplague-core`, `cargo fmt --check` | No local clone access; CI fallback | Medium | Predicted |
| 9 | Review all consumers and evidence labels | Avoid API/format changes | Existing FixityResult and serialized fields unchanged | None | High | Predicted |
| 10 | Review workflow and PR diff | Release gate | Read-only scope unchanged; checks recorded | CI may be queued | High | Predicted |

## Invariants

- OPlague remains a read-only inspection workbench.
- A malformed or unknown timestamp is Indeterminate, never Verified.
- The accepted profile remains UTC with a literal `Z`, seconds and an optional fractional part; arbitrary offsets are not silently normalized.
- No dependency, public API or persisted format change.
