# Digital Necropolis OS Application v1

**Repository:** Ivan-VHS/DAK  
**Application ID:** `dak.digital-necropolis`  
**Implementation language:** Reaper  
**Surfaces:** desktop, tablet and mobile  
**Application maturity:** Reaper policy and view-model layer implemented; native host integration pending  
**Architecture owner:** DAK / Reaper

## 1. Product interpretation

Digital Necropolis is an archive and recovery application for versioned system artifacts, diagnostic evidence, offline creative assets, service snapshots and research records.

The supplied fiction is mapped to normal, testable operating-system concepts:

- a "capsule" is a versioned immutable archive object;
- the "main capsule repository" is a generation-aware object store;
- "replicas" are isolated, task-specific workers or redundant byte-preserving archive copies;
- "citadel drones" are supervised maintenance jobs for verification, index repair, replica scrubbing and capacity reporting;
- the "digital panel" is the authenticated application shell;
- "paper, cassette and implant" are archive storage classes and bounded local indexes/caches.

This implementation does not scan, upload, reproduce or preserve human consciousness. It does not provide biological cryopreservation, identity duplication, autonomous robots or unrestricted network access.

## 2. Reaper source map

| File | Ownership | Implementation |
|---|---|---|
| `dak/system/digital_necropolis/capsules.rpr` | Data model and lifecycle | Capsule validation, stable IDs, generation checks, lineage, transition policy, retention, legal hold, delete and restore decisions |
| `dak/system/digital_necropolis/service.rpr` | Backend control plane | Capability-aware routing, typed provider requests, source preflight, scrub/journal audit, host result validation, storage path admission and bounded job dispatch |
| `dak/system/digital_necropolis/workers.rpr` | Maintenance worker policy | Purpose allowlist, parent-capability attenuation, TTL <= 30 days, operation quota and revocation plans |
| `dak/system/digital_necropolis/app.rpr` | Application entrypoint | App manifest, route orchestration, typed backend plans and native shell integration boundary |
| `policy/specs/ui/digital_necropolis.rpr` | Frontend view-model policy | Screen catalog, view-model assembly, responsive desktop/tablet/mobile layouts, navigation, actions and accessible UI contract |
| `policy/specs/services/digital_necropolis.rpr` | Service lifecycle policy | Dependency readiness, restart rules, bounded worker admission and activation gate |
| `policy/specs/nexus/services.rpr` | System service registry | NEXUS service identity and component dependency policy |

The DAK application manifest is `apps/digital-necropolis/manifest.v1.json`; its strict schema is `schemas/dak.digital-necropolis-app.v1.schema.json`. The Reaper UI output is checked against `schemas/dak.digital-necropolis-view-model.v1.schema.json`. Capsule tuples use `schemas/dak.digital-necropolis-capsule.v1.schema.json`; typed native requests use `schemas/dak.digital-necropolis-host-request.v1.schema.json`; replica descriptors use `schemas/dak.digital-necropolis-replica.v1.schema.json`.

## 3. Capsule record

The Reaper-owned capsule descriptor is a fixed 16-field tuple:

| Index | Field | Meaning |
|---:|---|---|
| 0 | schema | `dak.digital-necropolis.capsule.v1` |
| 1 | archive_id | Stable, non-reused archive identifier |
| 2 | generation | Positive integer generation |
| 3 | subject_kind | Machine snapshot, device evidence, audio asset, system image, research claim, etc. |
| 4 | repository | One of the six Ivan-VHS provider repositories |
| 5 | revision | 40- or 64-character source revision |
| 6 | locator | Opaque provider locator; native VFS resolves and validates it |
| 7 | media_type | Payload media type |
| 8 | size_bytes | 0 through 4 GiB per v1 descriptor |
| 9 | sha256 | Expected 64-character content digest |
| 10 | lifecycle | Current archive lifecycle state |
| 11 | storage_class | hot, warm, cold or offline |
| 12 | retention_until_day_utc | Exclusive retention boundary in UTC days |
| 13 | legal_hold | Prevents automated expiry/deletion |
| 14 | owner_principal | Owning authenticated principal |
| 15 | parent_archive_ids | Up to 64 immutable lineage references |

The contract validates the descriptor's structure and size bounds. Payload bytes, content digests, signatures, locator resolution and kernel capability tickets are verified by trusted DAK host providers. Reaper does not pretend that a text descriptor proves that a file exists or that a digest has been computed.

### Lifecycle

`staged -> verified -> sealed -> replicated`

Recoverable states include `degraded`, `restore_pending`, `restored` and `quarantined`; retention can mark an eligible sealed/replicated artifact `expired`. The transition matrix is explicit. A generic state setter cannot bypass the transition policy.

Restore creates a new archive ID and generation, records the source capsule as a parent, and is not activated until the provider verifies the restored payload. A failed restore must not replace the last-known-good source object.

### Retention

Legal hold blocks expiry/deletion. Expiry is a review state, not an implicit delete. Destruction requires an explicit user confirmation and a separate `archive.delete` capability.

## 4. Backend operations

The backend exposes these policy operations:

- `archive.stage.validate` (read-only source preflight)
- `archive.stage`
- `archive.verify`
- `archive.seal`
- `archive.replicate` (creates a destination-bound replica plan; the host must return a separately verified replica result before marking the replica healthy)
- `archive.replicate.commit` (marks a replica verified and the source capsule replicated only after digest, byte count and capability-ticket validation)
- `archive.restore`
- `archive.restore.activate`
- `archive.index`
- `archive.scrub`
- `archive.journal.audit` (validates append-only journal sequence and recovery index)
- `archive.expire`
- `archive.delete`
- `archive.quarantine`
- `archive.retention.manage`
- `archive.journal.write`
- `archive.worker.create`, `archive.worker.activate`, `archive.worker.revoke`

Every mutation is capability-gated and returns a Reaper plan. Expiry is a dedicated operation that checks the retention boundary and legal hold; a generic lifecycle transition cannot set `expired`. Legal-hold placement and release are separate confirmed metadata operations. Generic transitions are restricted to `verified -> sealed`; verification, replication, restore activation, quarantine and expiry use dedicated operations with their own evidence and parameters. The typed provider request format is:

`[schema, version, request_id, sequence, operation, archive_id, principal, confirmed, plan]`

The native provider persists the last accepted sequence for each principal and rejects replays and sequence gaps. The `confirmed` bit is part of the signed/validated request envelope; a host must not infer confirmation from the UI screen alone. It also revalidates the process-owned kernel capability handle, object generation, operation quota, byte quota, expiry, legal hold and user confirmation before making a durable change. Reaper routing is not itself a kernel authorization token.

## 5. Workers and maintenance

Workers are short-lived service tasks, not human replicas. Allowed purposes are:

- catalog indexing;
- integrity scrubbing;
- metadata comparison;
- restore preflight.

The worker policy allows only attenuated `archive.read`, `archive.index`, `archive.verify` and `archive.derive` capabilities. It rejects write, delete, execute, delegate, network and root authority. Each worker has a maximum 30-day lifetime and a finite operation quota. The native DAK supervisor must enforce process isolation, cancellation, actual quota accounting and revocation.

## 6. Frontend view models

The Reaper presentation module exposes nine screens:

| Screen | Primary panels |
|---|---|
| Dashboard | Storage pools, capsule summary, integrity health, retention alerts, recent events |
| Capsules | Search/filter, capsule list, generation badge, lineage preview |
| Capsule detail | Metadata, provenance, integrity, lineage, retention and actions |
| Import | Source selection, metadata, integrity preview and stage confirmation |
| Integrity | Verification queue, digest/signature status and quarantine results |
| Recovery | Source capsule, target generation, restore preview and confirmation |
| Workers | Worker purpose, scope, expiry, quota and revoke action |
| Retention | Storage tiers, retention calendar, legal holds and expiry review |
| Audit | Append-only timeline, journal sequence, digest chain and provider results |

### Responsive layout policy

- **Mobile:** 320–767 px, bottom navigation, 56 px primary touch target and compact single-column layout.
- **Tablet:** 768–1279 px, compact navigation rail, two-column workspace and 48 px primary touch target.
- **Desktop:** 1280 px and wider, side rail and three-column inspector workspace. Touch-first desktop uses the larger hit target.
- Text scale is bounded from 75% to 200%; reduced-motion and keyboard-navigation affordances are part of the returned view model.

The UI file returns a versioned `dak.digital-necropolis.view.v1` view model. It does not draw native widgets. The authenticated DAK shell is responsible for rendering that model, accessibility-tree integration, focus management, input routing and native window lifecycle.

## 7. Host adapters and current maturity

The app manifest explicitly records the host boundary:

| Adapter | Current contract state | Missing implementation |
|---|---|---|
| Capability ledger | Existing kernel contract | Process-owned handle bridge from archive service into kernel ledger |
| Archive service | Integration pending | Durable user-space object store, immutable generation writes and recovery |
| SHA-256 provider | Not implemented | Trusted hashing over actual payload bytes |
| Signature provider | Not implemented | Key custody, signer verification and revocation policy |
| Audit journal | Integration pending | Ordered flush, durable commit marker and crash recovery |
| Native shell renderer | Not implemented | Desktop/tablet/mobile renderer for Reaper view models |

Network replication is disabled by default. No root worker, direct hardware actuation, automatic driver execution, archive payload execution, microphone capture or credential storage is exposed.

## 8. Verification

Reaper conformance fixtures:

- `tests/reaper/digital_necropolis_tests.rpr`
- `tests/reaper/digital_necropolis_nexus_tests.rpr`

The `.github/workflows/reaper-contracts.yml` workflow runs source checks and both fixtures on the Reaper reference runtime and VM engine. The tests cover capsule validation, duplicate IDs, lifecycle transitions, digest-result admission, retention/legal hold, restore lineage, capabilities, path traversal, journal admission, worker TTL/quota, screen breakpoints, app routing and NEXUS registration.

A CI workflow being configured is not evidence that its run passed. Merge readiness requires a successful run plus native provider/renderer implementation and integration tests.

## 9. NEXT-10 delivery horizon

1. **Verified in branch:** product boundaries, schemas, Reaper capsule model and operation surface.
2. **Implemented in branch; CI pending:** lifecycle and typed host plans.
3. **Implemented in branch; CI pending:** worker constraints and service dependency gate.
4. **Implemented in branch; CI pending:** nine-screen desktop/mobile view-model policy.
5. **Implemented in branch; CI pending:** DAK NEXUS registration and app manifest.
6. **Implemented in branch; CI pending:** reference-runtime and VM Reaper test fixtures.
7. **Pending:** native object storage, generation-safe writes, SHA-256/signature providers and durable journal.
8. **Pending:** authenticated IPC and kernel capability-handle bridge.
9. **Pending:** actual native shell renderer for desktop and mobile platforms.
10. **Blocked until 7–9:** end-to-end restore/replication, crash-injection and device smoke tests.

**Release status:** Reaper application/control-plane implementation is in this branch. It is not yet a standalone bootable desktop/mobile OS service because the native archive provider and shell renderer are not implemented.
