# Pytyliki language and DSL evolution — native capability map v1

**Status:** architecture/adoption proposal; no Pytyliki source grammar, C ABI or runtime behavior is changed here.  
**Native baseline:** C11/CMake/CTest.  
**Language surfaces:** Iron Syntax v2, QCS, the bounded `.shw` Semantic Hardware Compiler, and the PFL C11 dependency graph. These are separate domain surfaces, not one general-purpose language.

## 1. Ownership and language boundaries

Pytyliki owns native processor, memory, numerical, vector, DSP and hardware-domain mechanisms. Reaper owns general source-language semantics and application-level effect policy. VentuSample owns audio-domain source syntax and offline DSP orchestration.

The current surfaces have different contracts:

| Surface | Current role | Must not become |
|---|---|---|
| Iron Syntax v2 | Line-oriented ASCII record recognition and AST emission | An executable language, control-flow language or hardware authorization mechanism |
| QCS | Bounded static syntax parser and diagnostics | A compiler, executor or hardware-control interface |
| `.shw` Semantic Hardware Compiler | Small typed declaration/expression frontend producing verified declarative Hardware IR | A proof that MMIO/DMA/IRQ hardware actions actually executed |
| PFL | Native C11 typed measurement dependency graph with atomic generations | A general-purpose scripting runtime, scheduler or implicit sensor poller |
| C ABI | Versioned caller-owned native interface | A source grammar or portable serialization format |

The thirty proposals below are therefore assigned to the surface that owns their meaning. An idea may be useful as a C11 API or typed IR contract without becoming syntax.

## 2. Data flow, transformations and state

| # | Proposal | Disposition | Pytyliki-specific interpretation |
|---:|---|---|---|
| 1 | Named pipeline steps | **Adapt to PFL graph nodes** | PFL already has stable node IDs, typed operations, ordered input ports and `explain` traversal. A future textual frontend may add human-readable stage labels, but labels never replace node identity or provenance. |
| 2 | `mutate ... within` | **Already covered by generation staging** | `pl_pfl_update_measurement` stages inputs; evaluation publishes a new generation atomically only after all derived values succeed. Do not expose arbitrary mutable state blocks. |
| 3 | Conditional branch in a flow | **Defer** | PFL supports typed boolean operations but v1 is an acyclic dependency graph, not a control-flow scheduler. A future conditional node needs explicit branch evaluation, unit/type compatibility and deterministic generation semantics. |
| 4 | Unpack with fallback | **Reject fallback that hides uncertainty** | Invalid, missing or unsupported measurements remain an explicit status/unknown with provenance. Caller defaults must be separately declared constants, never silently substituted for absent hardware evidence. |
| 5 | Attempt/commit/rollback | **Already covered at generation boundary** | PFL keeps pending measurements and does not publish partial derived values when evaluation fails. Keep this atomic publish/discard contract; no second transaction language is needed. |
| 6 | Named snapshots | **Adopt at the evidence/API boundary** | Snapshot records may identify a published generation, source TRACE digest and typed outputs. Persistent snapshot serialization is a separate versioned contract; the graph core remains caller-owned and allocation-free. |
| 7 | Automatic retries | **Reject inside the evaluator** | PFL v1 is deterministic and sequential. The caller owns retry policy and must preserve measurement identity, context and idempotency. No internal polling or hidden worker retry. |
| 8 | Mode/context block | **Adapt to explicit target/profile arguments** | `.shw` already names a target; PFL documents sequential evaluation. Build/simulation profiles are immutable inputs, not dynamically mutable ambient modes. |
| 9 | Deferred/lazy binding | **Keep explicit evaluation** | PFL graph construction is separate from `pl_pfl_evaluate`; `plan_layers` is structural observation, not a scheduler. No first-read sensor access or deferred callbacks. |
| 10 | Generic value swap | **Keep in specific native kernels** | Array/channel swaps may be ordinary bounded C11 primitives where justified. They are not a universal language statement and must preserve caller-buffer ownership. |

## 3. Contracts, types, errors and module boundaries

| # | Proposal | Disposition | Pytyliki-specific interpretation |
|---:|---|---|---|
| 1 | Refinement/predicate types | **Adopt as descriptor/verifier constraints** | Enforce buffer capacity, dimensions, alignment, register width/access, numeric range and unit invariants in typed C records and `.shw` HIR. General source-level `where` types wait for a real Pytyliki compiler. |
| 2 | Phase-aware failures | **Adopt** | Native diagnostics should preserve stable status, phase, node/operation ID, source span when present and bounded details. Never replace the versioned C ABI status contract with free-form text. |
| 3 | Explicit require/expose contracts | **Adapt to headers and module contracts** | C public headers own exported APIs; `.shw` has `module` and `target` declarations. Iron Syntax remains a record grammar with no imports/exports. |
| 4 | Guard-based type narrowing | **Defer** | `.shw` currently uses fixed numeric/register types and explicit access effects. Narrowing requires branch syntax and a sound typed control-flow representation that does not exist in v1. |
| 5 | Exhaustive matching | **Defer** | No general ADT or match syntax is implemented. Do not add a decorative `exhaustive` keyword to a syntax-only frontend. |
| 6 | Unit-bearing literals | **Already partially implemented in .shw and PFL** | `.shw` normalizes a bounded physical-unit set; PFL v1 enforces exact unit compatibility with deliberately limited dimensional algebra. Extend only through a canonical unit registry and numeric conformance tests. Iron Syntax remains unchanged. |
| 7 | Function effect signatures | **Already explicit in .shw; different in PFL** | `.shw` declares and verifies an MMIO effect allowlist; these operations remain declarative HIR, not physical I/O. PFL's evaluation is pure over validated inputs; measurement acquisition stays in explicit adapters. |
| 8 | Partial argument binding | **Adapt to typed request records** | Use explicit request/config structures with field validation, size and ownership. No closures or function values are added to Iron, QCS or `.shw` v1. |
| 9 | Record projection | **Adapt to typed graph/report projections** | PFL `read`/`explain` expose typed values and provenance. Any future projection names exact fields and output types; no unrestricted dynamic object traversal. |
| 10 | Preconditions and postconditions | **Adopt at API/IR boundaries** | `pl_pfl_require_true` checks a published-generation invariant, and the `.shw` verifier rechecks HIR types/effects/access. These are bounded checks, not formal proofs of physical hardware safety. |

## 4. Composition, iteration and meta-forms

| # | Proposal | Disposition | Pytyliki-specific interpretation |
|---:|---|---|---|
| 1 | Indexed/stepped `for` loop | **Reject from current DSLs** | PFL is a bounded DAG (256 nodes); `.shw` is a declaration/expression subset; Iron is record-only; QCS is syntax-only. Internal C loops remain explicitly bounded. |
| 2 | Accumulator/reduce chain | **Candidate PFL native operation** | A future bounded reducer may aggregate a caller-supplied measurement window using a fixed operation enum, stable order, unit rules and finite buffer capacity. Do not accept arbitrary `step_fn` callbacks. |
| 3 | Function composition operators | **Adapt to dependency edges** | PFL composition is explicit typed graph wiring; `.shw` uses topological expression dependencies. No `>>`/`<<` function-value semantics are introduced. |
| 4 | Declarative named rules | **Keep in the hardware rule engine** | Hardware findings and action boundaries remain in the rule engine/policy layer. A source rule DSL must not silently authorize MMIO, DMA, IRQ or firmware behavior. |
| 5 | Scoped config override | **Adapt to immutable target profiles** | Target, ABI, unit tables, limits and allowlists are validated inputs. A temporary override creates a new profile/descriptor; it does not mutate active hardware configuration. |
| 6 | Dedented multiline literal | **Reject for current surfaces** | Iron Syntax v2 intentionally accepts one ASCII record per line. QCS and `.shw` have separate bounded string/comment rules; a multiline template is not needed for their current roles. |
| 7 | Seeded sequence generator | **Adapt to benchmark/test APIs only** | Repeat counts and deterministic test seeds belong in bounded workload configuration and test fixtures. They do not synthesize hardware evidence or trigger sensor polling. |
| 8 | Weighted branch selection | **Reject for hardware decisions** | Hardware access, capability grants and evidence classification must be deterministic. Seeded stochastic selection may be used only in an explicitly separate simulation/test workload with no device effects. |
| 9 | Scoped resource handle | **Adapt to typed memory/arena APIs** | Pytyliki already has typed views, checked slices, fixed-capacity arenas, checkpoints and pools. Add scopes/lifetime contracts at the C API boundary; do not expose raw handles through Iron or QCS. |
| 10 | Template/macro block | **Reject general user macros** | Use versioned static descriptors and build-time schema generation where needed. No user AST reflection, arbitrary code generation or executable template expansion is added to record/inspection DSLs. |

## 5. Cross-boundary contracts

### 5.1 Foreign Pact / C interoperability

Do not create a second C ABI named Foreign Pact. Reuse the versioned `pytyliki.c-abi.v1` contract and the separately defined Reaper DABI64 boundary according to their declared owners. They are not interchangeable.

Every native request/response continues to validate:
- ABI major/minor and `struct_size`;
- fixed-width fields, alignment, null/length pairing and checked size arithmetic;
- caller-owned buffer capacity and lifetime;
- target/profile identity and allowed flags;
- stable status and diagnostic mapping.

A C ABI structure is not a portable file or network format. Serialization needs a separate versioned fixed-endian schema.

### 5.2 Pact Results / error propagation

Use the existing native result pattern: stable status code plus a versioned diagnostic record and caller-owned output. Preserve the caller's output on failure unless a contract explicitly marks a partial result. Do not add postfix `?` syntax to Iron Syntax, QCS or `.shw`; none is a general-purpose executable source language.

### 5.3 SIMD and processor features

Pytyliki already reports usable AVX-family features with operating-system vector-state checks. That is feature evidence, not permission to execute an instruction. SIMD kernels must:
- select a target-qualified implementation only after hardware and OS-state checks;
- retain a scalar reference/fallback with identical edge semantics;
- verify alignment, tails, overflow, NaN/Inf and aliasing;
- prove numeric equivalence within documented tolerances;
- benchmark on named workloads before claiming a speedup.

Vector types do not enter a source language until their storage, ABI, alignment, lane, mask and fallback semantics are versioned.

### 5.4 Memory and formal assurance

The bounded arena/pool primitives and caller-owned memory model remain the default building blocks. Region reset must respect active borrows/checkpoints and generation identity. Do not promise constant-time destruction or use-after-free prevention until the native ownership/lifetime tests prove it.

PFL invariant checks and `.shw` HIR verification are useful executable checks; they are not theorem proving. A future proof feature must state its logic, assumptions, soundness boundary, solver limits and trusted computing base. A failed proof must reject or require an explicit runtime assertion, never silently mark a property proven.

## 6. Implementation sequence

1. Preserve Iron Syntax v2, QCS, PFL v1 and the current `.shw` grammar exactly.
2. Consolidate stable phase-aware diagnostics across C11 APIs without changing `pytyliki.c-abi.v1` layout.
3. Strengthen `.shw` dimension/effect/HIR verifier fixtures and PFL unit/provenance/generation tests.
4. Consider one bounded PFL aggregate/reducer API only after unit algebra, ordering and caller-buffer limits are fully specified.
5. Extend SIMD kernels only behind target checks and scalar-equivalence evidence.
6. Keep bootstrap/self-hosting as a separate toolchain project; do not present Iron Syntax or PFL as a compiler language.

## 7. Acceptance gates

- Clean CMake build and CTest on supported Windows/Linux toolchains.
- C ABI layout assertions and negative frames for size, alignment, version, overflow, ownership and denied target/effects.
- PFL deterministic-generation tests, failed-generation atomicity, provenance and unit mismatch fixtures.
- `.shw` valid/invalid grammar, typed HIR verifier, register access and effect-allowlist fixtures.
- SIMD scalar-reference equivalence and platform qualification before feature promotion.
- No unqualified physical MMIO/DMA/IRQ/firmware action, hidden polling, implicit network/process activity or false proof claim.

This map consolidates the thirty proposals into each existing owner. It does not establish a Pytyliki general-purpose language or alter any shipped source format.
