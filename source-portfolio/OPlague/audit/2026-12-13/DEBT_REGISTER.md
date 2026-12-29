# Technical debt register — OPlague

Snapshot: 2026-12-13 UTC. This is an evidence-backed working register, not a claim that the entire codebase has been semantically audited.

## P0 — critical

None confirmed by the evidence gathered in this pass. This is not a guarantee that no P0 exists outside the inspected files and CI runs.

## P1 — blocking

- [P1 #439](https://github.com/Ivan-VHS/OPlague/issues/439) — parser/Python tests, README/lint, Rust desktop and source-audit failures.
- [P1 #441](https://github.com/Ivan-VHS/OPlague/issues/441) — enforce main-branch PR/review/required-check protection.

## P2 — important

- Add a distinct private vulnerability disclosure route to SECURITY.md in this audit PR.
- Confirm Rust/Slint and Python entry-point ownership; inspect similarly named `oplag`/`oplague` paths before any consolidation.

## P3 — maintenance / polish

Not classified yet. Defer P3 assignment until file ownership, canonical documents, dependency graphs and active code paths are reviewed; avoid generating cosmetic issues without evidence.

## Evidence boundary

No P0 is confirmed. P3 work waits for the semantic inventory.

Every item needs an owner, acceptance criteria and a test or review artifact before closure.
