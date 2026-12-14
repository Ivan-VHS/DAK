# ClipVault v1 — Reaper-native DAK contracts

**Source language:** Reaper (.rpr) only.  
**Status:** executable Reaper reference-runtime and VM contracts; privileged kernel, durable-media and MORA host execution remain separate gates.

ClipVault is the local DAK library for text fragments explicitly selected by the user. The system must never capture every clipboard change automatically.

## Reaper source map

| Reaper source | Responsibility |
|---|---|
| kernel/reaper-heritage/clipvault_kernel.rpr | Bounded record model, profile ownership, revisions, access decisions, pinning, tombstones, deterministic eviction and durable-receipt-gated state application |
| kernel/reaper-heritage/clipvault_storage.rpr | Ordered write/flush/prepare/commit phases, journal validation, recovery, checkpoint/compaction decisions, read-only degradation and tombstone GC |
| kernel/reaper-heritage/clipvault_ipc.rpr | DABI64 request checks, trusted caller context, capabilities, sequence/replay checks, queue limits and backpressure |
| desktop-native/reaper/clipvault_desktop.rpr | MORA desktop view-model contract, explicit clipboard import, action mapping and unsaved-draft rules |
| tests/reaper/clipvault_tests.rpr | Positive/negative, persistence protocol, profile isolation, capacity and pressure fixtures |
| mora/reaper/clipvault.v1.json | Versioned MORA/Reaper integration descriptor and implementation maturity |

## Bounded workload contract

The initial policy profile supports at most 512 live records, 16 KiB per text payload, 8 MiB of aggregate live text payload, a 4,096-event journal, 128 queued requests, a 1 MiB aggregate IPC mailbox and 16 outstanding requests per client.

Pinned entries are never selected for eviction. If all capacity is pinned or protected, the service must return backpressure instead of discarding user data. Tombstones are reclaimed only after a durable checkpoint covers their revision and older readers have moved past it.

## Durable write and recovery protocol

A mutation is not visible merely because a client requested it. The storage adapter must confirm these ordered phases:

1. Write the payload and verify its digest.
2. Flush the payload to stable media.
3. Append and flush the prepare record.
4. Append and flush the commit marker.
5. Return a generation-bound durable commit receipt.
6. Only then publish the new entry revision to readers.

Recovery restores a verified checkpoint and replays only transactions with a complete, ordered, durable payload/prepare/commit chain. Uncommitted tails remain invisible. Invalid sequence, digest or volume-generation data is quarantined. Compaction is deferred while transactions, readers or writers are active; it requires a flushed checkpoint and retention of the previous checkpoint until the atomic slot switch is complete.

The digest is an integrity value supplied and verified by a trusted storage adapter. The Reaper policy does not pretend to implement a cryptographic hash or a physical flush.

## Security and IPC

DABI64 request frames contain no trusted process identity or self-issued capability mask. The kernel must derive PID, process generation, profile and capability grants from its own task/handle tables. Each request is checked for ABI version, operation, reserved flags, payload size, request identity and sequence freshness.

Identical retries may return a cached response without repeating the mutation. Reusing a request ID with changed content is rejected. Full queues return backpressure; they do not grow without bound. A disconnect never converts an uncommitted operation into a committed one.

## MORA desktop contract

The desktop model provides a Ctrl+Shift+V open action, explicit import of selected text, title/body editing, search, list/read, copy-back, pin/unpin and delete command mapping. A clipboard change alone does nothing. If the transport disappears while an editor draft is dirty, the draft remains local and the UI must clearly say that it is not saved.

The descriptor uses provisional operation identifiers until they are registered in the authoritative Reaper System Runtime catalogue. A MORA renderer and trusted host transport must bind those requests to the future kernel service.

## Verification

The dedicated GitHub Actions workflow runs tests/reaper/clipvault_tests.rpr on both the existing Reaper reference runtime and Reaper VM. These checks exercise deterministic policy behavior and synthetic adapter receipts; they are not physical disk, QEMU, SMP or GUI evidence.

## Hard implementation boundary

This increment authors the ClipVault subsystem in Reaper only. It does not add C, C++, Python or JavaScript implementation source.

The current Reaper native AOT backend supports only a scalar subset and does not natively compile the lists, modules and service effects used here into an ELF kernel module. The active DAK boot kernel also lacks the complete user-mode execution boundary, writable block-device/filesystem stack, authenticated DABI64 IPC transport and a running MORA Reaper renderer. Therefore these .rpr sources are executable reference/VM contracts, not a claim that the present boot kernel already executes ClipVault or persists data to a physical disk.

The next native milestones must be implemented in Reaper itself: typed ownership and storage effects, a verified native IR for bounded collections and message passing, a freestanding Reaper backend/object emitter, and target-checked syscall/driver bindings. Only after those stages and hardware/VM evidence can this contract be promoted to an active persistent kernel service.
