# Structural consolidation profile — OPlague

**Status:** planned adoption profile; no driver or device workflow mutation is authorized.  
**Canonical method:** SCJA-1 in DAK, docs/STRUCTURAL_CONSOLIDATION_STANDARD_V1.md. Merge the canonical DAK standard before adopting this cross-repository reference.

## Ownership map

| Area | Canonical owner | Consolidation rule |
|---|---|---|
| Windows PnP and hardware inventory | Inventory/federation layer | Normalize once, retain raw source identity and unknown fields. |
| INF, ZIP and UDRV inspection | Bounded inspection layer | Share path, length, entry-count and compression guards; keep formats and evidence separate. |
| Device/driver candidate graph | Exact-ID graph layer | Deduplicate exact normalized identifiers only; candidate edges are not install or compatibility certification. |
| Weighted metrics and profile comparison | Metric analysis layer | One canonical unit/weight/normalization profile with uncertainty and source metadata. |
| Ordered reports and fingerprints | Report composer | One deterministic aggregation path; preserve item order, source hashes and conflict records. |
| Reaper/Pytyliki exchange | Versioned snapshot/ABI adapters | Keep snapshot schema and native ABI as explicit, opt-in boundaries. |

## Required actions

1. Identify duplicate parsing, path-validation, hash, metric and report-aggregation logic from actual call sites; do not merge by filename similarity.
2. Keep raw inventory, parsed package metadata, normalized measurements, candidate graph edges and final reports as distinct evidence levels.
3. Reuse shared validators only where limits and failure semantics are identical. A format-specific parser must not inherit unsafe assumptions from another format.
4. Aggregate data with stable source IDs, exact schema version, bounded item counts, deterministic ordering and a reproducible fingerprint.
5. Treat absorption as reuse of a verified capability behind an adapter—not copying package contents, executing payloads or granting installation privileges.
6. Retain read-only operation. No driver installation/loading, registry writes, device mutation, untrusted extraction or execution is part of consolidation.

## Acceptance evidence

- Unit tests cover traversal paths, malformed headers, oversized archives, compression limits, missing data, duplicate IDs and stable report ordering.
- Exact source evidence remains recoverable from normalized and aggregated outputs.
- Candidate graphs remain evidence-only and do not imply certification, installation or runtime compatibility.
- Performance claims compare the same machine, data set, limits and build configuration.
- CI runs on the exact pull-request head; inspection remains unprivileged and read-only.

A shorter report is not better if it discards provenance or uncertainty.
