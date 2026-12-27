# NervaFind integration profile — Pytyliki

**Profile version:** 1  
**Integration state:** repository-side search guidance; no runtime adapter  
**Product boundary:** NervaFind remains an independent Windows application. Pytyliki does not link to it, launch it automatically, or expose hardware access through it.

## Purpose

Use NervaFind to locate Pytyliki source, contracts, tests and already-produced diagnostic/evidence files. The search index is a convenience layer over files the operator has selected; it is not a new telemetry collector and does not replace Pytyliki's typed evidence contracts.

## Recommended index scope

Select only the parts of the checkout that are useful to the current task:

- `src/` — native C implementation and public/internal headers.
- `adapters/` — explicit platform and language adapters.
- `contracts/`, `conformance/` and `schemas/` — versioned contracts and test vectors, where present.
- `docs/` — architecture, trust boundaries, engineering decisions and feature status.
- `tests/` and `fixtures/` — regression cases and bounded inputs.
- A separate, operator-selected directory containing exported JSON/CSV/log reports, if those reports are intended to be searchable.

Start with filename/path search. Enable content indexing for the formats supported by the NervaFind build: C/C headers, Rust, Python, TypeScript, Markdown, JSON, CSV, TSV and plain logs. Do not assume that every extension in the repository is automatically content-indexed.

## Useful queries

```text
name:evidence_record
ext:c content:"pl_evidence_record_v1_validate"
ext:json content:"schema_version"
path:"docs" content:"trust boundaries"
ext:log modified:7d
```

## Safety and freshness

- Index only reports the operator has chosen. Hardware identifiers, device details and benchmark outputs may be sensitive even when stored locally.
- Do not add a whole user profile or a system-wide diagnostic directory as an implicit search root.
- NervaFind must not trigger benchmarks, poll sensors, execute diagnostics or rewrite Pytyliki reports.
- Treat snippets as indexed copies of text. Stale results must be refreshed or visibly marked stale before relying on them.
- Exclude build trees, compiler outputs, caches, temporary files and generated binaries from content extraction by default.

## Dependency rule

There is no Pytyliki-to-NervaFind runtime dependency. Any future explicit performance-diagnostics hand-off must use an approved, versioned file contract or caller-owned ABI, retain provenance, and remain opt-in. NervaFind's ordinary file and content index is useful without that hand-off.
