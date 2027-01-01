# NEXT-10: OPlague AppGuard bounded string checks

## Outcome
Make identifier and relative-path validation stop at their configured byte ceilings rather than scanning the entire NUL-terminated input. Keep decisions, audit semantics, public ABI and read-only boundaries unchanged.

## Rolling horizon

| # | Stage / outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect AppGuard limits, callers and C smoke tests | Confirm configured identifier/path ceilings | Keep scope in the existing guard module | High | Verified |
| 2 | Add bounded NUL-length helper | Scan no further than the limit plus terminator; reject over-limit | Avoid limit-plus-one overflow | High | In progress |
| 3 | Use bounded length for identifiers | Exact limit accepted; one byte over denied | Preserve the identifier allowlist | High | In progress |
| 4 | Use bounded length and bounded searches for paths | Exact limit accepted; one byte over denied | Avoid unbounded strlen/strchr scans | High | In progress |
| 5 | Add exact-boundary and over-limit regressions | C tests assert limits and audit counts | Preserve audit callback behavior | High | In progress |
| 6 | Run standalone AppGuard smoke test | C executable passes with strict warnings | Use repository-supported compiler | Medium | Ready |
| 7 | Run sanitizer coverage | ASan/UBSan report no invalid access or overflow | Keep fixtures NUL-terminated and in-bounds | Medium | Ready |
| 8 | Review read-only/security guarantees | No filesystem, driver or process side effects | None expected | High | Predicted |
| 9 | Run repository test/build matrix | Rust workspace and Python tests remain green | C fixture workflow may be separate from Cargo CI | Medium | Predicted |
| 10 | Review PR checks and refresh next work | Verified checks and next bounded-input targets recorded | Do not label this a full antivirus engine | High | Predicted |

## Known / Inferred / Unknown

- Known: AppGuard exposes configurable identifier/path byte ceilings but uses strlen and strchr during validation. Existing tests cover normal paths and traversal, not exact maximum lengths.
- Inferred: Bounded scans cap attacker-controlled validation work at the configured ceiling while preserving current decisions.
- Unknown: Which external binaries compile the embedded AppGuard source directly. Public signatures and structures remain unchanged.
## Execution update — 2026-12-09

**Implemented on this branch:** AppGuard now measures identifiers and relative paths with a bounded NUL scan capped by the configured byte ceiling. Relative-path separator checks use memchr over the validated span. C smoke tests cover exact-limit acceptance and one-byte-over rejection for both input classes.

**Verification:** source and test changes are committed. Local execution was unavailable because the shell could not resolve GitHub for a repository checkout. The dedicated Veelsevul workflow is configured to compile this C11 test with warnings-as-errors and execute it after the pull request opens. No test is marked Verified until its CI result is observed.
