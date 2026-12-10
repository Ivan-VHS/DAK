# DAK System Restore Points and Capsule Migration v1

**Status:** Reaper policy contract and conformance vectors added; native privileged provider is not implemented.  
**Owner:** DAK OS.  
**Policy language:** Reaper.  
**Native boundary:** Pytyliki/kernel storage and capability providers.  
**Scope:** system restore points required before an OS migration capsule may be staged or committed.

## 1. Purpose and terminology

A **migration capsule** is a versioned, publisher-authenticated OS payload that moves an installed DAKOS generation to a newer generation. It is not an ecosystem GitHub migration package, an application archive or an Illidia desktop-session snapshot.

A **system restore point** is a durable, integrity-verified recovery image or storage snapshot of the currently installed system state, bound to the exact capsule, source generation, target generation and capsule manifest digest. It must be readable and verifiable before migration writes are allowed.

Illidia remains a separate user-space service for a narrow allow-list of desktop/session preferences. Its snapshots do not contain the kernel, system image, boot metadata, user documents or application data and must never satisfy this system-recovery requirement.

## 2. Mandatory transaction

The only permitted policy order is:

1. **Discover and validate capsule** — parse the bounded descriptor, check target OS and architecture, require a trusted verified signature attestation, reject revoked or unknown trust, and require the capsule source generation to equal the installed generation.
2. **Obtain migration consent and capabilities** — require explicit user consent plus system.migration.apply and system.recovery.create.
3. **Preflight restore-point storage** — require an available native storage provider, positive bounded size, sufficient free capacity and the recovery-create capability.
4. **Create system restore point** — the native provider captures the system state before any capsule payload or boot metadata is modified.
5. **Flush and read back** — flush payload and metadata in the required order, reopen the point, recalculate its digest, verify its capsule/generation linkage and return a descriptor marked verified and durable. A successful write call alone is not enough.
6. **Stage capsule** — only after the verified durable descriptor exists, validate target capacity and capsule payload integrity, then stage to an inactive or otherwise isolated target.
7. **Prepare commit** — require all migration checks to pass, an atomic storage transaction to be ready and a trusted boot provider to verify the target boot entry.
8. **Commit and confirm** — commit remains pending until the target generation boots healthy. A pending or failed health result is never treated as confirmed.
9. **Rollback on failed target boot** — require the exact linked restore point, explicit consent, system.recovery.restore and a ready recovery storage provider. Restore the original source generation and verify the result before declaring rollback complete.

A policy transition from capsule_verified directly to staged is invalid. There is no best-effort migration path that skips the restore point.

## 3. Versioned records

### Capsule descriptor

The Reaper policy record is a fixed ten-field tuple:

| Index | Field | Requirement |
|---:|---|---|
| 0 | schema | dak.migration-capsule.v1 |
| 1 | capsule ID | non-empty stable identifier |
| 2 | target OS | exact OS product identifier |
| 3 | architecture | architecture supported by DAK targets |
| 4 | source generation | non-negative integer equal to the installed generation |
| 5 | target generation | integer strictly greater than source |
| 6 | payload bytes | positive integer, at most 1 TiB |
| 7 | manifest SHA-256 | 64-character digest field |
| 8 | publisher | non-empty publisher identity |
| 9 | signature state | verified, unverified or revoked |

The trusted verification provider—not the capsule itself—must produce the verified attestation. The Reaper policy checks record shape and trust state; it does not perform cryptographic verification.

### System restore-point descriptor

The native recovery provider returns this ten-field tuple only after durable read-back verification:

| Index | Field | Requirement |
|---:|---|---|
| 0 | schema | dak.restore-point.v1 |
| 1 | restore-point ID | non-empty stable identifier |
| 2 | scope | system |
| 3 | capsule ID | exact originating capsule |
| 4 | source generation | generation captured before migration |
| 5 | target generation | generation to which the point is bound |
| 6 | capsule manifest SHA-256 | exact capsule manifest digest |
| 7 | snapshot SHA-256 | digest of the captured recovery payload |
| 8 | integrity state | verified |
| 9 | durability state | durable |

The 64-character digest checks in Reaper validate record shape only. The native provider must calculate and authenticate the actual digests, validate storage metadata and verify the bytes after flush/read-back.

## 4. Policy modules and ownership

- dak/system/capsule_migration.rpr owns capsule admission, required restore-point sequencing, staging/commit gates, boot confirmation and capsule-linked rollback policy.
- dak/system/restore_points.rpr owns the restore-point descriptor, storage preflight policy, capability checks and exact-generation restore decision.
- dak/system/installer.rpr continues to require recovery_state == ready; the native installer must obtain that state from the same trusted recovery provider, not from a UI flag.
- dak/system/updates.rpr retains its existing A/B update policy. Capsule migration is a separate explicit path and must not be bypassed by routing capsule payloads through a generic update admission call.
- Reaper decides whether an operation is allowed. It never performs the privileged operation.
- Pytyliki/native storage owns bounded block I/O, range and overflow checks, snapshot capture, write ordering, flush/barrier semantics, read-back verification and recovery execution.
- The kernel/capability broker re-authenticates the caller and revalidates the narrow capability at every privileged boundary. A Reaper decision is not a capability token.

## 5. Failure and safety behavior

- Missing, malformed, unverified, revoked, mismatched or stale capsule metadata fails closed.
- A missing, corrupt, non-durable or mismatched restore point blocks staging and commit.
- Insufficient space, missing recovery storage or a revoked capability blocks migration before writes.
- The original source remains authoritative until the target passes boot-health confirmation.
- A failed write must stop further writes, preserve diagnostics and use the verified restore point only when the provider confirms the recovery path is readable.
- Never delete the source generation or its restore point as part of unconfirmed commit.
- Restore is explicit and separately capability-gated. The point is valid only for the exact target generation in its descriptor; unrelated later generations require separately specified policy.
- All byte counts are bounded and validated before arithmetic or I/O. Storage providers reject path traversal, special files, malformed metadata, truncated payloads and out-of-range extents.

## 6. Current implementation boundary

Implemented in this change:
- deterministic Reaper policy for capsule descriptor validation and admission;
- a mandatory capsule → restore point → staging → commit → boot confirmation state sequence;
- restore-point preflight policy for consent, capacity and capabilities;
- strict descriptor, digest-shape, capsule/generation linkage and durability-state checks;
- explicit restore and rollback decisions;
- Reaper positive, negative and boundary conformance vectors.

Not implemented:
- actual capsule parsing/download and cryptographic signature verification;
- physical/virtual disk enumeration, partition and filesystem snapshot creation;
- durable native snapshot writes, ordered flushes, read-back hashing and storage manifests;
- atomic inactive-slot writes, boot-entry changes, reboot or target boot-health probes;
- kernel process/service startup or privileged recovery execution;
- power-loss and real-hardware recovery qualification.

DAK's current Stage 1 kernel halts before a user session and does not start a native system-service manager. The policy contract therefore does not mean DAKOS can yet create a real system restore point or migrate a running installation. Those capabilities require a Pytyliki/native provider, kernel capability enforcement, crash-safe storage and QEMU plus supported-hardware evidence. Existing Illidia snapshots remain user-session checkpoints only.

## 7. Conformance

The regression suite is tests/reaper/capsule_migration_tests.rpr. CI must:
- syntax-check both policy modules;
- run the conformance file through the Reaper reference runtime;
- run the same conformance file through the Reaper VM;
- retain existing installer, updater, storage, boot and system-platform suites.

A passing Reaper suite proves policy behavior for its tested records only. It does not prove the native provider or physical-media recovery.
