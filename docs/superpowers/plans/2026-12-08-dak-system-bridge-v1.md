# Plan: DAK System Bridge v1

Date: 2026-12-08

## Outcome

Extend DAK's existing kernel-owned DABI64 IPC into a generic Shell-to-Kernel and service-to-service system transport, gated by the existing Capability Ledger. Preserve the Request/Response v1 ABI, the existing operation catalogue and the internal-only endpoint contract.

## Repository-grounded constraints

- C11 is the implementation standard for the endpoint coordinator and capability ledger. Existing DAK system ABI sources remain C17.
- Reaper remains the policy-contract language; DAK-owned native execution is C.
- Request and response wire layouts are fixed-width DABI64 v1 and remain unchanged.
- Queues are bounded, kernel-owned, externally serialized and heap-free.
- Principals are (task_id, generation) values resolved by trusted kernel code.
- Endpoint admission requires exact IPC_ENDPOINT object/generation binding and READ/SUBMIT rights.
- No placeholder crypto, arbitrary retries, false hardware claims or user-controlled authority fields.

## Implementation slices

1. **Freeze the boundary:** preserve ABI layouts and generic operation catalogue; document message kinds and the endpoint identity contract.
2. **Transport generalization:** add Request/Response/Event envelope handling and a queue admission callback before publication/consumption.
3. **Capability integration:** bind four READ/SUBMIT handles to endpoint owner/peer; reserve and commit byte and operation quota before side effects.
4. **Correlation:** add fixed-capacity pending/replyable tables, duplicate rejection, exclusive request deadlines and one-way events.
5. **Recovery and hygiene:** consume-and-zero late/unmatched responses; preserve queue state on denied reads; retain queued data when the reader buffer is too small.
6. **Build wiring:** add C11 targets and compatibility alias; link DAK-owned native DABI64 validation and catalogue.
7. **Regression tests:** transport, capability, backpressure, sequence replay, revoke, pending capacity, timeout and response correlation.
8. **Reaper policy:** mirror endpoint, message-kind, capability admission, bounded-queue and response-correlation decisions.
9. **Operations documentation:** define concurrency ownership, syscall integration boundary and unimplemented hardware/network features accurately.
10. **Final review:** inspect full tree diff, run native and Reaper checks where the environment permits, record CI evidence and remaining gaps.

## Acceptance criteria

- Existing DABI64 Request/Response v1 size and offsets do not change.
- A non-registered operation or malformed frame cannot enter a queue.
- A request/event sequence advances exactly once only after successful publication.
- A full queue does not consume capability quota or advance the queue sequence.
- Revoked/expired/mismatched READ or SUBMIT grants cannot publish or consume a message.
- A response can be sent only after a request has been received by that side.
- Duplicate, unmatched and expired responses are never exposed to the client.
- Every denial path leaves either the queue untouched or consumes-and-zeroes only a message that policy explicitly marks undeliverable.
- CTest and Reaper checks are registered and their execution results are reported exactly.

## Known / Inferred / Unknown

- **Known:** DAK already has a bounded two-principal FIFO, DABI64 v1 validators, a system operation catalogue and a fixed-capacity Capability Ledger.
- **Inferred:** the endpoint queue is intended to be serialized by its owning kernel service, as documented by its internal API contract.
- **Unknown:** the production scheduler, syscall dispatcher, user-process handle table, cross-CPU lock implementation and kernel wait queues are not yet connected to this API.

## Current verification boundary

The execution environment cannot clone the GitHub repository, so a full local configure/build/test has not been claimed. Native tests are registered in CTest and must be confirmed by CI for the feature commit. No QEMU boot, hardware, cross-CPU concurrency or user-mode syscall test is claimed.
