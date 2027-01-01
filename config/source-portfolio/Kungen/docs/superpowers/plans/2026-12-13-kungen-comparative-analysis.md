# KUNGEN Comparative Analysis Framework — Implementation Plan

**Goal:** Integrate a reproducible qualitative-slicing research system into the existing Kungen documentation repository.

**Architecture:** Preserve Kungen's current MkDocs, JSON Schema, Python-validator and GitHub Actions structure. Add a canonical research standard, seven-anchor registry, slice/invariant schemas, YAML/Markdown templates, a cross-reference validator, a small unit-test suite and handbook navigation.

**Tech Stack:** Markdown, YAML, JSON Schema Draft 2020-12, Python 3.12, PyYAML, jsonschema, GitHub Actions, MkDocs Material.

**Spec:** docs/research/comparative-analysis-framework.md (derived from the supplied qualitative-slicing protocol).

## Global Constraints

- Kungen's canonical designation remains Kungen Okinawan New-School Shotokan.
- The seven registered Anchors are fixed IDs; each slice may use at most two.
- A verified invariant requires traceable evidence, limitations and two independent accepted reviewers.
- fully_verified requires at least two distinct slices and two source IDs; reviewers must assess independence manually.
- Automated validation checks structure and links between records, not truth, safety or live source availability.
- The existing doctrine and THE QUIET FORM remain authoritative; the research layer does not override them.
- No sensitive participant data or unlicensed raw material enters the public repository.

## Review Focus

- Invalid or absent YAML frontmatter must fail with a file-specific message.
- Analysis metadata that drifts from its proposal must fail.
- A verified invariant referencing an unknown slice or source must fail.
- A malformed evidence set must not pass as fully_verified.
- Empty research directories must be valid before the first research study is undertaken.

## Tasks

### Task 1: Research registry and schemas

- Add data/research/anchors.json with seven canonical Anchors.
- Add schemas for slice proposals and evidence-backed invariants.
- Add templates for proposals, analyses and invariants.

### Task 2: Repository validator and tests

- Add tools/validate_research.py with schema and cross-reference checks.
- Add unit tests for valid proposals, Anchor limits, orphan analyses and evidence thresholds.
- Verify failure and success cases locally.

### Task 3: Documentation integration

- Add the canonical methodology and lifecycle descriptions.
- Add stage README files under research/slices/.
- Integrate the new research section into MkDocs, README, landing page and changelog.

### Task 4: CI and handoff

- Run research validation and unit tests in the existing documentation workflow.
- Build MkDocs with strict navigation checks.
- Review the resulting branch diff and open a draft PR; do not merge into main.
