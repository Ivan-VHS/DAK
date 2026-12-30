# Pytyliki file-evidence adapter v1

**Status:** PARTIAL — existing native primitives are reusable; path-based file operations are not implemented by this adapter.

## Ownership

Pytyliki owns bounded native mechanisms. Reaper owns operation policy, capability admission, dry-run construction and user-confirmation rules. DAK/MORA owns the native presentation and obtains an explicit user-selected scope. OPlague and VentuSample keep their domain-specific evidence and file-format rules.

## Available native primitives

| Primitive | Current implementation | Boundary |
|---|---|---|
| SHA-256 | `pl_tr_sha256_hex(data, size, output)` in `src/sha256.c` | Hashes caller-owned bytes in memory; it does not open or enumerate host paths |
| Evidence ledger | `pl_tr_evidence_append` / `pl_tr_evidence_verify` | Stores ordered evidence records and chained digests; does not attest authorship |
| Atomic snapshot | `pl_snapshot_save_atomic` / `pl_snapshot_recover` | Opaque payload, schema/generation metadata, integrity checks and recovery; payload cap is 16 MiB |

The existing SHA-256 regression test now includes the `abc` vector, the empty-input vector and a multi-block NIST vector. This verifies digest correctness at the padding boundary; it does not establish a streaming file-hash API.

## Explicitly not supported by this adapter

- Directory enumeration or recursive host scanning.
- Opening a path supplied by an untrusted manifest.
- Rename, move, delete, copy or synchronization.
- Archive parsing, extraction or archive creation.
- Signature verification or source-authenticity claims.
- Hidden background scanning, network transfer or telemetry.

The native SHA helper currently accepts an in-memory byte span. A future streaming file adapter requires a versioned Pytyliki-native API, bounded chunk contract, cancellation/error semantics and cross-platform conformance. Until those gates exist, callers must not load unbounded files into memory or represent this adapter as a file-manager implementation.

## Safety and evidence semantics

A SHA-256 value identifies bytes for comparison; it does not prove who created them, whether a package is trusted, or whether content is safe. Snapshot recovery only restores the opaque data passed to the snapshot API. It does not authorize filesystem writes.

## Acceptance gates

- `sha256-known-vector-tests` passes for ordinary, empty and multi-block input.
- Snapshot tests retain the existing 16 MiB cap, atomic pending-write behavior and recovery semantics.
- New path-based operations remain NOT_SUPPORTED until a Pytyliki-native adapter and Reaper capability contract are versioned and tested.
