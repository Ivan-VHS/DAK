# DAK Recovery Point v1

**Status:** Reaper policy contract and isolated conformance workflow prepared; native persistence and restore are not implemented.  
**Owner:** DAK storage policy.  
**Policy source:** `policy/specs/storage/recovery_point.rpr`.  
**Tests:** `policy/tests/recovery_point_tests.rpr`.

## 1. Purpose

This specification converts the prototype's capsule lifecycle into a bounded, versioned recovery-point workflow. A recovery point is an immutable, integrity-checked record of explicitly selected application or user-session state. It is not a raw copy of kernel memory, a process image, a device context or a complete machine hibernation image.

V1 accepts only these scopes:

- `application-state`
- `user-session-state`

Kernel memory images, arbitrary process address spaces, device/MMIO state, credentials and secret key material are outside this contract. A future scope must have its own versioned data schema, capability, native provider and recovery tests.

## 2. Ownership and execution boundary

| Layer | Responsibility | Current status |
|---|---|---|
| Reaper policy | Validate request and descriptor shape, lifecycle transitions, consent/capability admission, migration and restore decisions | Specified in this change; reference-runtime CI is added |
| DAK kernel | Own session/process generations, enforce capabilities and quiesce the source before capture | Not available as an end-to-end native path; current kernel is Stage 1 |
| Native storage provider | Capture bounded state, write payload and journal records, flush in order, read back and recover after interruption | Not implemented |
| Integrity provider | Compute and verify the content digest using a trusted implementation | Not connected; the policy accepts verification evidence only |
| Mora / desktop | Display verified recovery-point status and request an explicit user action | UI integration is not part of this change |

The policy module has no ambient authority and performs no file or device I/O. An `admit-*-plan-only` result is not permission to bypass native capability checks.

DAK's `foundation/event_journal` is a fixed-capacity in-memory event buffer. It has no persistence, flush, locking or cryptographic-integrity semantics and must not be reused as a durable recovery store.

## 3. Request and descriptor contracts

Capture request tuple:

`[request_id, session_id, source_generation, scope, payload_limit_bytes, user_consent]`

The configured maximum is supplied separately by the caller. The request is rejected for malformed identity, zero generation, unsupported scope, non-integral or non-positive size, size above the configured ceiling, or malformed consent. Capture also requires:

1. explicit user consent;
2. a narrowly scoped recovery capability;
3. an available native storage provider;
4. a quiesced source session and a still-current source generation.

Recovery-point descriptor tuple:

`[schema_version, sequence, parent_sequence, source_generation, created_ticks, payload_bytes, chunk_count, architecture, digest, state]`

The sequence is positive and monotonic within the store. A parent sequence must be zero or strictly older than the new point. The descriptor records architecture and source generation so a restore cannot silently reuse stale process/session identity.

The digest field is metadata. Reaper does not calculate or authenticate it. Only a trusted integrity provider may supply the `digest_verified` evidence consumed by the policy.

## 4. Durable transaction and publication order

The lifecycle is:

`requested → validated → quiescing → captured → prepared → committed`

Uncommitted transactions may move to `aborted` only when the native provider verifies cleanup. If cleanup cannot be verified, the partial object is quarantined. A committed point is immutable.

The native provider must enforce this order:

1. capture the selected, quiesced logical state into a bounded payload;
2. write the payload and make it durable;
3. append the prepare record and make it durable;
4. append the commit marker and make it durable;
5. only then publish the recovery-point entry in the volatile in-memory index.

A missing flush produces a retry or a request to persist the next marker; it never produces a successful publication. A changed source generation or failed integrity check blocks commit.

This mirrors the ordering intent already expressed by `policy/specs/storage/journal.rpr`: payload before prepare record, then a durable commit marker. That policy file is not a storage driver and does not establish real media durability. Native ordered writes, flush/barrier semantics, completion evidence and power-loss recovery remain mandatory.

V1 does not replicate recovery points over the network. Any future replication or delta stream must be emitted only after the local durable commit and must use a separate authenticated, replay-safe protocol.

## 4.1 Cross-repository WAL dependency

The DAK native provider must use the canonical Reaper WAL record contract rather than inventing a second DAK-specific durable journal format. The required record identity includes the `RWAL` magic (`0x5257414C`), a monotonically increasing local LSN, Lamport timestamp, session identity, key and operation kind. The WAL must durably record state mutations before publishing them to the in-memory index or emitting network deltas.

The current Reaper main-branch `.wal` catalogue is still marked `implementation_state: planned`. Its public format document specifies the generic invariants—intent before durable mutation, monotonic sequence, integrity markers/checksums, deterministic torn-tail recovery, explicit flush/fsync boundaries, and idempotent or duplicate-detecting replay—but does not yet expose a complete binary ABI for all record fields. Therefore this DAK change defines only the recovery-point policy boundary. The canonical binary record ABI must be versioned and verified in Reaper before a Pytyliki provider binds to it; this PR does not claim that the WAL is implemented.

## 5. Migration and restore

A source schema older than the target requires an explicit migration step followed by complete payload and integrity revalidation. A newer source schema is rejected rather than silently downgraded. An unsupported or damaged payload is quarantined.

Restore admission requires a committed descriptor, verified digest, supported schema, matching architecture, a newly allocated target generation, a recovery capability and an available store. It returns `admit-restore-plan-only`; the native provider must still validate all object handles, session ownership, capabilities and resource limits before applying state.

The policy does not deserialize arbitrary code or execute restored content. It does not claim process-memory restoration, kernel rollback or automatic boot recovery.

## 6. Mapping from INFERNAL CORE prototype

| Prototype element | DAK integration decision |
|---|---|
| `CapsuleState` | Replace with the explicit recovery-point transaction states above |
| `Consciousness.uid` | Map to a session identifier plus generation; a UID alone is not a safe lifetime identity |
| `root_access` | Replace with a narrowly scoped capability; never accept a boolean as proof of root authority |
| `uplink_active` | Exclude from local recovery semantics; network replication is a later independent protocol |
| `memory_load` | Keep only as telemetry; it is not a memory image or a snapshot source |
| `derivatives_count` | Exclude; process creation and derivative management are not implemented by this capsule contract |
| `TrueIce` and purity | Replace with a content digest plus trusted verification evidence; a floating-point purity score is not integrity proof |
| `PPUMatrix` and rust flag | Exclude; material properties and an oxide flag do not describe a DAK storage backend |
| SASV water analysis | Exclude; no OS recovery invariant maps to a floating-point sample average |
| Drones, bats and light slit | Exclude from storage/kernel scope; device discovery and environmental sensing need separate device contracts |
| Dashboard | Potential future read-only Mora status surface; it must display provider evidence, not synthetic ONLINE/SEALED flags |

## 7. Language and target alignment

The input's Rust-like `module` syntax is not copied as executable Reaper. DAK uses Reaper for policy and Pytyliki for low-level native mechanisms. The current DAK kernel is freestanding C11 and its primary native target is x86-64; Elbrus is a preserved compatibility track. This change does not introduce a C17 kernel dependency or claim AArch64 support.

The future native recovery provider belongs behind the DAK storage/session service boundary and must follow the repository's Reaper/Pytyliki ownership rules. It must not be linked into the Stage 1 boot entry or depend on hosted libraries from ring 0.

## 8. Acceptance gates for native implementation

Before any native recovery feature is marked implemented:

- define the versioned DABI64/capability contract and authenticate the caller;
- provide a real session quiescence and generation protocol;
- provide a qualified writable filesystem/block backend with ordered durable writes;
- implement bounded payload parsing, digest calculation and trusted verification;
- recover after interruption at every payload/prepare/commit boundary;
- reject torn records, duplicate sequences, parent cycles, stale generations, wrong architecture, invalid schema and digest mismatch;
- test full storage, quota exhaustion, interrupted cleanup, corrupted payload, migration failure and repeated restore requests;
- prove that only committed points appear in the recovery index after reboot;
- test on the declared emulator and native hardware profiles before promoting beyond policy-only status.

Until these gates pass, this feature remains a policy specification and a future native-service integration point—not a working system restore function.
