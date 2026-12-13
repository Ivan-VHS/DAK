# Repository audit baseline — DAK

- Snapshot: 2026-12-13 (UTC)
- Base: `main`
- Git tree SHA: `67095053b3d95e3c95fad907e442b68791c3a964`
- Inventory: 2873 tracked files; 425 directories; 3306 total tree entries.
- Project profile: DAK repository; OS and product name Duck. Distinguish bootloader, kernel, DABI64/ABI, runtime, services, native desktop, mobile shell and host-side web UI.

## Inventory interpretation

The CSV enumerates every tracked file in the captured tree. Owner area and role are provisional path-based hints, not confirmed code ownership. Lifecycle remains `REVIEW_REQUIRED`, relationships `UNMAPPED`, and risk `UNASSESSED` until references, dependency/build graphs, formats, workflows and runtime use have been inspected. Tracked does not automatically mean active.

## Main governance and CI snapshot

- Existing playbook PR: [#568](https://github.com/Ivan-VHS/DAK/pull/568).
- Ruleset: Active main ruleset blocks deletion only; the stricter main PR/status-check ruleset is disabled.
- Relevant CI snapshot: 58 total: 21 success, 35 failure, 1 skipped, 1 neutral. Failures include boot image, kernel, C11 build/ABI, runtime, desktop and multiple contract checks.
- Release is blocked until all critical gates are enforced and green.

## Ten-stage ledger

| Stage | State | Closure evidence |
|---|---|---|
| I. Main protection | PARTIAL / BLOCKED | Enforced PR, review, required-check and bypass rules verified |
| II. File inventory | STRUCTURAL PASS; SEMANTIC OPEN | Named owner, purpose, lifecycle and references for every file |
| III. Canonical documents | OPEN | Approved source-of-truth map per subsystem |
| IV. Implementation consolidation | OPEN | Verified conflicts/duplicates, equivalence tests and migration receipts |
| V. Architecture | OPEN | Approved boundaries, dependencies, contracts and versioning |
| VI. Documentation | OPEN | README/spec/developer/security/changelog parity and valid links |
| VII. CI | BLOCKED | Critical build, test, static-analysis and release gates green |
| VIII. Security/IP | OPEN | Dependency/license/secret-history/third-party review |
| IX. Technical debt | OPEN | Evidence-backed P0–P3 register with owners and acceptance criteria |
| X. Release | BLOCKED | Independent review, required checks, merge, tag and reproducible output |

## Next actions

1. Assign named owners and map every file to the actual subsystem, references, public contracts and tests.
2. Approve one canonical source per concept; preserve historical and research provenance.
3. Merge implementation only after semantic equivalence, boundary and regression tests.
4. Remediate failed CI gates without weakening scientific/OS safety assertions.
5. Release only after independent review, full required checks and reproducible evidence.


## Remediation tickets (deep CI inspection)

- P1: [#571 — Duck OS kernel, boot-image, ABI and desktop gates](https://github.com/Ivan-VHS/DAK/issues/571). The observed run reports failures across boot-image, kernel, C11/ABI contracts, runtime and Mora desktop. Do not tag a Duck release until critical boot/kernel/ABI checks pass.


## Main-branch protection remediation

- P1: [#573 — enforce default-branch review and required CI protection](https://github.com/Ivan-VHS/DAK/issues/573). This issue is an administrator action; branch protection/ruleset writes are not available through the connected GitHub integration in this session.


## Rights and redistribution blocker

- P1: [#575 — clear DAK / Duck content licensing before redistribution or open-source release](https://github.com/Ivan-VHS/DAK/issues/575). The current root `LICENSE` explicitly grants no reuse permission for original content; written rights-holder permission and a component-by-component submodule/asset/dependency rights register are required before redistribution.


## License clearance

- Root `LICENSE` is an explicit no-reuse notice, not an open-source license grant. [Issue #575](https://github.com/Ivan-VHS/DAK/issues/575) blocks redistribution and open-source release until written rights-holder permission and a complete third-party/submodule/asset rights register exist.


## Technical debt register

See [`DEBT_REGISTER.md`](DEBT_REGISTER.md) for confirmed P1 blockers, P2 follow-up work and the evidence boundary for P0/P3 classification.


## Rights clearance and distribution gate

See [`RIGHTS_REGISTER.csv`](RIGHTS_REGISTER.csv). The root `LICENSE` provides no reuse grant for original DAK/Duck material. The register separately records peer submodules with their declared MIT/Apache-2.0 licenses, the 0BSD Limine header, the pinned Limine binary release, the Apache-2.0 mobile K3 copy, bundled Qt components, and unreviewed generated assets. The original DAK distribution gate remains BLOCKED until written rights-holder permission is recorded; peer licenses do not license DAK-owned content.
