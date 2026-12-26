# Duck Bounded IPC Broker v1

**Target:** `dak_ipc_bus`  
**ABI:** `include/dak/ipc/ipc_bus.h`  
**Implementation:** `native/ipc/ipc_bus.c`  
**Test:** `dak-bounded-ipc`

## Executable behavior

- Fixed-capacity endpoint registry with owner process, unique label, queue depth and generation-bearing handle.
- Per-endpoint FIFO queues with bounded message payloads and a global monotonic sequence number.
- Explicit sender ACL: endpoint owner grants/revokes process IDs; endpoint owner may always send to itself.
- Only the endpoint owner can read, inspect pending count, or close that endpoint.
- Stale IDs/generations, duplicate endpoint names, malformed labels, zero process IDs, oversized payloads and sequence exhaustion are rejected.
- Queue-full and queue-empty are distinct, nonblocking return states. No implicit message loss or unbounded allocation occurs.

## Authority boundary

This is a bounded C11 service-side reference broker. In a production Duck session, process IDs passed to this API must be derived from authenticated DABI64 syscall frames. Applications must not be able to assert arbitrary sender or receiver IDs. The current implementation is synchronously called and is not internally locked; the embedding IPC service must serialize operations or add a reviewed synchronization layer. It does not implement blocking receive, timeout/cancellation, shared-memory grants, kernel endpoint capabilities, cross-address-space copying or interrupt-safe posting.

Revoking a sender denies subsequent sends. Messages already accepted into the queue remain available to the endpoint owner and are not retroactively erased.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_ipc_bus_tests --parallel
ctest --test-dir build -R "^dak-bounded-ipc$" --output-on-failure
```

The tests cover endpoint ACLs, owner-only receive, duplicate labels, sender revocation, bounded capacity, queue full/empty states, payload limits and stale handles.
