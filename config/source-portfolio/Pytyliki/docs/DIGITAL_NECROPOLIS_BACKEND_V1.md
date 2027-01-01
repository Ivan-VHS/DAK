# Digital Necropolis — Pytyliki Provider v1

**Role:** Local bounded integrity and snapshot provider.  
**Status:** Provider contract documented; no new persistence behavior is claimed.

## Purpose

Pytyliki supplies the native data-integrity primitives for the Digital Necropolis federation. It stores and recovers bounded snapshots and validates measurement/evidence records. It does not own archive policy, user identity, retention scheduling, remote replication, or network access.

The archive subject is a machine observation, benchmark result, diagnostic record, or bounded native state artifact. The protocol does not represent a person or a captured consciousness.

## Existing implementation to reuse

- `pl_snapshot_save_atomic` and `pl_snapshot_recover` provide generation-aware local snapshot persistence, pending-write recovery, CRC-32 checking and a 16 MiB payload limit.
- `pl_evidence_record_v1_validate` checks read-only, source-attributed evidence envelopes and preserves unknown/approximate states.
- TRACE ledger supplies ordered bounded measurement history; it does not poll hardware or write files.
- Existing SHA-256 support is the cryptographic content-fingerprint primitive. CRC-32 remains a storage-error check, never an authenticity claim.

Do not create a second snapshot store, duplicate TRACE, enlarge `PL_SNAPSHOT_MAX_BYTES` as a shortcut, or change the established C ABI in this contract-only stage.

## Provider contract

Provider ID: `pytyliki.snapshot_store`  
Domain schema: `schemas/pytyliki.digital-necropolis-domain.v1.schema.json`

The canonical Reaper envelope stores:
- stable archive ID and generation;
- repository revision and source path;
- payload locator, byte length and SHA-256;
- evidence kind, metric IDs and observation-state classification;
- storage class and retention policy, owned by the Reaper control plane.

The provider-specific metadata records the actual snapshot schema version, generation, payload size, CRC-32 and whether recovery selected the pending candidate.

## Required operations

1. **Stage:** accept caller-owned payload bytes only after size, path, schema version and generation checks.
2. **Commit:** use the existing atomic snapshot path; preserve the current 16 MiB bound.
3. **Verify:** calculate SHA-256 at the provider boundary and compare it with the canonical envelope. CRC-32 alone is insufficient.
4. **Recover:** preserve the current last-valid-candidate behavior; report whether the pending generation was recovered.
5. **Export:** return validated evidence and snapshot metadata without silently enabling hardware writes or network transmission.

Large audio, device-package or system-image payloads are not copied into this bounded snapshot API. Their owning repository/provider keeps the object and sends only a locator plus digest.

## Invariants

- CPU/device discovery remains read-only.
- Archive payloads and imported profiles are treated as untrusted bytes.
- A failed write cannot replace a known-good generation.
- Unknown observations remain unknown; they are not filled with invented values.
- No secret, key, credential, token or personal session material is stored in an evidence record.
- SHA-256 identifies bytes; a trusted signature is separately required for publisher authenticity.
- Native persistence does not imply remote durability, cold storage, tape emulation or millennial retention.

## Integration boundary

Reaper validates archive lifecycle and authorizes the operation. DAK may later supply a capability-gated storage service. Pytyliki provides bounded local snapshot/recovery and native integrity primitives. The provider must not call Reaper policy implicitly or own application-level retention decisions.

## NEXT-10 implementation horizon

| Stage | Deliverable and gate | Confidence | Status |
|---|---|---:|---|
| 1. Provider contract | Domain schema validates snapshot/evidence metadata | High | In progress |
| 2. SHA-256 adapter | Digest is checked against the persisted payload, distinct from CRC-32 | Medium | Predicted |
| 3. Snapshot mapping | Archive ID maps to stable path/generation without path collisions | Medium | Predicted |
| 4. Recovery report | Recovery candidate and integrity state are exported deterministically | High | Predicted |
| 5. Evidence bridge | TRACE/evidence IDs retain order, units and unknown states | Medium | Predicted |
| 6. Bounded chunking decision | Oversized objects are delegated or chunked without changing the 16 MiB API bound | Medium | Predicted |
| 7. Retention adapter | Reaper policy supplies explicit expiry/legal-hold decisions | Low | Predicted |
| 8. DAK provider bridge | Storage operations require an explicit DAK capability handle | Low | Predicted |
| 9. Failure-injection tests | Truncation, stale pending files, CRC mismatch and hash mismatch fail closed | Medium | Predicted |
| 10. Federation conformance | Provider passes shared envelope, recovery and security fixtures | Low | Predicted |

### Known / inferred / unknown

- **Known:** atomic snapshot persistence, recovery, bounded evidence records and TRACE already exist.
- **Inferred:** those mechanisms can back a local archive provider without changing their public contracts.
- **Unknown:** the intended cross-process transport, external signing provider, retention schedule and cold-storage media. These require separate decisions.

## Non-goals

No full archive service, network daemon, hardware programmer, device mutation path, telemetry upload, biometric/mental-state capture, or human-consciousness preservation is introduced here.
