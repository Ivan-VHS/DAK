# Technical debt register — Pytyliki

Snapshot: 2026-12-13 UTC. This is an evidence-backed working register, not a claim that the entire codebase has been semantically audited.

## P0 — critical

None confirmed by the evidence gathered in this pass. This is not a guarantee that no P0 exists outside the inspected files and CI runs.

## P1 — blocking

- [P1 #571](https://github.com/Ivan-VHS/Pytyliki/issues/571) — C11 CLI compile errors, six Python failures and audio/DSP ownership boundary.
- [P1 #573](https://github.com/Ivan-VHS/Pytyliki/issues/573) — enforce main-branch PR/review/required-check protection.

## P2 — important

- Add private disclosure procedure to SECURITY.md in this audit PR; merge and verify it.
- Complete per-file owner, dependency and active-use mapping after the structural inventory.

## P3 — maintenance / polish

Not classified yet. Defer P3 assignment until file ownership, canonical documents, dependency graphs and active code paths are reviewed; avoid generating cosmetic issues without evidence.

## Evidence boundary

No P0 is confirmed by the inspected evidence. P3 cleanup is not yet assessed.

Every item needs an owner, acceptance criteria and a test or review artifact before closure.
