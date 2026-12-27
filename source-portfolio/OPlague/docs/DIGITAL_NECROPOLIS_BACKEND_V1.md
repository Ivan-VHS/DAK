# Digital Necropolis — OPlague Provider v1

**Role:** Read-only hardware and driver evidence archive adapter.  
**Status:** Domain contract documented; existing evidence mechanisms are not yet wired to the common Reaper lifecycle.

## Purpose

OPlague contributes durable, source-attributed diagnostic evidence: device snapshots, hardware identifiers, bounded driver/package metadata, static PE tables, GPU telemetry records and evidence-case history. The archive stores the evidence and its provenance, not executable driver payloads.

The archive subject is a device observation or an inspection result. It is not a user identity, a digital person, or a consciousness replica.

## Existing implementation to reuse

- Device inventory and snapshot/history modules already model observed hardware state and deltas.
- The evidence-case workflow appends ordered source-attributed records with previous-record linkage and deterministic fingerprints.
- Offline package inspection validates INF/ZIP/UDRV metadata within explicit entry, size and expansion limits.
- PE inspection reads static imports/exports; it does not load DLLs.
- Rust hardware inventory and the Python workbench remain within their existing ownership boundaries.

Do not add a parallel evidence-case format or weaken path, archive-size, compression-ratio, parser-depth or static-inspection restrictions.

## Provider contract

Provider ID: `oplague.evidence_store`  
Domain schema: `schemas/oplage.digital-necropolis-domain.v1.schema.json`

The canonical Reaper envelope owns the common archive ID, object digest, source repository revision, lifecycle and retention policy. OPlague's domain metadata records:
- evidence-case ID and ordered sequence;
- previous and current record digests;
- linked device snapshot or device ID;
- inspection source kind and source SHA-256;
- normalized hardware IDs and candidate-match state;
- whether manual review remains required.

A hardware-ID match is a candidate relationship, never a compatibility certificate or proof that a driver is safe.

## Required backend behavior

1. **Capture:** consume only an explicitly requested read-only inventory or user-selected file.
2. **Normalize:** preserve original source hash, source type, parser version and unknown fields.
3. **Link:** bind each archive record to the evidence-case sequence and previous digest.
4. **Seal:** export an immutable, versioned evidence envelope; do not mutate the source package.
5. **Compare:** create a new snapshot-delta record rather than rewriting old observations.
6. **Quarantine:** isolate malformed manifests, broken evidence chains and digest mismatches.
7. **Export:** write only after explicit user confirmation, using the existing versioned report contract.

## Security invariants

- Never execute, install, load, extract or modify a driver package as an archival side effect.
- Do not use live device mutation, firmware writes, driver updates or rollback as part of archive handling.
- Paths are workspace-confined; archives remain subject to the existing bounds.
- Network access is not implied by the archive protocol.
- A record digest chain is tamper-evident, not a digital signature; signer identity requires a separate verified signing mechanism.
- Preserve "unknown" when a telemetry source or device attribute is unavailable.
- Worker replicas may parse or compare metadata only; they cannot inherit host privileges or use arbitrary shell commands.

## Integration boundary

Reaper authorizes stage/verify/seal/restore transitions. Pytyliki may provide bounded snapshot and hashing primitives. OPlague owns the diagnostic schema and local evidence-case format. DAK may supply optional capability-gated storage later; no kernel or device privilege is required for current local evidence workflows.

## NEXT-10 implementation horizon

| Stage | Deliverable and gate | Confidence | Status |
|---|---|---:|---|
| 1. Domain schema | Evidence-case and inspection metadata validate strictly | High | In progress |
| 2. Snapshot mapping | Existing device snapshot IDs map to stable archive IDs | Medium | Predicted |
| 3. Hash-chain bridge | Previous/current digests match the actual canonical evidence record bytes | Medium | Predicted |
| 4. Package provenance | Parser version, source hash and limits are retained | High | Predicted |
| 5. Static-only replica | Worker contract permits metadata inspection and denies payload execution | High | Predicted |
| 6. Delta archive | Snapshot comparisons are new records with explicit parent IDs | Medium | Predicted |
| 7. Restore/export workflow | Explicit confirmation and versioned report are required | Medium | Predicted |
| 8. Quarantine tests | Broken chain, path escape, oversized archive and bad hash are rejected | High | Predicted |
| 9. DAK storage adapter | Remote/local service storage remains capability-gated and optional | Low | Predicted |
| 10. Federation conformance | Evidence records pass common archive and security fixtures | Low | Predicted |

### Known / inferred / unknown

- **Known:** OPlague already has snapshot history, package inspection, source hashes and evidence-case linkage.
- **Inferred:** the existing evidence chain can supply the archive provider without changing the inspection trust model.
- **Unknown:** the final Rust/Python adapter ownership, external signature provider and operational retention period.

## Non-goals

No driver execution, payload extraction, installation, rollback, remote telemetry upload, system repair, arbitrary command runner or autonomous hardware-control service is added.
