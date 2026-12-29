# Architecture

## Engineering entry points

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md)
- [Architecture Decision Records](adr/README.md)
- [Mathematical traceability](../math/README.md)
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md)


## Native build boundaries

| CMake target | Responsibility | Dependency direction |
|---|---|---|
| `pytyliki_division` | Checked Euclidean division and balanced partitioning | Static leaf; no dependency on workstation core |
| `pytyliki_locale_tag` | Bounded locale-tag validation and canonical casing | Static leaf; no dependency on workstation core |
| `pytyliki_hope_you_rise` | Reaper/HopeYouRise native validation boundary for render scene, pipeline lifecycle, asset chunks and stream batches | Standalone C11 static leaf; no GPU or OS authority |
| `pytyliki_qcs` | Bounded QCS parser and AST construction | Static leaf; CLI consumes its API |
| `pytyliki_atomic_quantum` | Bounded state-vector numerical engine | Static leaf; declares its own UNIX math dependency |
| `pytyliki_trace` | Measurement records and cadence analysis | Static leaf; declares its own UNIX math dependency |
| `pytyliki_budget` | Deterministic budget plans | Static leaf |
| `pytyliki_self_product` | Bounded matrix self-composition | Static leaf |
| `pytyliki_architecture_atlas` | Read-only architecture profile catalogue | Static leaf
| `pytyliki_flow_runtime_objects` | PFL dependencies, compiler pipeline, transactions, snapshots, workframes and cooperative backend task runtime | OBJECT target aggregated by `pytyliki_core`; bounded local execution only |\n| `pytyliki_core` | Processor discovery, bounded tests, metrics, systems contracts and flow/runtime APIs | Publicly aggregates the two leaf contracts for compatibility |
| `pytyliki_audio_dsp` | Standalone offline audio-analysis and genre kernels | Independent of core and FFI |
| `pytyliki_ffi` | Versioned native ABI and diagnostics adapter | Depends on core |
| CLI / Win32 GUI | Arguments, interaction and reports | Clients of public core interfaces |

The workstation preserves explicit safety boundaries between read-only discovery, bounded native computation, policy evaluation and user-facing presentation. The only opt-in host-control path is a reversible affinity lease for the calling benchmark thread; discovery never applies it implicitly.

## Functional layers

| Layer | Responsibility |
|---|---|
| Safety layer | Read-only defaults, checked arithmetic and capability boundaries |
| TRACE | Context-bound measurement records, cadence analysis and deterministic comparison |
| PFL dependency core | Bounded typed measurement graph, provenance and pure derivation |
| Workframe planner | Bounded C11 node plans, caller-owned buffers and deterministic replica reconciliation |
| Backend Runtime | Fixed-capacity local task admission, cooperative stepping, weighted priority, deadline and shutdown lifecycle |
| Tests | Unit, regression, ABI, offline-analysis and platform checks |

Flow: input → validation → bounded module → structured result → optional export. PFL consumes validated TRACE records and caller-supplied constants; its pure dependency evaluation does not poll hardware. Processor discovery and source inspection remain read-only. GUI is Windows-only; portable core availability depends on platform APIs.

Backend Runtime v1 is single-thread-confined and cooperative: task callbacks define their own yield points, and the runtime makes no thread-safety or preemption claim.\n\nSafety boundaries are enforced at each public entry point: caller-owned buffers have explicit capacities, numeric operations report overflow, hardware inspection stays read-only, and no leaf module receives implicit device-write or process-launch authority.

The core now compiles through six responsibility OBJECT targets: foundations, processor, compute, measurement, flow/runtime and evolution. `pytyliki_core` remains the compatibility aggregate, while division, locale-tag and offline audio DSP remain separately linkable leaf libraries. These OBJECT targets establish compilation ownership; converting them into independent static archives still requires symbol/include graph evidence and module-local tests. See [Source Decomposition v1](SOURCE_DECOMPOSITION_V1.md).
