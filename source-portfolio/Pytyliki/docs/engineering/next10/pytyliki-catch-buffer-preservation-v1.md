# NEXT-10: Pytyliki transaction diagnostic buffer safety

## Outcome
Prevent pl_rt_catch from silently truncating and consuming a pending runtime error when the caller buffer is too small. Preserve the public C11 ABI and allow a retry with adequate capacity.

## Rolling horizon

| # | Stage / outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect transaction API, callers and tests | Confirm catch status contract and error-state lifecycle | Preserve enum and structure layout | High | Verified |
| 2 | Define undersized-buffer behavior | Return PL_RT_LIMIT; leave output and pending error unchanged | Reuse the existing status | High | In progress |
| 3 | Implement a length-checked copy | No truncating copy that clears the source state | Use fixed-size error storage | High | In progress |
| 4 | Document retry behavior in the header | API declaration explains retry with sufficient capacity | Make no thread-safety claim | High | In progress |
| 5 | Add short-buffer and preserved-state regression | Small buffer returns limit; later full buffer recovers exact message | Check output remains unchanged | High | In progress |
| 6 | Add exact-fit and invalid-capacity checks | Exact length plus NUL succeeds; zero capacity remains invalid | Keep status codes stable | Medium | Predicted |
| 7 | Run transaction unit tests | Existing and new C tests pass | Build focused target first | Medium | Ready |
| 8 | Run strict C11 and sanitizer tests | Warnings-as-errors plus ASan/UBSan pass | Note unsupported platforms | Medium | Predicted |
| 9 | Review bootstrap compatibility and API docs | No struct, enum or function signature changes | Keep C11 replacement/retirement gate visible | High | Predicted |
| 10 | Review CI and PR diff | Checks and remaining migration work recorded | Do not claim a complete Pytyliki runtime | High | Predicted |

## Known / Inferred / Unknown

- Known: pl_rt_catch currently uses snprintf into caller storage, then clears failed and last_error unconditionally. PL_RT_LIMIT already exists and the stored error has a fixed maximum capacity.
- Inferred: A too-small buffer silently loses the diagnostic tail and prevents a retry.
- Unknown: Whether external callers intentionally relied on truncated messages being consumed. The correction keeps the ABI unchanged.
## Execution update — 2026-12-09

**Implemented on this branch:** pl_rt_catch checks the required message size before copying. An undersized output buffer returns the existing PL_RT_LIMIT status without changing the caller buffer or consuming the pending error. The header documents retry semantics and the C regression test verifies recovery using a subsequent sufficiently large buffer.

**Verification:** source and test changes are committed. Local execution was unavailable because the shell could not resolve GitHub for a repository checkout. The repository's CTest and Linux sanitizer jobs will verify the change after the pull request opens. No test is marked Verified until its CI result is observed.
