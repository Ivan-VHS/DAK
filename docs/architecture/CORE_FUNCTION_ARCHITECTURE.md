# DAK: core function compression architecture

**Version:** 1.0  
**Status:** target architecture / migration blueprint  
**Target public domain operations:** **24** (within the portfolio standard of 4–40)  
**Primary implementation:** Reaper-language Duck system modules with native C/C++ platform and kernel components

## 1. Objective and scope

Boot, memory/process/scheduler, device, service, security, storage, desktop and recovery lifecycle of Duck.

The objective is to reduce the *public application surface* to 24 stable domain operations. This is not a requirement to delete every small helper or to fuse the whole codebase into one giant function. Internal helpers, algorithms, parsers, data structures and low-level routines remain private to their owning modules. The consolidation removes duplicate entry points, repeated argument validation, scattered orchestration and parallel implementations of the same policy.

This document is an architecture target, not a claim that the full migration is already complete. The current branch's facade work is the first vertical slice:

> Current Duck Core dispatcher in kernel/duck_core.rpr consolidates process, memory, scheduler, services, devices, security and clock policy calls. This document expands it into the 24-command OS-level target; it does not claim the full kernel subsystems are already implemented or boot-tested.

## 2. Target architecture

```text
CLI / GUI / API / automation / tests
                |
                v
       versioned request adapter
                |
                v
     24 core domain operations
                |
                v
    domain services and subsystem owners
                |
                v
 private helpers / platform drivers / storage
```

The public contract has three levels:

1. **Adapters** translate transport-specific input to a typed request. They do not contain business rules.
2. **Core operations** are the 24 stable domain workflows listed below. Each operation validates its own request and coordinates owners.
3. **Internal services and helpers** retain focused algorithms, state machines and data ownership. They are not exported as application entry points unless a real reuse boundary requires it.

A single dispatcher may route an operation name to the appropriate core workflow, but it must stay a transport/dispatch layer. It must not become the owner of all domain logic.

## 3. Core function catalogue

| # / operation | Responsibility | Existing implementation owners to consolidate behind it |
|---|---|---|
| 1. `boot_system()` | boot-stage orchestration, verified boot inputs and recovery selection | bootloader and kernel boot modules |
| 2. `initialize_platform()` | CPU/APIC/timer/SMP/platform discovery and early init | native/reaper and arch bring-up |
| 3. `discover_devices()` | enumerate buses/devices and bind read-only hardware metadata | kernel device modules |
| 4. `manage_memory()` | physical/virtual memory, heap, demand paging, COW and OOM policy | kernel/memory.rpr; native memory manager |
| 5. `map_virtual_memory()` | address-space and mapping lifecycle with permission validation | memory/VMM modules |
| 6. `manage_processes()` | process descriptors, states, handles and lifecycle | kernel/process.rpr |
| 7. `schedule_work()` | ready queues, preemption, time slices and CPU affinity | kernel/scheduler.rpr |
| 8. `manage_threads()` | thread lifecycle, context-switch boundaries and synchronization | thread/SMP modules |
| 9. `dispatch_syscall()` | versioned syscall dispatch and argument validation | syscall/DABI64 modules |
| 10. `manage_filesystems()` | VFS mount/path/permission and filesystem operations | VFS/storage modules |
| 11. `manage_storage()` | block devices, caches, quotas and persistence policy | storage modules |
| 12. `manage_services()` | service lifecycle, supervision and dependency ordering | kernel/services.rpr |
| 13. `route_ipc()` | bounded message/event queues and process communication | IPC modules |
| 14. `enforce_capabilities()` | deny-by-default identity, rights, quotas and capability checks | kernel/security.rpr |
| 15. `manage_security()` | sandbox, isolation and privileged host-adapter policy | security/host policy modules |
| 16. `manage_power()` | clock, timers, idle and power transitions | kernel/clock.rpr; power modules |
| 17. `manage_network()` | network interface and stack lifecycle | network modules |
| 18. `manage_users()` | user identity, credentials and authorization context | identity modules |
| 19. `manage_sessions()` | login/session lifecycle and process environment | session modules |
| 20. `manage_desktop()` | Mora shell, compositor/window and input service lifecycle | Mora/native desktop modules |
| 21. `manage_packages()` | package metadata, dependency resolution and atomic update planning | package manager modules |
| 22. `manage_drivers()` | driver ABI validation, capability grants and rollback planning | driver ABI/host adapter modules |
| 23. `inspect_system()` | system health, boot timing, event and diagnostic snapshots | sysmon/diagnostics modules |
| 24. `recover_system()` | checkpoint, rollback, rescue mode and recovery verification | recovery/boot modules |

## 4. Request and response contract

Every adapter must normalize input into the language-native equivalent of this envelope:

```json
{
  "schema": "dak.command.v1",
  "request_id": "opaque-correlation-id",
  "operation": "one.of.the.core.operations",
  "idempotency_key": "optional-for-side-effects",
  "deadline_ms": 5000,
  "payload": {}
}
```

Successful response:

```json
{
  "schema": "dak.result.v1",
  "request_id": "same-correlation-id",
  "ok": true,
  "result": {},
  "diagnostics": []
}
```

Failure response:

```json
{
  "schema": "dak.result.v1",
  "request_id": "same-correlation-id",
  "ok": false,
  "error": {
    "code": "DOMAIN-ERROR-CODE",
    "message": "safe operator-facing explanation",
    "retryable": false
  },
  "diagnostics": []
}
```

Rules:
- Preserve the exact request identifier from input through every response path.
- Validate required fields, ranges, enum values and payload size before dispatch.
- Unknown operations fail closed with a stable error code.
- Side-effecting commands require idempotency or an explicit operation identity.
- Timeouts/cancellation are explicit; no hidden unbounded loops or implicit retries.
- Never serialize secrets, raw credentials or sensitive local payloads into diagnostics.
- Keep schema versions additive; incompatible changes require a new version and a migration window.

## 5. Ownership and dependency rules

- One domain concept has one canonical owner. Other modules call it; they do not reimplement it.
- The facade owns request validation, authorization hand-off, routing, result normalization and correlation IDs.
- Domain services own business invariants and state transitions.
- Platform adapters own OS, filesystem, network, audio-device, GPU or GitHub side effects.
- Data stores own persistence, transactions and provenance.
- Presentation layers do not mutate domain state directly.
- Dependency direction is inward: adapters -> facade -> domain services -> abstractions. Domain services must not depend on CLI/GUI code.
- Avoid circular imports and hidden global state. Pass context, cancellation and clocks explicitly.

## 6. Reliability, security and performance requirements

- **Fail closed:** malformed, unsupported, stale or unauthorized requests are rejected before side effects.
- **Bounded work:** each operation defines input, memory, concurrency and execution-time ceilings.
- **Transactional updates:** validate first, mutate second; partial state must either roll back or produce a recoverable receipt.
- **Determinism:** operations that claim reproducibility receive explicit seeds, configuration and versioned inputs.
- **Concurrency:** shared mutable state is protected by a documented owner; cancellation is cooperative and bounded.
- **Observability:** structured diagnostics include operation, request ID, stable error code and duration, but not secret data.
- **Compatibility:** legacy public functions become thin adapters to the new core operation; do not fork business logic.
- **Supply-chain:** pin toolchains/dependencies where practical and retain hashes for generated or delivered artifacts.

## 7. Migration plan

| Wave | Work | Exit condition |
|---|---|---|
| 0 — inventory | Enumerate exported symbols, CLI commands, GUI handlers, scripts, workflows and external consumers. Classify each as public operation, adapter, internal helper or dead code candidate. | Every discovered entry point has an owner and destination operation; unknown callers are listed. |
| 1 — contracts | Define typed request/response types, error codes, schema version and authorization/cancellation rules for all 24 operations. | Contract tests cover valid, invalid, boundary and unknown-operation inputs. |
| 2 — ownership | Move duplicated validation/orchestration into the canonical service owner. Keep algorithm implementations focused and private. | No duplicate business rule remains in adapters. |
| 3 — facade routing | Implement the 24-operation API and route CLI/GUI/API through it. Keep compatibility wrappers. | Every legacy entry point maps to exactly one core operation. |
| 4 — verification | Add unit, contract, integration, property/fuzz, security and reproducible-build checks. | Relevant CI matrix is green on the exact PR head SHA. |
| 5 — deprecation | Mark wrappers deprecated only after downstream callers move; remove them only in a separately reviewed breaking release. | Deprecation telemetry or repository-wide search confirms no supported consumers remain. |

**Inventory status:** the source-file groupings above are an initial ownership map, not a completed exported-symbol/call-site census. Before declaring compression complete, Wave 0 must enumerate actual exported functions, command handlers, GUI callbacks, scripts and workflow entry points and record each mapping in the symbol-level ledger. Do not infer that every helper in a listed file is already routed through the facade.

## 8. Traceability and acceptance

A migration ledger must be maintained next to this document with these columns:

`legacy_symbol`, `source_path`, `new_operation`, `owner_module`, `adapter_path`, `tests`, `status`, `removal_release`.

No symbol is considered migrated merely because a facade enum value exists. It is migrated only when:
- the original implementation is reachable through the selected operation;
- all callers have been mapped or intentionally retained as compatibility wrappers;
- error and ownership semantics are unchanged or explicitly versioned;
- regression tests cover both the direct service and the facade route.

Project-specific acceptance focus:

Kernel APIs are versioned and privilege-gated; syscalls validate lengths/addresses/permissions; scheduler and memory transitions are deterministic under tests; recovery has verified rollback points; device actions remain behind explicit driver capabilities.

## 9. Definition of done

- [ ] The core public catalogue contains 24 operations — no fewer than 4 and no more than 40.
- [ ] Every exported command, CLI verb and GUI action is mapped to one operation or explicitly designated as an adapter.
- [ ] The function-to-operation traceability ledger is complete for the source inventory.
- [ ] No giant dispatch function contains domain algorithms; dispatch delegates to owner services.
- [ ] Request ID, error code, cancellation, timeout and idempotency contracts are consistent.
- [ ] Compatibility wrappers do not duplicate logic.
- [ ] Unit, contract, integration and relevant security tests pass.
- [ ] Native builds pass on supported operating systems and target architectures.
- [ ] Performance-sensitive paths have operation-specific budgets and benchmark evidence.
- [ ] The exact PR SHA has green required CI; only then may the PR be made ready for review.

---

**Architecture decision:** consolidate public workflows, not implementation detail. The goal is a small, stable domain API with clear ownership — not fewer lines at any cost.
