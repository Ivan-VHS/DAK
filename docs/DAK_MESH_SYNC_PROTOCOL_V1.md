# DAK Mesh Sync Service — Reaper Mesh Sync Protocol v1

**Protocol:** Reaper Mesh Sync Protocol (RMSP)
**Wire version:** 1
**ALPN:** `rmsp/1`
**Owning OS:** DAK
**Policy language:** Reaper
**Transport:** QUIC v1 over UDP, secured with TLS 1.3
**Maturity:** SPECIFIED — no production QUIC endpoint, network stack, mobile outbox or running DAK mesh service is claimed.

This document is the normative DAK-side integration contract for synchronizing one logical session across trusted desktop and mobile devices. It supplements, and does not replace, DAK's IPC, capability, service-supervision, event-journal, storage-journal and network-stack contracts.

## 1. Ownership and execution boundary

RMSP is a DAK user-space system service. It is not a kernel protocol implementation.

| Owner | Responsibility |
|---|---|
| DAK kernel and capability broker | Process identity, generation-bound capabilities, socket/IPC admission, quotas, protected system state and enforcement |
| DAK Global Hive (`global_hive.rpr`) | Existing federation peer admission: consent, verified-identity result, freshness, trust, resources and declared capabilities; policy only, no transport |
| DAK Mesh Sync service | RMSP peer/session lifecycle, handshake, delta exchange, replay protection, repair, scheduling, projection publication and audit integration |
| Reaper | Versioned wire/policy contracts, deterministic admission, vector-clock comparison, merge-policy decisions and conformance tests |
| Pytyliki / qualified native adapters | Native networking and host/device mechanisms exposed through explicit versioned contracts |
| QUIC implementation | Reliable multiplexed streams, congestion/flow control, connection security and path validation |
| Mobile/desktop clients | User intents and local application projections; never the source of kernel authority |

The service uses a supported user-space socket provider. QUIC must not be added to the freestanding kernel merely to support RMSP. Until DAK has a native network path, a host adapter may be used only for development and must be reported as host-dependent.

The service lifecycle is gated on all of the following: an authenticated peer identity provider, a supported UDP/QUIC provider, bounded IPC, a durable local operation journal, a trusted key store, and an auditable authorization decision for every session and operation. RMSP composes the existing DAK Tier 13 Global Hive peer-admission policy through `policy/specs/network/rmsp_federation.rpr`; it does not create a second peer trust registry or reimplement consent, freshness, resource and federation-capability admission. The Global Hive decision remains policy-only (`admit-route-policy-only`), and the DAK native service must separately authorize the requested session capability and transport operation. A missing provider leaves the service unavailable or explicitly degraded; it must not fall back to unauthenticated synchronization.

## 2. Transport profile

RMSP v1 uses QUIC v1 over UDP with TLS 1.3 and ALPN `rmsp/1`.

- Both peers authenticate. The authenticated QUIC peer principal is mapped to a DAK device identity and generation by the trusted identity provider.
- The header's `sender_id`, `sender_generation`, `sender_replica_id` and `sender_role` are claims that must match the authenticated principal and the trusted device registry. They never grant authority.
- One bidirectional control stream carries HELLO, digest, ACK, NACK, error and lifecycle messages.
- Reliable data streams carry DELTA_PUSH and snapshot transfer data. Separate streams keep large transfers from blocking control messages at the application-stream level.
- Authoritative mutations, deletes, counters, journal entries and snapshot seals use reliable streams. QUIC DATAGRAM, where separately negotiated, is limited to replaceable telemetry hints and is never authoritative.
- QUIC connection migration may preserve a connection across a network-path change only when the QUIC implementation validates the new path. Wi-Fi/LTE handover is not guaranteed to be seamless. When migration fails, reconnect and replay from the durable outbox.
- State-changing requests are not accepted in QUIC 0-RTT data. They wait for handshake confirmation and normal replay checks.
- Transport flow control, congestion control and stream limits are respected. RMSP adds its own per-session, per-peer and per-message quotas.

QUIC provides the transport's confidentiality and integrity. RMSP does not add a redundant per-packet signature to an already authenticated live QUIC stream. Exported/offline snapshot artifacts or a future relay protocol require a separately specified detached-signature envelope.

## 3. Canonical frame and versioning

The wire representation is deterministic CBOR (RFC 8949 deterministic encoding). Map keys use the canonical ordering required by the selected deterministic encoding profile; indefinite-length items are not used. Hashes are computed over the exact canonical CBOR bytes, not over an arbitrary in-memory map.

The JSON Schema at `schemas/rmsp.sync.v1.schema.json` describes the decoded diagnostic/interchange envelope. It is not an alternate wire encoding and JSON serialization is not used to compute the wire digest.

Every frame contains:

### 3.1 SyncHeader

| Field | Meaning |
|---|---|
| `protocol_version` | Exact wire major version; v1 is 1 |
| `message_type` | HELLO, STATE_DIGEST, NO_OP, DELTA_PUSH, ACK, NACK, SNAPSHOT_REQUEST, SNAPSHOT_OFFER, SNAPSHOT_CHUNK, GOAWAY or ERROR |
| `session_id` | Stable identifier for the synchronized logical session |
| `session_epoch` | Monotonic session generation; stale epochs are rejected |
| `sender_id` | Device identifier; must match the authenticated peer |
| `sender_generation` | Trusted device-principal generation; prevents identity reuse |
| `sender_replica_id` | Canonical generation-bound replica identifier, authenticated against the DAK peer registry; for example `mobile-01.g3` |
| `sender_role` | Desktop or Mobile claim, checked against the peer registry |
| `lamport_ts` | Sender's maximum Lamport time represented by the frame |
| `vector_clock` | Per-replica highest contiguous operation sequence; replica keys include device generation |
| `first_seq`, `last_seq` | Per-sender operation sequence range carried by a delta frame |
| `base_rev`, `head_rev` | Sender-local materialized-view revisions for checkpoint selection; not a global conflict order |
| `payload_bytes`, `operation_count` | Declared bounded payload size and operation count |
| `payload_digest` | BLAKE3-256 digest of canonical payload bytes |

System wall-clock timestamps may be carried for diagnostics, but never determine causal ordering, replay acceptance or conflict winners.

### 3.2 DeltaBatch

A DeltaBatch contains 1–256 atomic operations, sorted by the sender's strictly increasing per-session operation sequence. Each operation contains:

- `op_id`: stable idempotency key, derived from session ID, sender device ID, sender generation and origin sequence;
- `origin_seq`: strictly increasing sequence within the sender's device-generation replica;
- `lamport_ts`: Lamport time assigned when the mutation was committed locally;
- `observed_clock`: vector clock observed when the mutation was created; the operation's full version clock is this vector with the sender replica component advanced from `origin_seq - 1` to `origin_seq`;
- `kind`: SET, PATCH, DELETE, PN_INC, CRDT_MERGE or SEAL_SNAPSHOT;
- `key`: canonical state/entity key;
- `payload`: operation data, absent for a payload-free tombstone where allowed;
- `payload_bytes` and `payload_digest`: bounded size and BLAKE3-256 digest.

A receiver validates the entire batch before admission. It then applies operations in sequence inside a transaction or a journal-backed commit protocol. It must not partially apply a batch and then acknowledge it as complete.

### 3.3 Type-specific control payloads

Every decoded frame has a `controlPayload` object. For DELTA_PUSH it is empty and the operation array carries the batch. Other message types have the following required body:

| Message type | Required control payload |
|---|---|
| HELLO | `features[]`, `schemaVersions[]`, negotiated `limits`, `stateDigest` |
| STATE_DIGEST | `stateDigest`, `manifestDigest` |
| NO_OP | Empty object |
| ACK | `committedVectorClock`, per-replica `watermarks[]`, `journalDigest` |
| NACK | Typed `reason`, bounded `missingRanges[]` with replica ID and inclusive sequence range |
| SNAPSHOT_REQUEST | `knownClock`, repair `reason`, `acceptedSchemaVersions[]` |
| SNAPSHOT_OFFER | Immutable `manifest`: snapshot ID, session epoch, schema version, parent/content digests, captured clock, byte length and chunk geometry |
| SNAPSHOT_CHUNK | Snapshot ID, chunk index/count, chunk digest and bounded chunk bytes |
| GOAWAY | Typed shutdown/revocation `code` |
| ERROR | Typed `code` and `retryable` flag |

A HELLO limit is the maximum the sender is willing to receive; the effective session limit is the minimum of both peers' advertised limits and the DAK service policy. Unknown required features or incompatible schema versions prevent session readiness rather than being silently ignored.

ACK watermarks identify generation-bound replicas and their highest contiguous durable sequence. A NACK missing range is inclusive, generation-bound and bounded by the negotiated repair-range limit. Snapshot chunks are accepted only when they match the offered manifest, chunk count, expected index and digest; the complete content digest is checked before atomic restore.

The control payload schema is strict: unknown fields and unsupported enum values are rejected. Fields that are not applicable to a message type must not be smuggled into another message.

### 3.4 Bounds

The initial v1 limits are protocol constants and are subject to negotiated lower limits:

| Limit | Maximum |
|---|---:|
| Canonical encoded frame | 1 MiB |
| Operations per DeltaBatch | 256 |
| Operation payload | 256 KiB |
| Generation-bound replicas in a vector clock | 64 |
| Missing ranges per NACK | 32 |
| State key length | 1,024 UTF-8 bytes |
| Session/device identifier | 128 UTF-8 bytes |

Implementations reject invalid lengths before allocation, reject arithmetic overflow, and enforce aggregate queue and journal budgets. A future version may negotiate lower values; peers must never silently exceed the advertised limits.

## 4. Causal ordering and replica metadata

RMSP uses three different identifiers for three different jobs; they are not interchangeable.

1. **Lamport timestamp** gives a deterministic logical ordering token. A local mutation increments the local Lamport clock. On receiving an accepted event, the receiver advances to `max(local, incoming) + 1`.
2. **Vector clock** records causal knowledge. Each component is keyed by a generation-bound replica ID in the canonical form `<device_id>.g<device_generation>` (for example, `mobile-01.g3`) and stores that replica's highest contiguous operation sequence observed. The componentwise maximum is used when clocks are merged. An operation's version clock is reconstructed by advancing its origin replica component from `origin_seq - 1` to `origin_seq`; an operation with a skipped or stale own component is rejected.
3. **Per-generation replica operation sequence** detects duplicates and missing ranges and supports durable replay. It is monotonic within a session epoch and device generation.

Vector-clock comparison returns exactly one of: BEFORE, AFTER, EQUAL or CONCURRENT. A Lamport comparison alone must never be used to infer causality. `base_rev` and `head_rev` are local projection/checkpoint identifiers and must not be used as a cross-device last-writer order.

On a session epoch change, old-epoch frames are rejected. A new device generation creates a new replica identity and a new vector-clock component; operation sequences are monotonic within that generation and are never reused. The generation-bound component key prevents a re-enrolled or replaced device from inheriting an earlier replica's causal history.

## 5. Handshake and synchronization lifecycle

### 5.1 HELLO

Each side sends HELLO after transport authentication. It contains protocol version, session ID/epoch, device generation, supported features, negotiated limits, vector clock and current state digest. The receiver checks:

- authenticated principal ↔ sender identity and role;
- session membership and per-session capabilities;
- supported protocol version and feature intersection;
- epoch and schema compatibility;
- vector-clock shape, bounds and monotonicity;
- state-digest algorithm and format.

No operation is accepted before the peer is authenticated and the session is authorized.

### 5.2 STATE_DIGEST and NO_OP

Each peer exchanges the BLAKE3-256 digest of its canonical session-state manifest and its vector clock.

- Equal clocks and equal digests produce NO_OP.
- Different clocks produce a missing-operation calculation and DELTA_PUSH.
- Equal clocks with different digests are a divergence condition, not a tie to be silently resolved. The service rebuilds projections from the committed journal and, if still divergent, requests a verified snapshot or quarantines the session pending repair.

### 5.3 DELTA_PUSH

The sender transmits only operations absent from the receiver's vector clock, in contiguous bounded ranges. The receiver validates identity, authorization, schema, digest, operation IDs, sequence ranges and all operation-specific invariants before commit.

The sender retains each unacknowledged operation in a durable outbox. QUIC delivery is not treated as durable application commit.

### 5.4 ACK and NACK

ACK includes the receiver's committed vector clock, contiguous per-replica watermarks and a journal/checkpoint digest. An ACK is emitted only after the full accepted range has been atomically committed to the state journal and its recovery metadata is consistent. Packet receipt, in-memory mutation or a UI update is not enough.

NACK contains a bounded set of missing ranges and a typed reason: missing-sequence, unsupported-schema, digest-mismatch, unauthorized, stale-epoch, quota-exceeded or repair-required. Invalid or unauthorized data is rejected; it is not endlessly retried.

The delivery contract is at-least-once transmission plus idempotent application. RMSP does not claim exactly-once packet delivery. Deduplication is keyed by session epoch, generation-bound sender replica and operation ID. A repeated ID with the same payload digest is a no-op; the same ID with a different digest is a protocol violation and is rejected/audited. Sequence checks and transactional deduplication make repeated delivery have one committed effect.

### 5.5 Reconnect and snapshot repair

After disconnect, the sender resumes from the last acknowledged vector clock and replays retained operations. If the requested range has been compacted or expired, the receiver asks for a snapshot whose manifest includes session epoch, schema version, parent snapshot digest, content digest, captured vector clock and byte length.

A snapshot is accepted only after digest verification, schema validation, ancestry/policy checks and an atomic restore commit. The snapshot payload is immutable. Replaying a sealed snapshot is idempotent; replacing the bytes of an existing sealed snapshot is forbidden.

## 6. Conflict resolution

Conflict detection uses vector-clock causality. Conflict policy is selected by the type of state, not by whichever screen sent the last packet.

| State class | Required merge rule | Invariant |
|---|---|---|
| Preferences, themes and ordinary scalar flags | Causally later value wins; concurrent writes use a deterministic LWW tuple | Tuple order is fixed by policy: Lamport timestamp, trusted field-specific authority rank, then unique stable registry-assigned peer order |
| Focus/foreground ownership | Explicit expiring focus lease or owner epoch | Do not infer authority from an ephemeral “active focus” UI observation |
| Counters | PN-Counter with per-replica positive/negative components and unique operation IDs | A `PN_INC` operation carries the updated absolute positive/negative component for its generation-bound replica; merge component-wise maximum, never replay raw arithmetic addition |
| Monotonic telemetry/gauges | Monotonic max/min merge selected by metric semantics | Metric direction and units are schema-defined; ordinary samples remain append-only or latest-value |
| Documents, notes and ordered task lists | Type-specific CRDT (e.g. observed-remove set or RGA) or versioned three-way merge | Deletes retain tombstones until safe compaction; unresolved same-field edits produce an explicit conflict object |
| Snapshots and immutable audit events | Append-only, content-addressed records | Never overwrite a sealed snapshot or rewrite audit history |
| Kernel/device safety state | Local authoritative policy guard | Remote UI state cannot clear or downgrade thermal, battery, capability or hardware-safety decisions |

For an LWW register, compare causal clocks first: a strictly later causal version wins. Only CONCURRENT versions enter the deterministic tie-break tuple. Role ranks are loaded from trusted DAK policy and are field-specific; a packet's Desktop/Mobile string is never a rank. A desktop preference may be given higher tie-break rank for a designated field, but desktop does not win every key by default. The peer-order value is unique for each active replica; if concurrent versions have identical tuple fields but different operation IDs, reject them as ambiguous and request repair rather than selecting an arbitrary winner. An identical operation ID is handled by idempotent deduplication.

For PN-Counters, each replica maintains positive and negative monotonic components keyed by device generation. A `PN_INC` operation carries the resulting absolute component pair after its local mutation, together with a unique origin sequence and operation ID. The receiver validates the generation-bound component and merges each side using `max(local, incoming)`. Duplicate delivery is idempotent; it does not add the increment twice. A plain `current.value + incoming.value` operation is not a valid distributed counter merge.

## 7. Desktop coordination and mobile projections

A paired Desktop may be designated by DAK session policy as the preferred coordinator for expensive snapshot capture, large snapshot transfer and derived-state indexing. It may publish compact, schema-versioned projections for mobile cards, status surfaces and notifications.

This is a scheduling/capacity preference, not a global authority rule:

- Desktop coordination does not make the Desktop replica the sole source of truth; committed operations remain causally mergeable across authorized replicas.
- A Desktop role claim in a frame does not grant snapshot, index or state-write privileges. The DAK peer registry and scoped capabilities do.
- Snapshot production must include the captured vector clock and immutable content manifest. A mobile replica can request repair or a snapshot when its required delta range is no longer retained.
- Mobile projections are derived views. They do not replace the mobile outbox or authoritative operation journal and cannot be used as a write-back base without a corresponding versioned state contract.

## 8. Mobile power and intermittent connectivity

The mobile client is offline-first:

- Persist each state-changing mutation into a bounded local append journal before reporting it as safely queued.
- Maintain an outbound ring journal with byte/count/age limits, operation IDs, commit markers and recovery checks.
- Coalesce only replaceable latest-value state such as a UI preference projection or a telemetry gauge explicitly declared coalescible.
- Never coalesce away a counter increment, document edit, delete, audit event, state transition or snapshot seal.
- Under low battery, defer low-priority periodic telemetry and background indexing; preserve user mutations and safety/security events.
- On link loss, keep pending operations durable and expose a visible pending-sync state; do not mark the UI as synchronized.
- On Wi-Fi/LTE changes, try validated QUIC path migration, then reconnect and resume by vector clock/outbox if migration cannot complete.
- Apply backpressure instead of unbounded buffering. Queue exhaustion is an explicit state requiring user-visible degraded status or a policy-approved compaction/repair action.

The mobile ring journal must be protected by the platform's trusted storage/key mechanism before confidential session data is persisted. RMSP policy must not invent a keystore or claim encryption at rest without a verified provider.

## 9. Security, authorization and failure handling

- Authenticate the peer before accepting HELLO state or any operation. Bind the transport principal to DAK's device registry and generation.
- Authorize every session and operation against a narrow capability, object/key scope, session epoch and resource budget.
- Treat every decoded frame as untrusted. Validate version, type, lengths, operation count, identifiers, vector-clock cardinality, ranges, schema and digest before allocation or state mutation.
- Use TLS 1.3/QUIC authenticated encryption for live-channel confidentiality and integrity. BLAKE3 identifies canonical content; it is not a replacement for peer authentication. Optional CRC32C is corruption detection only and never a trust or authenticity check.
- Reject stale epochs, replayed operation IDs, sequence rollback, unknown peers, role mismatches, unauthorized keys and unsupported schema versions.
- Use a finite retry budget with bounded exponential backoff and jitter. Repeated invalid frames or authentication failures are rate-limited and audited.
- Do not log secrets, key material or raw private document payloads. Audit identity, operation ID, scope, digest, outcome and failure class.
- A failed commit preserves the last committed state. Partial data is quarantined or discarded through a documented recovery path; an ACK is never sent for an incomplete transaction.
- Kernel safety policies and local capability revocation take precedence over remote requests. Revocation closes or attenuates the affected session and invalidates stale queued operations.

## 10. Reaper policy contract and native implementation boundary

The Reaper mirror lives in `policy/specs/network/rmsp.rpr`. It validates frame/operation metadata and returns deterministic decisions for vector-clock comparison, sequence admission, ACK eligibility, conflict selection and mobile queueing. It performs no network I/O, cryptographic verification, durable storage, clock reads or privileged operation.

A passing Reaper tree-walk/VM contract test proves only those policy decisions. A production service additionally requires:

1. a qualified QUIC v1/TLS 1.3 implementation and device identity/key provider;
2. DAK socket/network provider, NIC and packet-buffer path, firewall/capability enforcement;
3. authenticated local IPC and supervised user-space service lifecycle;
4. durable desktop/mobile operation journals and atomic state/snapshot storage;
5. BLAKE3 implementation and canonical CBOR codec with cross-language test vectors;
6. CRDT implementations, tombstone compaction and schema migration policy;
7. Wi-Fi/LTE path-change, disconnect, replay, loss, corruption, power-loss and quota tests;
8. target-specific security review, fuzzing, performance tests and hardware evidence.

Until these gates pass, RMSP is **specified-only**. The existing DAK native kernel boot milestone does not imply a running network stack, QUIC service, desktop/mobile mesh or distributed-state implementation.

## 11. Standards and related contracts

- [RFC 9000 — QUIC Transport Protocol](https://www.rfc-editor.org/rfc/rfc9000.html): streams, connection IDs, migration and path validation.
- [RFC 9001 — Using TLS to Secure QUIC](https://www.rfc-editor.org/rfc/rfc9001.html): TLS 1.3 integration and peer authentication.
- [RFC 8949 — CBOR](https://www.rfc-editor.org/rfc/rfc8949.html): deterministic binary data encoding.
- DAK federation admission: [Tier 13 Global Hive policy](DAK_TIER_13_REAPER_IMPLEMENTATION_V1.md) and `policy/specs/network/global_hive.rpr`; RMSP composition adapter: `policy/specs/network/rmsp_federation.rpr`.
- DAK bounded IPC: [DABI64 Desktop IPC foundation](DABI64_DESKTOP_IPC.md).
- DAK event journal: [System Event Journal v1](DAK_EVENT_JOURNAL_V1.md); data merge remains delegated to the versioned `policy/specs/storage/crdt.rpr` provider boundary.
- DAK ownership/service boundary: [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md).
- DAK system service and application standard: [System Services and Applications](SYSTEM_SERVICES_AND_APPLICATIONS_STANDARD.md).
