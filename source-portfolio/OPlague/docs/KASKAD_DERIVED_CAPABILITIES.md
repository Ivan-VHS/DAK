# Kaskad-derived mathematical capabilities for OPlague

**Status:** implementation roadmap; proposed capabilities are not implemented product features until supported by code and tests.

## Product goal

Use Kaskad's provenance-aware claims, typed relationships, counterexamples and epistemic discipline to make OPlague's read-only device and package analysis more explainable. OPlague remains an evidence workbench, not a compatibility oracle or driver installer.

## Proposed capabilities

### 1. Evidence graph for inspection reports

Represent selected input, normalized metadata, parser result, candidate relationship, metric and conclusion as typed nodes with source, timestamp, parser version and content digest. Keep a directed provenance trail from raw input to every derived field.

### 2. Candidate-vs-conclusion logic

Separate exact hardware-ID match, heuristic similarity, validated compatibility, signed-publisher evidence and installation suitability into distinct statuses. A matching identifier alone must never imply that a driver is safe, supported or installable.

### 3. Metric domain declarations

Each metric records units, normalization, valid domain, missing-value semantics, uncertainty and comparison assumptions. Unknown remains unknown; do not coerce missing measurements to zero.

### 4. Counterexample fixtures

Add fixtures for conflicting IDs, malformed metadata, duplicate records, truncated inputs, misleading filenames, mismatched architectures, invalid metric ranges and incomplete provenance. Preserve rejected candidates and reasons.

### 5. Reproducible report audit

Bind report digests to schema version, source revision, parser version and deterministic ordering. Distinguish integrity hashes from publisher signatures and from evidence of compatibility.

## Safety boundaries

- Inspection remains read-only.
- Imported package data remains untrusted and bounded.
- No driver installation, extraction, execution, enabling, disabling or modification.
- No claim of anonymity from pseudonymous identifiers.
- No automated trust verdict based only on a score, graph path or mathematical similarity.

## Delivery slices

1. Define typed evidence nodes and edge kinds for one existing report family.
2. Add a schema validator for provenance completeness and valid status transitions.
3. Add negative fixtures and ensure candidate uncertainty survives serialization.
4. Add deterministic audit summaries and source-revision checks.
5. Publish only measured coverage and validated integration status.

## Acceptance

Every derived conclusion has a traceable source chain; unknown values stay unknown; candidate edges are not promoted to verdicts; all parsers remain bounded; reports remain deterministic and read-only.
