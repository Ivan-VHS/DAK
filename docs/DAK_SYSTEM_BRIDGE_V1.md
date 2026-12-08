# DAK System Bridge v1

**Status:** implementation submitted on branch feat/dak-system-bridge-v1-20261208; native host tests are wired into CTest, but a full repository build and CI result are not yet recorded.  
**Owner:** DAK native system services  
**Wire contract:** existing DABI64 Desktop Request/Response v1 layout  
**Native language:** C11  
**Policy language:** Reaper

## Purpose

DAK System Bridge is the bounded communication path between system-shell services and kernel-owned services. It generalizes the existing two-party desktop IPC queue so that the transport can carry any operation registered by the DAK system-operation catalogue: process, thread, synchronization, filesystem, clock, network, crypto and desktop operations.

It does not create a second transport, duplicate operation IDs, invent a new syscall table, or expose kernel pointers. The bridge composes:

1. the existing kernel-owned, fixed-capacity foundation/desktop_ipc FIFO endpoint;
2. DAK-owned DABI64 v1 request and response validation;
3. the kernel Capability Ledger for endpoint SUBMIT and READ admission;
4. bounded request correlation, response eligibility and exclusive deadlines;
5. the Reaper policy mirror for IPC metadata and routing decisions.

## Message kinds

| Kind | Wire form | Sequence | Reply tracking |
|---|---|---|---|
| Request | DakDabi64DesktopRequestV1 | Strict per-sender next sequence | Creates one pending response entry |
| Event | DakDabi64DesktopRequestV1 | Strict per-sender next sequence | One-way; cannot be answered |
| Response | DakDabi64DesktopResponseV1 | No wire sequence field in ABI v1 | Must match a request previously received on that endpoint side |

The operation is validated against dak_system_operation_find(). Unknown or unregistered operations are rejected. Both headers retain the established fixed-width DABI64 v1 layout and 64 KiB payload ceiling.

## Admission and authority

An endpoint connects exactly two kernel-owned principals. Each principal is the pair (task_id, generation); task identifiers alone are never trusted because an identifier may be reused.

At bridge initialization, the kernel service supplies four capability handles:
- owner SUBMIT;
- owner READ;
- peer SUBMIT;
- peer READ.

Each grant must identify the same IPC_ENDPOINT object ID and object generation as the endpoint, cover the complete maximum frame range, and belong to the exact endpoint principal.

For every send or receive, the bridge obtains the next sequence from the Capability Ledger, reserves the actual frame byte count and one operation, then commits the reservation. On an outgoing send, the reservation is committed inside the queue admission callback before the slot becomes visible. If authorization fails, the slot is cleared and the queue sequence is unchanged. A full queue is detected before the callback, so backpressure does not consume capability quota.

The bridge never accepts caller identity, task generation, capability handles or endpoint pointers from a user frame. The kernel syscall adapter must resolve the current process and process-owned handles from trusted scheduler state.

## Request and response lifecycle

- Sending a request reserves one of 16 fixed pending entries before publication.
- Duplicate in-flight request IDs are rejected.
- Pending entries have an exclusive deadline: now >= expires_at is expired.
- A request becomes replyable on the receiving side only after a valid, authorized receive.
- A response may be sent only by the side that received the matching request.
- A matching response is delivered once and clears the original pending entry.
- An unmatched or late response is removed from the queue and its destination buffer is zeroed; it is not exposed to the caller.
- The periodic maintenance call reaps expired pending entries. It does not invent retries or silently resend operations.

## Resource and concurrency bounds

- Queue depth: at most 8 slots per direction (the endpoint's caller-supplied bounded capacity).
- Pending and replyable request entries: 16 per side.
- Frame size: at most 40-byte Request header plus 64 KiB payload; Response frames are validated against their 32-byte header and the same payload ceiling.
- No dynamic allocations are performed by the bridge or queue.
- Queue and bridge calls are externally serialized by the owning kernel service. They are not lock-free and must not be called concurrently without that serialization. NMI context is unsupported.
- Queue storage is supplied by trusted kernel/service code and must not overlap.

## Native interfaces

Primary files:
- foundation/desktop_ipc.h and foundation/desktop_ipc.c — bounded transport, endpoint identity and admission callbacks;
- kernel/core/system_bridge.h and kernel/core/system_bridge.c — capability-gated System Bridge coordinator;
- kernel/core/capability_ledger.h and kernel/core/capability_ledger.c — existing capability authority;
- native/reaper/include/dak/reaper/dabi64_desktop.h — canonical DABI64 request/response contract;
- native/reaper/include/dak/reaper/system.h — canonical operation catalogue;
- policy/specs/services/ipc_contract.rpr — Reaper policy mirror.

dak_system_ipc is the canonical CMake alias. The historical duckos_desktop_ipc target name remains as a compatibility surface.

## What is not claimed

This increment supplies a host-testable transport and coordinator. It does not yet connect the endpoint to:
- a live syscall dispatcher or scheduler-owned current-task lookup;
- a production endpoint registry or process-owned handle table;
- kernel wait queues, scheduler wakeups or cross-CPU locking;
- physical shared-memory mapping, lock-free ring buffers or zero-copy DMA;
- GPU, audio, VFS, NIC or device-specific service handlers;
- authenticated encryption, key exchange, packet HMAC or a network transport.

The DABI64 desktop type name is retained for ABI compatibility; its validated operation catalogue is system-wide. No encryption mode is advertised until a real kernel crypto provider and versioned authenticated wire contract are integrated.

## Verification

CTest targets added:
- dak-capability-ledger;
- dak-system-ipc-transport;
- dak-system-bridge-contracts.

Coverage includes DABI64 request/response validation, generic registered operations, events, sequence replay, queue backpressure, capability binding and revocation, quota preservation on a full queue, read denial preserving queued data, duplicate/unmatched responses, request expiry and zeroization.

Required local checks:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

Run policy/tests/system_bridge_tests.rpr with the pinned Reaper reference runtime and VM; the suite imports and exercises policy/specs/services/ipc_contract.rpr. Also run the repository's standard Reaper policy checks. CI must be used to record results for the submitted commit. The current container could not clone GitHub, so no full-repository build result is claimed here.
