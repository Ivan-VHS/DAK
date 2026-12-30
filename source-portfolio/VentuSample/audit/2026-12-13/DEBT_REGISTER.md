# Technical debt register — VentuSample

Snapshot: 2026-12-13 UTC. This is an evidence-backed working register, not a claim that the entire codebase has been semantically audited.

## P0 — critical

None confirmed by the evidence gathered in this pass. This is not a guarantee that no P0 exists outside the inspected files and CI runs.

## P1 — blocking

- [P1 #407](https://github.com/Ivan-VHS/VentuSample/issues/407) — C/C++/CTest, DSP determinism, Linux/Windows Qt build failures.
- [P1 #409](https://github.com/Ivan-VHS/VentuSample/issues/409) — enforce main-branch PR/review/required-check protection.

## P2 — important

- Add private vulnerability disclosure to SECURITY.md in this audit PR.
- Verify dependency and asset licenses, DSP determinism, format support and release packaging.

## P3 — maintenance / polish

Not classified yet. Defer P3 assignment until file ownership, canonical documents, dependency graphs and active code paths are reviewed; avoid generating cosmetic issues without evidence.

## Evidence boundary

No P0 is confirmed. Cosmetic P3 backlog is deferred.

Every item needs an owner, acceptance criteria and a test or review artifact before closure.
