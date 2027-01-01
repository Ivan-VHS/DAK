# Backend Function Candidate Catalogue v1

**Inventory size:** 512 unique candidate operation identifiers  
**Runtime implementation count represented by this file:** 0  
**Status rule:** every item is \`candidate\` / \`not_implemented\`

This inventory translates recurring backend concepts found in C11, Rust, Go, Java, C#/.NET, Python, JavaScript/Node.js, PHP, Ruby and Elixir/Erlang into neutral Pytyliki-oriented operation names. It is a research backlog, not a source-code import and not an exported callable API.

The machine-readable source is [\`.architecture/backend-function-catalog.v1.json\`](../.architecture/backend-function-catalog.v1.json). It contains exactly 16 families × 32 unique identifiers = **512 candidates**.

## Family map

| Family | Candidates | Scope |
|---|---:|---|
| `lifecycle` — Runtime lifecycle and configuration | 32 | Creation, validated configuration, lifecycle transitions and health of local runtime instances. |
| `admission` — Admission and bounded queues | 32 | Capacity-aware producer APIs, explicit rejection, queue inspection and safe queue closure. |
| `scheduler` — Scheduling and dispatch | 32 | Ready-task selection, priority bands, fairness, budgets and deterministic dispatch. |
| `cancellation` — Cancellation, deadlines and task lifecycle | 32 | Task state transitions, cooperative cancellation, deadlines, bounded drain and terminal-result handling. |
| `pipeline` — Pipelines and dependency flows | 32 | Local stages, typed dependencies, batch flow and pipeline checkpointing. |
| `memory` — Memory, buffers and resource ownership | 32 | Checked allocation, bounded views, arenas, pools and explicit resource lifecycle. |
| `snapshot` — Snapshots and local storage | 32 | Versioned local snapshot access, integrity checks, retention and restore boundaries. |
| `transaction` — Transactions and migrations | 32 | Staging, optimistic generation checks, rollback, savepoints and versioned migrations. |
| `recovery` — Errors, retries and recovery | 32 | Typed failure context, finite retries and explicit recovery plans. |
| `observability` — Observability and diagnostics | 32 | Bounded structured events, counters, traces, health and local audit records. |
| `security` — Capabilities, access and trust | 32 | Explicit privilege scope, authorization decisions, taint-aware input and secure diagnostics. |
| `codec` — Serialization and boundary validation | 32 | Bounded byte, record, frame and text codecs plus schema and integrity validation. |
| `host` — Local host adapters | 32 | Capability-gated local file, process, IPC and read-only device adapters; no implicit network transport. |
| `processor` — Processor and hardware contracts | 32 | Read-only processor inventory, capability-gated target plans and simulated low-level interfaces. |
| `capacity` — Capacity, rate control and profiling | 32 | Resource budgets, load windows, bounded admission rates and performance distributions. |
| `extension` — Modules, integration and conformance | 32 | Versioned native ABI, extension manifests, local integration and conformance diagnostics. |

## Candidate status and implementation boundary

- The 512 identifiers are names for future contract decisions. None is considered implemented merely because it appears in the inventory.
- The actual v1 runtime surface is the smaller set documented in [Backend Runtime v1](BACKEND_RUNTIME_V1.md) and implemented in \`src/backend_runtime.c\`.
- Duplicate concepts were normalized into one family-prefixed identifier rather than copied per language.
- Network listeners, SQL drivers, broker clients and hosted control-plane functions are not assumed to be in scope for this local workstation.
- Physical MMIO/DMA/firmware operations remain capability- and target-gated; simulated contracts are not hardware access.
- No third-party source implementation or language runtime is embedded in this catalogue.

## Research references

See the [cross-language research table](BACKEND_RUNTIME_V1.md#cross-language-research-and-adaptation) and the source URLs in the JSON catalogue. Language documentation is used to compare semantics such as capacity, cancellation, deadlines, cooperative yield, rejection and shutdown—not to transplant code.
