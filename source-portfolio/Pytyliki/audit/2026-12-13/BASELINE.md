# Repository audit baseline — Pytyliki

- Snapshot: 2026-12-13 (UTC)
- Base branch: `main`
- Git tree SHA: `eb1d76d6ccff835af43c29768a5b84ebc7248d52`
- Inventory: `1197` tracked files, 146 directories, 1343 total tree entries.
- Project profile: C11 diagnostics and repeatable measurement toolkit; separate native CLI, Workbench, platform adapters, tests and Windows x64 packaging.

## Scope and interpretation

This change records the first evidence-backed inventory pass. The CSV lists every tracked file in the captured `main` tree. Owner area and file role are provisional, inferred from path and extension; they are not confirmed code ownership. Lifecycle status deliberately remains `REVIEW_REQUIRED`, component relationships `UNMAPPED`, and risk `UNASSESSED` until code, imports, build graph, workflows, references and runtime use are inspected. A tracked file is not automatically an active implementation.

## Governance and release gate

- Existing repository-order playbook PR: [#568](https://github.com/Ivan-VHS/Pytyliki/pull/568).
- Main ruleset: Active main ruleset only blocks deletion; a stricter PR/status-check ruleset exists but is disabled.
- Checks snapshot: 43 total: 22 success, 15 failure, 4 skipped, 1 neutral, 1 cancelled. Failures include C11/native build, CTest, Python tests, sanitizer, source audit and engineering gates.
- Do not merge or tag a release while required checks are missing, failing, or not mapped to the repository's actual critical paths.

## Ten-stage execution ledger

| Stage | Initial state | Evidence needed to close |
|---|---|---|
| I. Protect main | PARTIAL / BLOCKED | Active PR requirement, required checks, bypass policy and admin-enforced rules verified |
| II. Inventory | STRUCTURAL PASS; SEMANTIC REVIEW OPEN | Confirm owner, purpose, lifecycle and dependency references for every file |
| III. Canonical docs | OPEN | Approved source-of-truth map with superseded links |
| IV. Implementation consolidation | OPEN | Call/import/build graph review; duplicate-equivalence tests; migration receipts |
| V. Architecture | OPEN | Reviewed subsystem boundaries, public contracts and dependency directions |
| VI. Documentation | OPEN | README/spec/build/security/release/translation parity checks |
| VII. CI | BLOCKED BY FAILURES OR MISSING EVIDENCE | All critical build, test, static-analysis and packaging gates green |
| VIII. Security/IP | OPEN | Dependency, license, secret-history, input-boundary and third-party review evidence |
| IX. Technical debt | OPEN | Evidence-backed P0–P3 register, owners and acceptance criteria |
| X. Release | BLOCKED | Independent review, required checks, clean merge, tag and reproducible artifact verification |

## Required next actions

1. Replace inferred owner areas with named subsystem owners; map imports, API/ABI, data formats, workflows and documentation references.
2. Select one canonical document for each subsystem; mark older material as superseded only after verifying inbound references.
3. Record each duplicate or conflict with exact file paths and proof; no file deletion or implementation merge based only on similar names.
4. Create focused remediation PRs for confirmed defects. Keep this inventory as a dated snapshot and regenerate it when the tree changes.
5. Close the release gate only after the evidence above is attached to the PR or issue.


## Remediation tickets (deep CI inspection)

- P1: [#571 — C11 CLI build, six Python failures and audio/DSP boundary](https://github.com/Ivan-VHS/Pytyliki/issues/571). Confirmed compiler errors include missing audio/clinical types, duplicate `parse_i64`, mismatched syntax-layer members and undeclared WAV pipeline identifiers. Python suite: 254 tests, 6 failing assertions.


## Main-branch protection remediation

- P1: [#573 — enforce default-branch review and required CI protection](https://github.com/Ivan-VHS/Pytyliki/issues/573). This issue is an administrator action; branch protection/ruleset writes are not available through the connected GitHub integration in this session.


## Security disclosure

The existing `SECURITY.md` defines the Beelzebul scanner. This branch adds a distinct private vulnerability reporting and coordinated-disclosure section while preserving the scanner policy. It does not invent a contact address or response-time SLA.


## Technical debt register

See [`DEBT_REGISTER.md`](DEBT_REGISTER.md) for confirmed P1 blockers, P2 follow-up work and the evidence boundary for P0/P3 classification.
