# NEXT-10 — Pytyliki Backend Runtime v1

**Task:** add a bounded local backend task runtime and a sourced cross-language candidate catalogue  
**Primary repository / workstream:** Ivan-VHS/Pytyliki / hardware-native-engineering  
**Target:** C11 bootstrap compatibility layer, with an explicit Pytyliki-language retirement gate  
**Branch:** \`feat/pytyliki-backend-runtime-v1\`

## Outcome and boundaries

Deliver one executable, testable local runtime slice: fixed-capacity task slots supplied by the caller; bounded admission; deterministic weighted-priority/FIFO dispatch; cooperative yield; caller-clock deadlines; cancellation between callbacks; task-state inspection; bounded drain and shutdown; retained terminal results with explicit reclamation.

The 512-entry backend operation catalogue is a research and planning inventory. It is not 512 implemented C functions and must never be reported as shipped runtime behavior.

Non-goals: an HTTP/RPC service, database, broker, daemon, network listener, implicit telemetry, hidden allocation, OS thread pool, physical hardware writes, or a complete Pytyliki compiler.

## Ten-stage rolling horizon

| # | Outcome and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Identify the owning repository, native boundaries, build/test entry points and language maturity | Main branch tree, \`AGENTS.md\`, workstream map/schema, feature matrix and backend profile inspected | Repository APIs may have changed; refresh from main before commit | High | Verified |
| 2 | Define the exact v1 product slice and non-goals | Contract names a caller-owned local runtime and rules out network/DB/broker/thread claims | “Backend” can be mistaken for a hosted service; state the local scope prominently | High | Verified |
| 3 | Select portable execution and scheduling semantics | Fixed slots, no heap allocation, one callback step per dispatch, weighted 4:2:1 priority schedule, monotonic caller-supplied ticks | True parallelism cannot be inferred from cooperative callbacks | High | Verified |
| 4 | Add the C11 bootstrap contract and runtime implementation | `src/backend_runtime.h` and `src/backend_runtime.c` committed; bounded capacity; typed results; no OS or network calls | Callback overrun cannot be preempted; expose this as a hard limitation | High | Implemented; build pending |
| 5 | Integrate the runtime into the existing flow-runtime target and installed headers | CMake source, install and CTest entries resolve to the new files | Build wiring can miss Windows or leaf-target behavior; keep target linkage through \`pytyliki_core\` | High | Ready |
| 6 | Add focused positive, negative and lifecycle tests | `tests/test_backend_runtime.c` covers capacity, duplicate ID, FIFO, weighted priority, yield, deadline, failure, cancel, pause, shutdown, reentrancy and reclamation | Time semantics are injected, not wall-clock tested; CI execution remains pending | High | Authored; CI pending |
| 7 | Add cross-language research catalogue without copying foreign source | Exactly 512 unique candidate operation IDs, explicit candidate-only maturity, source-language map and reference URLs | Broad catalog can look like implementation; every entry remains \`candidate\` | Medium | Ready |
| 8 | Update feature, backend maturity and safety documentation | README, feature matrix, architecture map, backend profile and runtime contract state the single-thread cooperative maturity | Profile validator checks paths/status, not runtime correctness | High | Committed |
| 9 | Run repository-native verification and inspect the full diff | GitHub Actions backend profile gate, C11 CI and Windows build where available; PR diff reviewed | C11 CI and backend validation have started but remain queued/pending | Medium | In progress |
| 10 | Deliver a focused pull request and refresh the next horizon from actual checks | Draft PR #479 contains the focused change; promote only after checks/review | Do not merge before required checks and review | High | Draft PR opened |

## Known / Inferred / Unknown

**Known**
- Pytyliki is a local processor-systems workstation with a C11 bootstrap core.
- The current feature matrix does not establish a general worker scheduler or concurrent cancellation contract.
- The repository's backend standard requires bounded work, explicit ownership, recoverable failure and truthful maturity statuses.
- The current language surfaces do not establish a complete executable Pytyliki compiler.

**Inferred**
- A deterministic cooperative task pump is the safest useful first runtime slice until portable thread ownership and a compiled Pytyliki execution target have evidence.
- The existing C11 bootstrap is the appropriate compatibility path for the first tested ABI surface.

**Unknown**
- Whether and when a separate native parallel-worker implementation will be required.
- Which candidate operations should become public Pytyliki language intrinsics versus internal runtime routines.
- The future compiler's exact source-level syntax and ABI lowering.

## Implementation and retirement gate

C11 is used only as the current repository bootstrap path. The implementation must not be described as a compiled Pytyliki source program. Retire this bootstrap only after the Pytyliki compiler/runtime can implement the same versioned contract and passes state, ordering, deadline, failure, capacity, cancellation and ABI parity tests on supported targets.
