# Repository OS adapter v1 — Pytyliki

**Role:** read-only repository observation, bounded parsing and evidence production.  
**Contract:** ivan-vhs.repository-os.v1.  
**Status:** specified adapter; implementation and conformance tests are still required.

Pytyliki remains the native C11 engineering workstation. Repository OS adds a bounded repository-intelligence domain without turning Pytyliki into a package manager or a general-purpose runtime.

## Responsibilities

1. Scan an explicitly selected local repository or mirror; remote reads require an explicit source configuration and remain read-only.
2. Parse APT Release/InRelease and Packages metadata first; keep YUM/DNF and custom adapters separate and versioned.
3. Verify declared sizes and content digests with streaming, bounded buffers.
4. Verify signatures through an explicitly selected system crypto backend and caller-provided trust roots. Never import, enroll or silently refresh keys.
5. Build dependency/provides/conflicts graphs, report strongly connected components and preserve version constraints rather than flattening them.
6. Create and compare immutable local snapshot manifests, with content-addressed deduplication as a later storage capability.
7. Compare upstream and mirror metadata and report missing, stale, extra or divergent objects without repairing the mirror.

## APT verification profile

The adapter records the source URI, suite/codename, components, architectures and Signed-By keyring selection. Its intended chain is:

Trusted caller-selected keyring → verified InRelease, or Release + Release.gpg → Release-listed index size/SHA-256 → Packages entry → package size/SHA-256.

Use the configured system verifier (for example, gpgv) without changing its trust database. Do not treat a parseable Release file or a well-formed fingerprint as a valid signature. Do not treat SHA-256 as publisher authentication.

Acquire-By-Hash may be used when advertised and supported, but it is not anti-downgrade protection. Date and Valid-Until checks, accepted snapshot/generation policy and explicit rollback authorization are separate freshness/replay controls. APT Release signatures authenticate index metadata and index entries carry package hashes; do not claim a direct maintainer signature on every .deb.

## Evidence and behavior

Every observation must include source identity, capture time, adapter/version, operation, outcome, applicable digest/signature result and limitations. Values use separate states: pass, fail, indeterminate, unavailable and not_checked. Unknown is not pass.

Default operation is read-only. The adapter must not install/remove packages, run maintainer scripts, modify repository metadata, publish indexes, change keys, repair mirrors, run imported source or activate snapshots. A user may explicitly choose a local report/snapshot output path; that export is not a repository mutation.

Inputs are untrusted. Enforce maximum manifest size, entry count, path length, total payload size, decompression ratio, graph nodes/edges, network response size and wall-clock budgets before expensive work. Reject path traversal, duplicate identities, malformed encodings and arithmetic overflow. Report limits in evidence rather than silently truncating.

## Snapshot contract

A snapshot captures a canonical, sorted inventory and records content_hash, metadata_hash, generation and parent_snapshot. Published snapshots are immutable. The first implementation may emit a local manifest without implementing a content-addressed blob store; do not claim deduplication until storage and integrity tests exist.

## Verification gates

- Unit and property tests for parser bounds, malformed metadata, duplicate identities, digest mismatch and graph cycles.
- Signature fixtures for trusted, untrusted, expired, revoked, malformed and missing-key cases.
- APT fixtures for valid/stale/future-dated Release, missing Valid-Until policy, by-hash present/absent, package size/hash mismatch and authorized/unauthorized rollback.
- Deterministic snapshot golden vectors and mirror-diff fixtures.
- C11 build, CTest, sanitizer and platform evidence for every shipped adapter.

No package installation, remote mutation, key enrollment, repository publication or DAK activation is part of this adapter.
