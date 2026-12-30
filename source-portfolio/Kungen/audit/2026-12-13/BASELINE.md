# Repository audit baseline — Kungen

- Snapshot: 2026-12-13 (UTC)
- Base: `main`
- Git tree SHA: `43cb70ce2563a77914459390e5ab677ee7ed90e5d207cf919b517146c5cbdb20`
- Inventory: 102 tracked files; 27 directories; 129 total entries.
- Project profile: Kungen Okinawan New-School Shotokan: modern authorial synthesis, not a historical lineage or official affiliation. Use THE QUIET FORM as impersonal method/design standard; keep historic, Shotokan-base and authorial material distinct; audit curriculum, kihon/kata/kumite, grading, judging and medical safety.

## Inventory interpretation

The CSV lists every tracked file in the captured tree. The owner area and role are provisional path/extension hints, not confirmed named ownership. Lifecycle remains `REVIEW_REQUIRED`, component relationships `UNMAPPED`, and risk `UNASSESSED` until code, policy, documentation, build graph, workflows and runtime use are inspected. A repository file is not automatically an active production component.

## Governance and CI snapshot

- Existing playbook PR: [#6](https://github.com/Ivan-VHS/Kungen/pull/6).
- Main ruleset: Active `Dojo-do` ruleset blocks branch deletion only. No active required-check or review rule. GitHub branch-protection read returned 403, so legacy protection could not be verified.
- CI snapshot: No check runs were reported for the playbook PR. The current main handbook build/publish workflow failed; documentation validation was in progress in the observed snapshot.
- Main is not release-safe until required checks are mapped to real critical paths and enforced.

## Ten-stage ledger

| Stage | State | Closure evidence |
|---|---|---|
| I. Main protection | BLOCKED | Active PR/review/check rules, bypass and admin policy verified |
| II. File inventory | STRUCTURAL PASS; SEMANTIC OPEN | Named owner, purpose, lifecycle and file relationships |
| III. Canonical documents | OPEN | Single approved policy/spec per subsystem |
| IV. Implementation consolidation | OPEN | Verified duplicate/conflict evidence, parity tests and migration receipts |
| V. Architecture | OPEN | Stable subsystem boundaries and dependency ownership |
| VI. Documentation | OPEN | README, spec, runbook, security, changelog and localization parity |
| VII. CI | BLOCKED | All critical language, build, test, security and packaging checks green |
| VIII. Security/IP | OPEN | Third-party/license, secret-history, permissions and supply-chain review |
| IX. Technical debt | OPEN | Confirmed P0–P3 issues, owners and acceptance criteria |
| X. Release | BLOCKED | Independent review, required checks, approved merge and reproducible tag/artifacts |

## Next actions

1. Configure enforceable default-branch protection and require the complete contract suite; do not merge while any policy or adapter test fails.
2. Convert provisional path areas to named ownership; map every language adapter and policy contract to conformance fixtures.
3. For Kungen, add documentation build, link, schema and editorial validation as required checks; verify release artifacts before publication.
4. Keep production and archival code roles explicit; no broad source rewrite based only on directory names.
5. Finish IP, licensing, safety and external-claim verification before creating a versioned release.


## Main-branch protection remediation

- P1: [#17 — enforce default-branch review and required CI protection](https://github.com/Ivan-VHS/Kungen/issues/17). This issue is an administrator action; branch protection/ruleset writes are not available through the connected GitHub integration in this session.

## Post-snapshot documentation validation note

The earlier handbook build run failed in strict mode with 29 missing-link warnings. Subsequent main commits on 2026-12-13 updated navigation and replaced legacy references (including functional-profile and Kungen Soft Power Contour names). The latest documentation validation run observed during this pass was queued, not completed; therefore the fix is not yet counted as verified.


## Strict documentation validation

- [PR #22](https://github.com/Ivan-VHS/Kungen/pull/22) replaces the last stale `five-calamity-principles.md` link with the current `five-boundary-conditions.md` source. Its strict documentation check passed on the PR head. The change remains unmerged, so `main` is not yet considered fixed; no handbook release was published.


## Security policy

Added `SECURITY.md` on this audit branch for repository, GitHub Actions and public handbook publishing vulnerabilities. It explicitly keeps cyber reporting separate from the school's safeguarding, medical and sport-event procedures, and does not invent a contact address or response-time SLA.


## Security and publication status

- Added `SECURITY.md` in this audit branch for GitHub Pages, repository and workflow vulnerabilities. It keeps cyber reporting separate from dojo safeguarding, medical and sport-event procedures.
- [PR #22](https://github.com/Ivan-VHS/Kungen/pull/22) has a successful strict documentation validation check on its head. The `main` branch still needs the reference fix merged before the main handbook validation can be considered closed.


## Technical debt register

See [`DEBT_REGISTER.md`](DEBT_REGISTER.md) for confirmed P1 blockers, P2 follow-up work and the evidence boundary for P0/P3 classification.
