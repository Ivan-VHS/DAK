# Pytyliki Backend Runtime v1

**Status:** implemented C11 bootstrap slice; compiled Pytyliki-language backend remains future work  
**Scope:** bounded, local, cooperative task execution behind the Pytyliki systems workstation  
**Public surface:** \`src/backend_runtime.h\`  
**Implementation:** \`src/backend_runtime.c\`

## Why this feature exists

Pytyliki already has local measurement, transaction, snapshot, memory and typed dependency-graph mechanisms. A small task runtime gives those mechanisms a common way to admit, step, inspect, cancel and drain bounded work without turning the product into a hosted service.

The contract is deliberately local. It adds no socket listener, HTTP/RPC protocol, database, broker, daemon, automatic telemetry or privileged hardware operation.

## v1 contract

| Concern | v1 behavior |
|---|---|
| Storage | Caller supplies a fixed array of task slots; runtime does not allocate or free it |
| Capacity | 1–4096 retained slots; terminal records keep their slot until \`pl_brt_forget\` |
| Admission | Immediate typed result; full capacity returns \`PL_BRT_FULL\` |
| Identity | Caller-supplied nonzero task ID; duplicates are rejected while a record is retained |
| Dispatch | One callback step per \`pl_brt_run_one\`; FIFO within a priority band |
| Priority | Weighted schedule 4 high : 2 normal : 1 low; lower bands receive dispatch opportunities when queued |
| Cooperative work | Callback returns complete, yield, fail or cancelled; yield moves the task to the back of its priority band |
| Deadline | Absolute tick from the caller's monotonic clock domain; zero means no deadline |
| Cancellation | Queued tasks can be cancelled between steps; callback may cooperatively return cancelled |
| Shutdown | Stop admission, then either drain queued work or cancel queued work |
| Reentrancy | Mutating calls during a callback return \`PL_BRT_BUSY\` |
| Observability | Bounded counters, queue depth, lifecycle and task-state inspection |
| Platform effects | No OS calls, thread creation, network access, file access or hardware writes |

### Lifecycle

\`FREE → QUEUED → RUNNING → COMPLETED | FAILED | CANCELLED | EXPIRED\`

A callback returning \`YIELD\` transitions \`RUNNING → QUEUED\` with a new FIFO sequence. A callback is one cooperative execution quantum; the runtime cannot interrupt an overlong callback. Deadlines are checked before dispatch, not by a hidden timer thread.

### Priority and fairness

The dispatch cycle is \`HIGH, HIGH, HIGH, HIGH, NORMAL, NORMAL, LOW\`. The scheduler selects the oldest queued task in the next non-empty band. This is weighted dispatch fairness, not preemption or a hard real-time latency guarantee. A running task is never interrupted to serve a higher-priority task.

### Ownership and cleanup

- The runtime owns only its caller-provided slot array's contents; it never allocates or frees the array.
- Task context pointers are borrowed. The caller keeps a context alive until the task reaches a terminal state.
- The runtime clears its callback/context references when a task terminates.
- Terminal task metadata remains inspectable until \`pl_brt_forget\` reclaims the slot.
- \`pl_brt_destroy\` rejects destruction while queued work remains.

### Time contract

The caller supplies \`now_tick\` on submission, dispatch, cancellation and shutdown. All values must use one monotonic clock domain and unit for a runtime instance. Wall-clock timestamps must not be used for deadlines. The runtime does not read a clock, create a timer, or sleep.

## Public operations

- Lifecycle: \`pl_brt_init\`, \`pl_brt_destroy\`, \`pl_brt_shutdown\`, \`pl_brt_pause\`, \`pl_brt_resume\`.
- Work admission and dispatch: \`pl_brt_submit\`, \`pl_brt_run_one\`, \`pl_brt_drain\`, \`pl_brt_can_accept\`, \`pl_brt_queue_depth\`.
- Task control and retention: \`pl_brt_cancel\`, \`pl_brt_get\`, \`pl_brt_forget\`.
- Diagnostics: \`pl_brt_get_stats\`, \`pl_brt_status_name\`, \`pl_brt_lifecycle_name\`, \`pl_brt_task_state_name\`, \`pl_brt_priority_name\`.

## Cross-language research and adaptation

The API is informed by recurring backend semantics, not copied implementations:

| Language / ecosystem | Public pattern used as research input | Pytyliki adaptation |
|---|---|---|
| C11 | Optional thread primitives and implementation-defined support | v1 avoids \`<threads.h>\` and exposes a thread-confined contract |
| Rust / Tokio | Bounded MPSC capacity, backpressure and clean channel shutdown | Fixed caller-owned slots, explicit rejection and drain/cancel lifecycle |
| Go | Context cancellation, deadlines and derived cancellation | Caller-supplied monotonic deadline and between-step cancellation |
| Java | Bounded executor queues and explicit rejection policies | Fail-fast \`PL_BRT_FULL\`; no silent task drop |
| C# / .NET | Bounded channels with wait/drop policies | One explicit admission policy for v1: reject without mutating existing work |
| Python | Pending futures can be cancelled at executor shutdown while running calls continue | Queued cancellation plus honest non-preemptible callback behavior |
| JavaScript/Node.js | Stream high-water marks and producer backpressure | Capacity query and fail-fast admission instead of uncontrolled buffering |
| PHP | Fibers suspend and resume cooperatively | Callback yield is the v1 cooperative boundary |
| Elixir / Erlang | Supervised task lifecycles and controlled concurrency | Explicit state machine and bounded drain; no process supervisor is claimed |
| Ruby | Bounded queue admission semantics | Fixed-capacity task slots and retained terminal record reclamation |

Official references are collected in the implementation notes below. No foreign source code or runtime dependency is copied into Pytyliki.

## Maturity and limits

This is a tested **C11 bootstrap runtime**, not proof of a complete Pytyliki compiler or a compiled Pytyliki-language implementation. It is also not a parallel worker pool:

- Calls are single-thread-confined; the runtime contains no mutexes or atomics.
- A callback must voluntarily return at a safe yield point.
- Cancellation cannot interrupt a callback that is currently executing.
- Deadlines are observed at dispatch boundaries; a blocked or overlong callback cannot be preempted.
- No persistent queue, crash recovery, distributed execution, network transport, process isolation or physical hardware backend is provided.

The C11 bootstrap retirement gate is source-level Pytyliki implementation plus ABI, ordering, error, deadline, capacity and lifecycle parity tests on supported targets.

## Research references

- C11 optional thread support: [cppreference — \`<threads.h>\`](https://en.cppreference.com/w/c/header/threads).
- Rust/Tokio bounded message queues: [Tokio \`mpsc\`](https://docs.rs/tokio/latest/tokio/sync/mpsc/).
- Go cancellation and deadlines: [Go \`context\` package](https://pkg.go.dev/context).
- Java bounded task execution and rejection: [Java \`ThreadPoolExecutor\`](https://docs.oracle.com/en/java/javase/18/docs/api/java.base/java/util/concurrent/ThreadPoolExecutor.html).
- C#/.NET bounded-channel backpressure: [Microsoft Learn — Channels](https://learn.microsoft.com/dotnet/core/extensions/channels).
- Python task cancellation and shutdown: [Python \`concurrent.futures\`](https://docs.python.org/3/library/concurrent.futures.html).
- Node.js stream backpressure: [Node.js Streams](https://nodejs.org/api/stream.html).
- PHP cooperative suspension: [PHP Fibers](https://www.php.net/fibers).
- Elixir task concurrency: [Elixir Task documentation](https://hexdocs.pm/elixir/Task.html).
- Ruby bounded queue semantics: [Ruby \`SizedQueue\`](https://docs.ruby-lang.org/en/master/SizedQueue.html).

## Catalogue relationship

The [512-entry backend function candidate catalogue](BACKEND_FUNCTION_CATALOG_V1.md) records deduplicated concepts found across language ecosystems. Every entry is marked \`candidate\` / \`not_implemented\`; it is a research backlog and is not a statement that these functions exist in the runtime.
