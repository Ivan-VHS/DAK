# Technical debt register — DAK

Snapshot: 2026-12-13 UTC. This is an evidence-backed working register, not a claim that the entire codebase has been semantically audited.

## P0 — critical

None confirmed by the evidence gathered in this pass. This is not a guarantee that no P0 exists outside the inspected files and CI runs.

## P1 — blocking

- [P1 #571](https://github.com/Ivan-VHS/DAK/issues/571) — kernel, boot-image, C11/ABI, runtime and Mora CI failures.
- [P1 #573](https://github.com/Ivan-VHS/DAK/issues/573) — enforce default-branch protection.
- [P1 #575](https://github.com/Ivan-VHS/DAK/issues/575) — written rights clearance and third-party license register required before redistribution or open-source release.

## P2 — important

- Finish per-file source/host/native boundary ownership map and third-party notices.

## P3 — maintenance / polish

Not classified yet. Defer P3 assignment until file ownership, canonical documents, dependency graphs and active code paths are reviewed; avoid generating cosmetic issues without evidence.

## Evidence boundary

No P0 data-loss incident is confirmed in this pass. The license restriction is an explicit release blocker.

Every item needs an owner, acceptance criteria and a test or review artifact before closure.
