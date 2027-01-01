# PFL — Dependency Language Core v1

**Contract:** `pytyliki.pfl-dependency.v1`  
**Implementation:** `src/pfl_dependency.h`, `src/pfl_dependency.c`  
**Verification:** `tests/test_pfl_dependency.c`, CTest target `pfl-dependency-core-v1-tests`  
**Status:** native C11 dependency core implemented; source-language lexer/parser and textual `.pfl` frontend are not implemented.

## 1. Decision

PFL is a measurement-domain language model for Pytyliki. Its primary semantic construct is a **typed dependency**: a named relationship that records which upstream value an expression consumes and which downstream results derive from it.

PFL is not a general-purpose replacement for C11 or Reaper. Pytyliki remains the native processor-systems workstation and owns actual measurement acquisition, provenance, bounded numerical work and hardware-facing adapters. PFL gives those measurements an inspectable computational model.

The v1 implementation is a native C11 library. The dependency graph is the semantic core; a textual language, formatter and editor integration are later frontends over the same contract.

## 2. Three value categories

PFL v1 distinguishes:

1. **Measurement input** — a value copied from a validated `pl_trace_record`. It carries metric identity, unit, context, source digest, time window, sample count, uncertainty and quality.
2. **Constant** — an immutable number or boolean declared by the graph builder.
3. **Derived value** — the result of a typed expression whose inputs are existing graph nodes.

Measurement updates are staged. A new trace record does not replace the published value until the full affected generation evaluates successfully.

## 3. Dependency and graph model

A node has a non-zero caller-supplied `uint64_t` ID, kind, operation, ordered input IDs, output type, unit, value and generation. Measurement nodes retain their source `pl_trace_record`.

Each expression input position is a dependency port. A dependency is identified by the tuple:

```text
(source_node_id, target_node_id, target_input_port)
```

v1 does not hash this tuple into a second identifier. The tuple is explicit, stable and collision-free within the graph's unique node-ID namespace.

Expressions may refer only to nodes already inserted. Therefore insertion order is a deterministic topological order and cycles are rejected by construction. Persistent state, delayed edges and feedback loops require a separate versioned state contract; they are not represented by a cyclic v1 graph.

The implementation is bounded:

- Maximum 256 nodes per graph.
- Caller-owned node storage and caller-owned result buffers.
- No heap allocation in the dependency core.
- No hidden thread, lock, callback, device handle or network client.
- Graph definitions become sealed on the first evaluation attempt; the graph topology is immutable while measurement inputs may continue to advance by generation.

## 4. Type and unit rules

The current value algebra contains finite `double` numbers and booleans. Every numeric value has a unit key; the empty unit denotes a dimensionless scalar. Booleans are dimensionless.

Supported operations are:

| Operation | Inputs | Output | Unit rule |
|---|---|---|---|
| add / subtract | number, number | number | exact same unit |
| multiply | number, number | number | at least one input must be dimensionless; the other unit is preserved |
| divide | number, number | number | denominator dimensionless, or both units equal (dimensionless result) |
| greater / greater-equal / less / less-equal | number, number | bool | exact same unit |
| equal | same value type | bool | numeric units must match |
| and / or | bool, bool | bool | dimensionless |
| not | bool | bool | dimensionless |

Unit conversion, compound dimensional algebra (for example, GHz × core), uncertainty propagation and a canonical unit registry are deliberately not inferred in v1. Incompatible dimensional operations fail with `PL_PFL_UNIT_MISMATCH` instead of silently fabricating a unit. A future unit registry must define dimensions, scale conversions and canonical serialization before broad multiplication/division is enabled.

## 5. Evaluation and generations

`pl_pfl_evaluate()` walks the graph in dependency order.

- The first successful evaluation materializes all derived nodes.
- `pl_pfl_update_measurement()` stages a new measurement record. Its metric key, unit and context must match the source node's established identity; otherwise the update is rejected as a provenance mismatch.
- Multiple staged inputs are treated as one next generation.
- Only nodes whose input generations changed are recomputed.
- The new generation is published atomically after every required expression succeeds.
- If any operation fails (for example, division by zero or a non-finite result), neither pending measurements nor partially calculated derived values are published. Pending input records remain staged so the caller can correct or replace them and retry.

Each derived node records the input generations from which it was calculated. A downstream node therefore becomes stale when an upstream generation changes, even if the upstream numerical result happens to remain equal.

The evaluator is deterministic and sequential in v1. It does not create workers or infer synchronization from graph shape.

## 6. Inspection and observation API

| API | Contract |
|---|---|
| `pl_pfl_read()` | Read the currently published value and generation; source trace is returned for direct measurement nodes |
| `pl_pfl_explain()` | Return the target and all upstream dependencies in deterministic dependency-first order |
| `pl_pfl_dependents()` | Return all downstream consumers affected by a source node, in dependency-first order |
| `pl_pfl_plan_layers()` | Describe structural readiness layers for a future scheduler; no work is executed |
| `pl_pfl_watch_open()` / `pl_pfl_watch_read()` | Create a caller-owned polling cursor and detect a new published generation |
| `pl_pfl_require_true()` | Check an evaluated boolean invariant and return `PL_PFL_INVARIANT_FAILED` when false |

Inspection functions report the required output count and return `PL_PFL_BUFFER_TOO_SMALL` without writing a partial result when caller storage is insufficient.

A watch is deliberately a polling cursor. It does not spawn a background task, call user code, maintain an unbounded event queue or sample hardware. The caller chooses when to poll and remains responsible for synchronizing concurrent access to a graph.

An invariant check is evidence about one published generation. It does not lock a resource, reserve capacity or guarantee that a later hardware operation will still be safe. Enforcement of physical or operating-system state remains with trusted Pytyliki adapters and their explicit capabilities.

## 7. Minimal native example

The API represents the same kind of relationship as:

```text
frequency = measured("cpu.frequency")
scale = 2
throughput = frequency * scale
limit = 9 GHz
danger = throughput > limit
```

The graph builder creates the measurement node, constant nodes and expression nodes, then calls `pl_pfl_evaluate()`. `pl_pfl_explain(danger)` returns the upstream provenance cone. A later trace update is staged and published as a new generation only after successful evaluation.

This is an API-level example, not a currently accepted `.pfl` source file. The lexer, parser, textual grammar and syntax diagnostics are future work.

## 8. Relation to Reaper and XENOLITH

PFL's measurement dependency graph and Reaper's SemanticGraph are different internal models with different owners:

- **PFL / Pytyliki** owns measurement inputs, TRACE evidence, units, bounded local evaluation and hardware-facing source adapters.
- **Reaper** owns its source-language semantics, canonical Typed AST / IR, compiler analysis and orchestration.
- **XENOLITH / `reaper.flow-plan.v1`** is the separate cross-repository flow-plan contract validated by Pytyliki. It carries stage, ownership, effect, capability and budget information; it is not a PFL measurement graph.

There is no automatic PFL-to-SemanticGraph or PFL-to-XENOLITH converter in v1. Any bridge must be a separately versioned adapter with explicit type/unit conversion, source provenance, ownership, effects, capability and resource-budget validation. A plan passing validation is not evidence that hardware work ran.

## 9. Explicit non-goals

v1 does not provide:

- a textual `.pfl` parser or a new scripting runtime;
- live CPU temperature/frequency polling or any implicit sensor access;
- driver loading, MMIO writes, clock/power changes or firmware operations;
- JIT, bytecode VM, garbage collector or general-purpose object system;
- multithreaded scheduling, lock-free execution or proof that independent effects may run together;
- persistent graph storage, distributed execution or network synchronization;
- full dimensional algebra or uncertainty propagation.

The next milestones are the unit registry and value algebra, source-to-graph frontend, bounded serialization, provenance-aware reporting, then an effect-aware scheduler only where the resource contracts can prove it safe.

**Governing rule:** every result must retain its dependency path and measurement provenance; execution is allowed only inside explicit type, unit, effect, authority and resource boundaries.
