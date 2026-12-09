# Digital Necropolis — Folder Command Deck

**Purpose:** archive and recovery workflow for versioned system artifacts, diagnostic evidence, offline creative assets, service snapshots and research records.

**Maturity:** Reaper lifecycle policy and responsive view-model layer are present; trusted durable storage, digest/signature providers, authenticated IPC, durable journal and native shell renderer remain integration requirements.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Navigate archive operations and lifecycle | Stage, verify, seal, replicate, restore, index, scrub, journal audit, retention, legal hold, worker management |
| **Center — Context Workbench** | Build and preview a typed request for one capsule generation | Capsule descriptor, owner principal, object generation, parent lineage, quota/expiry, operation plan and confirmation |
| **Right — Live State, Schema & Execution Log** | Distinguish policy output from trusted provider evidence | Capsule schema, lifecycle state, digest/signature attestation, capability-ticket result, journal sequence, provider readiness and recovery log |

## Capability Index

- **Capsule validation:** validates the fixed descriptor fields, identity, generation, media type, size, lifecycle, storage class, retention, legal hold and lineage constraints.
- **Lifecycle policy:** applies the explicit state-transition matrix; generic state-setting cannot bypass dedicated verify, replicate, restore, quarantine or expiry operations.
- **Restore planning:** creates a new archive ID/generation and preserves the source capsule as parent; the original last-known-good object is not replaced.
- **Replica planning/commit policy:** requires independently verified digest, byte count and capability ticket before a replica may be marked healthy.
- **Retention/legal hold:** legal hold blocks expiry/deletion; expiry is a review state and deletion requires a separate capability and explicit confirmation.
- **Worker policy:** purpose allowlist, attenuated parent capability, TTL up to 30 days, operation quota and revocation plan.

## Context Workbench

Every request uses the typed native request contract and must show principal, operation, object ID/generation, request ID/sequence, confirmation bit and plan. A preview is only a Reaper policy result. A trusted provider must independently revalidate the kernel capability handle, generation, quotas, expiry, legal hold, replay sequence and operator confirmation before durable mutation.

## Live State, Schema & Execution Log

- **Observed:** only provider-attested bytes, digest, signature, object-store result, authenticated IPC response and durable journal evidence.
- **Derived:** Reaper lifecycle decision, retention/worker admission and restore/replica plan.
- **Pending:** durable archive storage provider, SHA-256 provider, signature provider, authenticated IPC bridge, durable append-only journal and native shell renderer.
- **Unknown:** payload existence, content digest, publisher trust and durable commit until their respective trusted providers return validated evidence.

Network replication remains disabled by default. Archived payloads are not executed, extracted or installed by indexing. Restore creates a new generation and retains lineage.

## Safety and host boundary

Reaper policy is not a kernel authorization token and cannot mint capabilities. The host revalidates the authenticated principal, capability ticket, object generation, quotas, expiry, legal hold, sequence and explicit confirmation before every write. Failed verification must leave the last-known-good archive untouched.

## Verification status

Use the Reaper source-level tests and manifest/schema validators for policy evidence, and separately report native provider, authenticated IPC, durable journal and real restoration tests. The current manifest does not claim those host adapters are implemented.
