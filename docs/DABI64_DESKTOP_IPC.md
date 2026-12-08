# DAK DABI64 System IPC foundation

**Status:** the C11 bounded endpoint and system bridge coordinator are implemented in the feature branch; host CTest and repository CI evidence are pending. Syscall delivery, scheduler-owned caller lookup, endpoint registry, wait-queue wakeups and hardware-backed service execution remain separate integration stages.

## Shared ABI source

The wire contract is the DAK-owned DABI64 v1 request/response layout at native/reaper/include/dak/reaper/dabi64_desktop.h. CMake links the endpoint to dak_reaper_system_abi, which owns the DAK system-operation catalogue and validators. ABI v1 field sizes and offsets are not changed by the System Bridge increment.

Although the historical type names contain Desktop, the operation validator resolves every registered DakSystemOperation, including process, thread, synchronization, filesystem, clock, network, crypto and desktop domains. The old CMake target duckos_desktop_ipc is retained as a compatibility target name; dak_system_ipc is the canonical alias.

## Endpoint model

An endpoint connects exactly two kernel-owned principals: owner and peer. Each principal is a task identifier plus generation, preventing a recycled task ID from inheriting an older endpoint.

Each endpoint owns two bounded FIFO queues:
- owner-to-peer;
- peer-to-owner.

Every queue uses trusted, non-overlapping slot storage supplied by kernel/service code. Frames never contain queue pointers, task identity or capability authority claims.

## Message kinds

- **Request:** DABI64 Request v1; next per-sender sequence required; one response-pending entry is allocated.
- **Event:** DABI64 Request v1; next per-sender sequence required; no response is permitted.
- **Response:** DABI64 Response v1; correlated to a request previously received by the sending side. The established response layout has no sequence field.

Requests and events accept every registered DAK system operation. Unknown operations and malformed frames are rejected. Frame and payload sizes are bounded by the existing DABI64 v1 limits.

## Admission rules

The endpoint primitive validates frame structure, queue capacity, sender membership and sequence order. It exposes admission callbacks before queue publication and before queue consumption.

The System Bridge binds four Capability Ledger grants to the exact endpoint object ID and generation:
- owner SUBMIT and READ;
- peer SUBMIT and READ.

Each grant must cover the full frame range. On send or receive, the coordinator obtains the next sequence from the capability record, reserves the actual frame byte count and one operation, then commits. Send admission commits before the queue publishes a new tail/count. Failed admission leaves the queue unchanged and clears the unpublished slot. A full queue is rejected before consuming capability quota.

Unmatched or expired responses are consumed and zeroed, never delivered as application data. Request deadlines are exclusive (now >= expires_at). Duplicate pending request IDs are rejected.

## Concurrency and syscall boundary

The queue and coordinator are bounded but not internally lock-free. The owning kernel service must serialize endpoint operations and must not call them from NMI context. Cross-CPU locking and scheduler wait/wakeup integration are not implemented by this increment.

Caller identity and capability handles are supplied to this internal API by trusted kernel code. A future syscall adapter must derive identity from the current scheduler task and resolve opaque handles through a process-owned table; it must not copy task IDs, generations or raw ledger handles from user memory.

## Verification targets

CTest now includes:
- dak-capability-ledger — native capability reserve/commit/revoke behavior;
- dak-system-ipc-transport — DABI64 request/response/event transport and bounded FIFO rules;
- dak-system-bridge-contracts — capability admission, request correlation, deadlines and denial paths.

See docs/DAK_SYSTEM_BRIDGE_V1.md for the full contract, limitations and verification commands.
