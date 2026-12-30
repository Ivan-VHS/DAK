# Reaper Flow Contract v1 — Pytyliki native validator

**Contract ID:** reaper.flow-plan.v1  
**Semantic owner:** Reaper  
**Native mechanism owner:** Pytyliki  
**Implementation:** C11, caller-owned descriptors, validation only

## Responsibility

Reaper owns the source notation, grammar, typed semantics, policy and lowering decisions. Pytyliki owns the native contract validator that checks a bounded plan descriptor before a host decides whether to admit it.

This module does not parse XENOLITH source, execute stages, call DSP kernels, allocate stage buffers, load plugins or access hardware. The descriptor is data, not authorization.

## Public surface

- src/flow_contract.h defines the versioned plan, stage, status, ownership, value-type and effect catalogues.
- pl_flow_error_init initializes a caller-owned diagnostic.
- pl_flow_contract_validate checks the complete descriptor.
- pytyliki_v1_flow_error_init and pytyliki_v1_flow_contract_validate expose the same validation boundary through the explicit C ABI v1 shared library.

The plan and every stage carry struct_size and abi_version. The stage array and diagnostic storage are caller-owned; no pointer is retained.

## Graph invariants

1. The plan contains 1–256 stages and entry stage zero.
2. Stage IDs equal their array indices. Stage source spans are non-empty byte spans and cannot overflow.
3. Exactly one source exists at stage zero; at least one sink exists.
4. All edges point forward to a later stage. This makes the graph acyclic and topologically ordered.
5. Every stage is reachable from the source.
6. A gate has two distinct successors and preserves its input type and ownership.
7. Non-gate stages have exactly one successor, except sinks, which have none.
8. Every edge preserves both output type and output ownership.
9. A fold consumes a stream and declares a non-zero maximum iteration count.
10. A seal preserves the value type and changes ownership from held to stone.
11. A recover stage consumes the explicit Result value type.

## Admission and budgets

A stage's required effects must be a subset of the plan's declared effects. The plan's declared effects must be a subset of the caller's granted capabilities. Unknown effect bits fail closed.

A deterministic plan must declare no external effects. Every stage contributes one unit of work; each fold additionally contributes its maximum iteration count. The conservative sum must fit the plan's non-zero step budget. Per-stage memory reservations are summed with overflow checks and must fit the plan memory budget. A zero memory budget is valid for a no-allocation plan.

## Status model

The validator distinguishes invalid arguments, unsupported ABI versions, limits, malformed stages/edges, type and ownership mismatches, undeclared effects, denied capabilities, nondeterministic effects, invalid folds, exceeded budgets and unreachable stages.

Errors include a stable status, stage index and source byte offset. Passing validation confirms descriptor consistency only; it does not prove the meaning of an opaque transform callback or guarantee runtime success.

## Build and verification

CMake adds flow_contract.c to pytyliki_core, installs the public header and registers native CTest cases for valid linear and branching graphs, source spans, ABI failures, ownership/type errors, effects, step and memory budgets, bounds and reachability.

Build and run:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

No device-specific or physical hardware test is needed because this API performs no hardware operation.
