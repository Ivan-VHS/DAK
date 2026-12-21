# ADR-0003: Reaper Mesh Sync Protocol v1

- **Status:** Proposed
- **Date:** 2026-12-05
- **Scope:** DAK user-space system services, IPC, NetworkStack and Reaper policy contracts
- **Related contract:** [DAK Mesh Sync Protocol v1](../DAK_MESH_SYNC_PROTOCOL_V1.md)

## Context

DAK needs an authenticated, recoverable way to synchronize approved session state between desktop and mobile devices despite intermittent links, device-generation changes, concurrent edits and mobile power constraints. A transport connection alone does not define durable state replication, causal order, conflict behavior or local authority.

The existing DAK network stack and native service lifecycle are specified or incomplete. A protocol decision must therefore distinguish the normative contract from a production transport implementation.

## Decision

1. Define RMSP v1 as a DAK-owned **user-space service** above an authenticated socket/QUIC provider and bounded IPC. Do not place QUIC, CBOR, hashing or CRDT engines in the freestanding kernel.
2. Use QUIC v1 over UDP, TLS 1.3 and ALPN `rmsp/1`. Authenticate both peers and bind their principals to generation-bound DAK device identities. A packet-supplied device role never grants authority.
3. Encode production frames as deterministic CBOR. The JSON Schema is a decoded diagnostic/interchange contract only. Use BLAKE3-256 for canonical application content digests; CRC32C is optional error detection and is not authentication.
4. Separate clock semantics: Lamport timestamps provide deterministic logical ordering, generation-bound vector clocks establish causality, and per-replica sequence numbers plus operation IDs provide gap detection and idempotent replay.
5. Reuse the existing Tier 13 Global Hive peer-admission policy through a thin RMSP adapter; do not create a second federation peer trust registry. Global Hive evaluates consent, trusted-verifier evidence, freshness, trust, resources and declared federation capabilities. RMSP then guarantees at-least-once transmission with idempotent application. ACK is emitted only after the full accepted range is atomically committed to the durable state journal; NACK requests bounded missing ranges. Reconnect resumes from the last durable watermark/outbox.
6. Resolve scalar writes by causal order first, then a deterministic policy-controlled LWW tuple only for concurrent writes. PN-Counters use generation-bound positive/negative components and componentwise maximum. Document collections use a declared CRDT or explicit three-way merge. Snapshot and audit records are immutable and append-only.
7. Let DAK local capability, thermal, battery and hardware-safety policies override remote UI requests. Desktop/Mobile rendering consumes projections of committed state and submits typed intents.
8. Make mobile persistence durable before acknowledging local queueing. Coalesce only explicitly replaceable latest-value data; preserve counters, document operations, deletes, audit events, state transitions and snapshot seals. Enforce bounded queues and backpressure.

## Consequences

- DAK owns the service identity, lifecycle, capability enforcement, local IPC, network admission, peer registry and durable providers. RMSP composes `global_hive.rpr` for federation admission and delegates persistent state merge to the existing versioned CRDT provider (`policy/specs/storage/crdt.rpr`).
- Reaper owns versioned schemas, validators and deterministic policy decisions. It performs no socket I/O, key handling, cryptographic verification or privileged action.
- Pytyliki and qualified native adapters provide low-level network/host/device mechanisms under versioned contracts.
- Desktop and mobile replicas can reconnect and repair without trusting device wall clocks or inferring authority from a role label.
- A production service remains blocked until a qualified QUIC/TLS provider, trusted device/key lifecycle, native network path, supervised service/IPC, crash-safe outboxes/journals, canonical CBOR/BLAKE3 implementations, type-specific CRDTs and target-specific failure/security tests exist.

## Verification

The Reaper policy corpus now includes an RMSP federation adapter that composes Tier 13 `global_hive.rpr`; focused tests exercise consent, verifier evidence, freshness, capability and authenticated replica binding. The JSON Schema tests and dedicated tree-walk/VM/schema workflow cover the RMSP and Global Hive policy contracts. At the time this ADR was proposed, no passing Actions run had been recorded for the PR head, so no test pass is claimed. Passing policy/schema tests will validate only their contract scope; they will not prove native QUIC, kernel enforcement or production Desktop ↔ Mobile replication.

The implementation maturity record is maintained in [DAK implementation status](../IMPLEMENTATION_STATUS.md).
