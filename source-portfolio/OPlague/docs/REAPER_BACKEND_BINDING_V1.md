# Reaper Backend Binding v1 — OPlague

**Binding:** `RPR-FED-004` · **Adapter:** `oplague.local`  
**Canonical contract:** [Reaper Backend Federation v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_BACKEND_FEDERATION_V1.md)  
**Machine-readable binding:** `.architecture/reaper-backend-binding.v1.json`

## Responsibility

OPlague remains a local Windows diagnostics and gaming-performance workbench. It owns device/package evidence, inspection reports, snapshots and reversible local profile transactions. Reaper supplies the shared typed request contract and the native FFI boundary; OPlague keeps its domain-specific validation and evidence semantics.

## Backend flow

`Reaper typed request → capability and ABI admission → OPlague inspection use case → bounded local parser / evidence transaction → versioned report`

The adapter may expose read-only inspection and local transaction operations. It does not reinterpret device evidence as permission to alter the operating system.

## Required invariants

- Package and PE inspection remains bounded by input size, archive depth, entry count and decompressed size.
- Snapshot mutations use schema version and generation checks; stale writes return a conflict.
- Repeating a mutation must not duplicate or silently overwrite committed state.
- Device/package inspection remains read-only.
- Any reversible profile apply operation requires explicit user approval and records the prior state.
- Signature verification and hardware-ID matching never become an automatic driver approval decision.
- Plugin discovery remains metadata-only until a separate trust and sandbox contract exists.
- Network transport remains disabled.

## Existing integration and remaining work

The repository already has a Reaper FFI route and Reaper-authored device/plugin/inspection policy fixtures. The backend engineering profile correctly records the local evidence and transaction paths as partial where persistence, concurrency or capacity evidence is absent.

Next implementation gates are bounded worker scheduling, cancellation/backpressure, durable transaction semantics where needed, and end-to-end evidence provenance. Those gates must be tested against OPlague source; a Reaper contract pass alone does not prove them.
