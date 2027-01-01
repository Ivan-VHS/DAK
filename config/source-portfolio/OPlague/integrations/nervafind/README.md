# NervaFind integration profile — OPlague

**Profile version:** 1  
**Integration state:** repository-side search guidance; no runtime adapter  
**Product boundary:** NervaFind is a read-only consumer of files selected by the operator. It is not a device inspector, driver validator or trust-verdict engine.

## Purpose

Use local search to find OPlague source, inspection rules, test fixtures and previously exported reports. OPlague remains responsible for device inventory, bounded package inspection, evidence classification and explicit report export.

## Recommended index scope

- `src/` and `crates/` — inventory, snapshot, hardware and core implementations.
- `apps/` — desktop application and user-facing code.
- `docs/` and `security/` — architecture, trust boundaries and security policies.
- `schemas/`, `tests/` and `examples/` — report contracts, regression cases and sample inputs.
- `data/` — only selected, non-sensitive reference data.
- A separately selected report directory for JSON snapshots that the operator explicitly wants searchable.

Start with path/name/metadata search. Use full-text extraction for the supported Rust, Python, JSON, Markdown, CSV, TSV and plain-text formats only.

## Useful queries

```text
name:snapshot ext:rs
ext:rs content:"export_report"
ext:json content:"schema_version"
path:"security" content:"read-only"
ext:md content:"signature evidence"
```

## Safety and privacy

- NervaFind must not call OPlague collectors, inspect devices, open driver packages, read the registry or request elevation.
- Index only explicitly selected reports. Inventory reports can contain hardware identifiers and other operational details; local indexing does not redact or anonymize them.
- Never interpret a search match, file hash or snippet as proof of driver authenticity, safety, compatibility or install authorization.
- Keep package payloads, executable files and opaque binary data out of content extraction. NervaFind must never execute a result.
- Exclude build outputs, caches, temporary extraction areas and unselected report directories.

## Dependency rule

OPlague remains fully usable without NervaFind. NervaFind indexes existing files only; it does not become a new OPlague inspection stage or change the evidence status model. A future report hand-off, if needed, must remain an explicit, versioned export and preserve the report's source, timestamp and uncertainty.
