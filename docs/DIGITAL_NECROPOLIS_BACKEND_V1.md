# Digital Necropolis — DAK Storage Service v1

**Role:** User-space archive storage and maintenance service for the Reaper-led federation.  
**Status:** Service contract only; no archive daemon or new kernel storage path is claimed.

## Purpose

DAK provides the operating-system boundary for local archive objects, storage volumes, replicas, integrity scrubbing and restore requests. Reaper remains the owner of domain policy. DAK enforces access through its existing capability model.

The archive stores system and application artifacts, not human consciousness. A maintenance "drone" is represented by a supervised user-space worker with a fixed job, capability set, quota and expiry. It is not an autonomous physical robot or a privileged kernel task.

## Existing implementation to reuse

- The kernel capability ledger already models principals, object generations, resource ranges, rights, quotas, expiry, revocation and stale handles.
- `dak/system/audit.rpr` defines an append-only, sequence-linked audit policy; durable storage and authenticated digest computation are delegated to a provider.
- The signed content-manifest schema binds publisher identity, file hashes and attribution.
- System services are already separated from the freestanding kernel and Reaper policy layer.

Do not move archive indexing, networking, package interpretation, retention scheduling or application policy into the kernel.

## Provider contract

Provider ID: `dak.archive_service`  
Domain schema: `schemas/dak.digital-necropolis-domain.v1.schema.json`

The DAK profile records the storage object ID and generation, content-manifest reference, storage class, volume, replica count, last scrub time, kernel principal/generation, capability handle reference, requested operation and manifest-signature state.

The common Reaper envelope remains authoritative for source lineage, schema version, retention, archive lifecycle and repository provenance.

## Service boundaries

### Control plane — Reaper

Validates archive records, decides whether stage/seal/replicate/restore/expire transitions are permitted, and produces bounded storage requests.

### Authorization — DAK

Maps a Reaper request to a process-owned capability handle. It verifies principal and object generations, rights, range, quota, expiry and revocation at the operation boundary. A capability handle is not a cryptographic bearer token.

### Storage provider — DAK user space

Owns actual file/object I/O, content-addressed paths, manifests, redundancy, scrubbing, and recovery. It never treats possession of a catalog ID as authorization.

### Maintenance worker

Consumes a bounded queue of explicit jobs such as verify-replica, scrub-object, rebuild-index or report-capacity. Each job has a time budget, operation quota, cancellation path, audit event and limited capability set.

## Required operations

- `archive.open`: read access after principal/object generation and range checks.
- `archive.put`: explicit write capability, bounded byte quota and verified content manifest.
- `archive.verify`: compare actual object digest with the signed/declared manifest.
- `archive.replicate`: destination generation and independent verification before the replica is marked healthy.
- `archive.restore`: create a new generation; never silently replace the active last-known-good image.
- `archive.scrub`: inspect an object without changing its payload; record errors and replica health.
- `archive.expire`: require Reaper retention approval, no legal hold and an explicit delete capability.

## Invariants

1. The freestanding kernel exposes capability-gated object access, not a general archive API.
2. User-space storage owns persistence and network operations.
3. Read access does not imply write, execute, delete, delegate or network rights.
4. A derived worker receives a subset of grants and cannot self-delegate.
5. All storage requests are bound to object generation; stale handles fail closed.
6. Manifest signature state is explicit; unsigned is not equivalent to verified.
7. Scrubbing and replication preserve bytes; transcoding or content mutation creates a new archive object.
8. Every maintenance job is bounded, cancellable and auditable.
9. Failed restore/replication never replaces the last healthy generation.
10. No physical temperature, ventilation, floor, ceiling or connector control is implied.

## Infrastructure translation

The vertical server stack becomes logical pools and failure domains. Natural cooling, reinforced structures and active cables remain physical-infrastructure concerns. DAK can report supported read-only power, temperature, topology and volume-health telemetry, but telemetry does not grant device-control capabilities.

The "paper/cassette/implant" metaphor becomes storage-class migration, offline export and bounded local caches. DAK does not claim zero-power memory, indestructible media or millennial retention.

## NEXT-10 implementation horizon

| Stage | Deliverable and gate | Confidence | Status |
|---|---|---:|---|
| 1. Domain schema | Storage object and capability metadata validate strictly | High | In progress |
| 2. Reaper request binding | Typed request maps to a known operation and archive generation | Medium | Predicted |
| 3. Capability mapping | Every operation maps to the minimum DAK right and resource type | High | Predicted |
| 4. User-space object provider | Open/put/read paths remain outside freestanding kernel code | Medium | Predicted |
| 5. Manifest verification | File hashes and signer state are independently checked | Medium | Predicted |
| 6. Replica worker contract | Bounded jobs have quotas, expiry, cancellation and audit records | Medium | Predicted |
| 7. Recovery protocol | Restore uses a new generation and retains last-known-good state | Medium | Predicted |
| 8. Scrub scheduler | Scrub is read-only, rate-limited and reports unknown values honestly | Medium | Predicted |
| 9. Failure-domain tests | Stale handles, revoked grants, partial copies and disk errors fail closed | High | Predicted |
| 10. Federation conformance | DAK service passes shared archive and Reaper lifecycle fixtures | Low | Predicted |

### Known / inferred / unknown

- **Known:** DAK has a capability ledger, service policy and signed content-manifest contract.
- **Inferred:** a separate user-space service can implement archive storage without extending kernel privilege.
- **Unknown:** file/object provider, encryption/key-management service, IPC transport, volume layout, redundancy target and restore SLO.

## Non-goals

No kernel-resident cloud service, unrestricted root agent, autonomous device actuation, remote filesystem mount, bootloader/firmware mutation, unbounded background process or physical server-room robot is introduced.
