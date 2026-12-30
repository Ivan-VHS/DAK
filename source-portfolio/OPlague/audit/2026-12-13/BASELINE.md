# Repository audit baseline — OPlague

- Snapshot: 2026-12-13 (UTC)
- Base: `main`
- Git tree SHA: `6965d58eb74c50bb9888de78b433c71ec0f6cf75`
- Inventory: 712 tracked files; 85 directories; 797 total tree entries.
- Project profile: Read-only hardware and driver-package inspection. Audit Rust/Slint and Python boundaries, INF/ZIP/UDRV parsing, and preserve the no-install/no-driver-modification guarantee.

## Inventory interpretation

The CSV enumerates every tracked file in the captured tree. Owner area and role are provisional path/extension hints, not confirmed code ownership. Lifecycle is `REVIEW_REQUIRED`, component relationships `UNMAPPED`, and risk `UNASSESSED` until actual code references, import/build graphs, workflow paths and runtime use are inspected. Tracked does not automatically mean active.

## Main governance and CI snapshot

- Existing playbook PR: [#436](https://github.com/Ivan-VHS/OPlague/pull/436).
- Ruleset: Active main ruleset blocks deletion only; no active required-check or review rule was found.
- Relevant CI checks snapshot: 43 total: 24 success, 11 failure, 6 skipped, 1 neutral, 1 cancelled. Failures include Python/parser tests, README parity, changed-file lint, Rust desktop build and source audit.
- Keep merge/release gated until critical-path required checks are active and green.

## Ten-stage ledger

| Stage | State | Closure evidence |
|---|---|---|
| I. Main protection | PARTIAL / BLOCKED | Enforced PR, review, required-check and bypass rules verified |
| II. File inventory | STRUCTURAL PASS; SEMANTIC OPEN | Named owner, purpose, lifecycle and references for every file |
| III. Canonical documents | OPEN | Approved source-of-truth map per subsystem |
| IV. Implementation consolidation | OPEN | Verified duplicates/conflicts, equivalence tests and migration records |
| V. Architecture | OPEN | Reviewed subsystem boundaries and dependency direction |
| VI. Documentation | OPEN | README/spec/build/security/changelog/translation parity |
| VII. CI | BLOCKED | Critical builds, tests, static checks and packaging green |
| VIII. Security/IP | OPEN | Dependency, license, secret-history and untrusted-input review |
| IX. Technical debt | OPEN | Evidence-backed P0–P3 register with owner and acceptance test |
| X. Release | BLOCKED | Independent review, required checks, merge, tag and reproducible artifact |

## Next actions

1. Replace provisional ownership with named subsystem ownership and map source/import/API/data/workflow/document edges.
2. Choose one canonical spec per contract; link obsolete docs rather than deleting them before inbound-reference checks.
3. Consolidate code only after proving behavioral equivalence; preserve migration and compatibility paths.
4. Remediate each failing CI gate in a focused PR. Do not silence or skip a real test to obtain a green badge.
5. Complete security, license and third-party notices review before release.


## Remediation tickets (deep CI inspection)

- P1: [#439 — parser, Python and native desktop CI](https://github.com/Ivan-VHS/OPlague/issues/439). The observed run includes failing Python 3.10/3.12 parser tests, general Python tests, README and changed-file policy checks, Rust desktop build and source audit. Preserve the read-only driver-inspection guarantee while fixing these checks.


## Main-branch protection remediation

- P1: [#441 — enforce default-branch review and required CI protection](https://github.com/Ivan-VHS/OPlague/issues/441). This issue is an administrator action; branch protection/ruleset writes are not available through the connected GitHub integration in this session.


## Security disclosure

The existing `SECURITY.md` defines the Beelzebul scanner. This branch adds a distinct private vulnerability reporting and coordinated-disclosure section while preserving the scanner policy. It does not invent a contact address or response-time SLA.


## Technical debt register

See [`DEBT_REGISTER.md`](DEBT_REGISTER.md) for confirmed P1 blockers, P2 follow-up work and the evidence boundary for P0/P3 classification.
