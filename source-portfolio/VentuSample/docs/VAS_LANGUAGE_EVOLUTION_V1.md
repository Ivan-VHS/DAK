# Ventu Audio Script evolution — offline DSP capability map v1

**Status:** design roadmap; VAS v1 syntax and implementation are unchanged.  
**Language owner:** VentuSample.  
**Normative v1 contract:** [Ventu Audio Script v1](VENTU_AUDIO_SCRIPT_V1.md).  
**Related architecture:** [offline audio architecture](ARCHITECTURE.md).

## 1. Scope and compatibility

VAS is a bounded declarative language that compiles a finite source document into `QuantumAudioChainStep` records. It does not provide a general-purpose runtime, real-time callback execution, file/network/process effects or dynamic plugin loading.

The v1 chain already has an important transactional property: processing occurs on a private candidate buffer and the caller's original audio is committed only after every DSP step succeeds. This runtime guarantee should remain the single transaction authority; it should not be reimplemented as a second source-language transaction model.

The thirty proposals below are classified as:
- **Adopt** — directly useful as a bounded VAS/domain capability;
- **Adapt** — keep the behavior in an existing typed API, catalogue, manifest or host workflow rather than adding general syntax;
- **Defer** — possible future versioned feature, dependent on domain contracts;
- **Reject** — conflicts with deterministic offline processing or the deliberately small language.

No proposal in this document is executable VAS syntax.

## 2. Data flow, transformations and state

| # | Proposal | Disposition | VentuSample interpretation |
|---:|---|---|---|
| 1 | Named pipeline steps | **Adopt for VAS v2** | Add optional stable step IDs/labels to a chain step for diagnostics, provenance and UI navigation. Labels must not change plugin order or DSP semantics. |
| 2 | `mutate ... within` | **Adapt to the transaction API** | The DSP chain already mutates a private candidate buffer and commits on total success. Keep mutable sample storage out of the DSL; expose no arbitrary field mutation. |
| 3 | Conditional branch in a pipeline | **Defer** | A future conditional may branch only on explicit, immutable compile-time/profile metadata or validated buffer metadata. No unbounded sample-dependent control flow or real-time branch scheduler. |
| 4 | Unpack with fallback | **Adapt to typed input validation** | WAV and pack parsers must return explicit diagnostics for unsupported/malformed layouts. Never substitute guessed sample rate, channels or format through a silent fallback. |
| 5 | Attempt/commit/rollback block | **Already provided by runtime transaction** | Keep transaction staging in `processQuantumAudioChain`; prove that a failed step leaves the caller buffer byte/value-equivalent to its pre-call state. Do not add duplicate `commit`/`rollback` statements to VAS. |
| 6 | Named snapshots | **Adopt as session evidence** | Creative Session may record source-buffer digest, script/chain digest, seed, parameters and output measurements. Prefer fingerprints and bounded receipts over cloning large audio buffers. |
| 7 | Automatic retries | **Reject for DSP execution** | DSP failures are usually deterministic for the same input/parameters. A retry must not disguise a bad parameter, invalid buffer or failed kernel. Any future file-operation retry belongs to the explicit host I/O layer with finite idempotency rules. |
| 8 | Mode block / dry run | **Adapt to current API split** | `compileAudioScript` is pure plan validation; `executeAudioScript` performs offline rendering. The distinction is already clearer than a mutable ambient mode. |
| 9 | Deferred binding | **Reject lazy side effects** | Resolve plugin IDs and validate every parameter before rendering. No first-access plugin lookup, delayed file read or event-triggered execution. |
| 10 | Generic `swap` | **Adapt to a named DSP operation** | Channel swap/routing may be a built-in DSP module if a measured use case exists. Variable/pointer swapping is not a VAS language feature. |

## 3. Contracts, types, errors and module boundaries

| # | Proposal | Disposition | VentuSample interpretation |
|---:|---|---|---|
| 1 | Refinement/predicate types | **Adopt in plugin descriptors first** | Each plugin control should declare its domain, finite-value rule, range, default and unit. VAS v1's normalized `amount/tone/rate/mix` remain `[0,1]`; physical-unit controls need explicit versioned metadata before new literals are accepted. |
| 2 | Phase-aware failure records | **Adopt** | Extend the diagnostic/report contract with a phase (`lex`, `parse`, `catalogue`, `validate`, `render`, `commit`) while retaining stable `VAS-*` codes, source offset, line and column. |
| 3 | Explicit require/expose contracts | **Adapt** | Compilation requires a known built-in plugin catalogue entry; output receipts may expose approved metrics and provenance. Do not add external package imports or dynamic module loading to VAS. |
| 4 | Guard-based type narrowing | **Defer** | VAS v1 has no algebraic data types or branch syntax. First make audio format, channel count, sample rate and buffer state explicit in the host API; do not fake type narrowing with boolean flags. |
| 5 | Exhaustive matching | **Defer** | No `match` or user-defined enum surface exists. If a future typed result/format sum type enters VAS, every variant must be covered by the compiler and tests. |
| 6 | Unit-bearing literals | **Adopt through catalogued units** | Future controls may use units such as Hz, ms, frames or dBFS only when the owning plugin descriptor defines conversion, valid range and canonical storage. Normalized v1 controls are not reinterpreted as physical units. |
| 7 | Function effect signatures | **Adapt to plugin metadata and API contracts** | Declare the offline effects of each built-in step (buffer read/write, bounded temporary allocation, analysis). No filesystem, network, process, device or real-time callback effect is introduced. |
| 8 | Partial argument binding | **Already present in bounded form** | Plugin blocks bind named controls and inherit catalogue defaults. Keep this data binding; do not introduce first-class functions, closures or arbitrary partial application. |
| 9 | Record projection | **Adapt to typed chain/manifest fields** | The compiler lowers plugin IDs and validated controls into typed chain-step records. Result projection belongs in the versioned audio-evidence/manifest contract, not arbitrary record introspection in source. |
| 10 | Preconditions and postconditions | **Adopt as chain contracts** | Validate buffer format, frame/channel bounds, finite samples and plugin parameter constraints before processing; validate output shape and signal integrity before transactional commit. These are executable checks, not theorem proofs. |

## 4. Composition, iteration and meta-forms

| # | Proposal | Disposition | VentuSample interpretation |
|---:|---|---|---|
| 1 | Indexed/stepped `for` loop | **Reject in VAS** | Repeated plugin steps are written explicitly and remain bounded by the existing 133-step cap. General loops and index mutation would turn a plan format into a scripting runtime. |
| 2 | Accumulator/reduce chain | **Adapt to audio-evidence APIs** | RMS, peak, crest and loudness reductions belong in the bounded analysis/evidence layer. A VAS reducer is deferred until its order, numeric behavior and buffer limits are specified. |
| 3 | `f >> g` / `g << f` composition | **Keep existing chain ordering** | The `chain { plugin ... }` block already expresses left-to-right composition. No second pipeline operator or function-value model is needed. |
| 4 | Declarative named rules | **Adapt to profiles/presets** | Reusable production rules remain versioned preset/profile data and built-in DSP descriptors, not arbitrary user-defined rule code. |
| 5 | Scoped configuration block | **Adapt to immutable preset context** | Presets and Creative Session settings provide explicit typed configuration. A future override creates a validated local plan; it must not mutate global settings or hidden process state. |
| 6 | Dedented multiline literal | **Defer** | Current VAS values are short names, IDs and numeric controls. Add multiline text only for a concrete, bounded metadata/template requirement. |
| 7 | Seeded sequence generator | **Already owned by the generator layer** | Seeded beat/sample generation belongs to the Ventu core and deterministic seed-stream contract, not an embedded general generator in VAS. |
| 8 | Weighted branch selection | **Reuse Stochastic Router** | Weighted routing and variation are already owned by the seeded stochastic router. VAS should reference an explicit versioned route/profile rather than define a second random-choice semantics. |
| 9 | Lexical file-handle scope | **Reject in VAS** | VAS operates on a caller-owned in-memory `AudioBuffer`. WAV/pack import/export and file lifetime remain explicit host operations with native RAII and bounds. |
| 10 | Macro/template block | **Adapt to versioned chain presets** | Reusable chain fragments may be declarative preset data with schema/version/digest. No AST macros, reflection or arbitrary source generation. |

## 5. Priority implementation sequence

1. **VAS v1 stability:** keep the current grammar, normalized control range, plugin resolution and offline transaction semantics unchanged.
2. **Catalogue contracts:** add typed per-control metadata and explicit units only where supported by the actual DSP kernel.
3. **Diagnostics:** align compiler and execution reports by phase, stable code, source provenance and failed step ID.
4. **Named steps and receipts:** add optional step identity and deterministic chain/source fingerprints without altering processing order.
5. **Output gates:** expand pre/post buffer invariants and prove failed execution never changes the caller's original buffer.
6. **Only then consider VAS v2 branching:** use finite, deterministic metadata predicates with explicit bounds; no general loops, closures or hidden effects.

## 6. Acceptance gates

- Compile is deterministic and has no audio/file/device/network effects.
- Every plugin/control resolves through the built-in versioned catalogue.
- Parameter range, unit, buffer shape and arithmetic limits are checked before DSP execution.
- Every step is bounded; every failure has a stable phase/code and originating step.
- The renderer works on a private candidate and commits only after all steps succeed.
- Golden tests cover successful chains, invalid parameters, missing plugins, malformed source, failed DSP steps, exact source locations and unchanged caller buffer on failure.
- No VAS path executes inside a real-time audio callback or loads an external plugin/library.

The language stays a small offline audio-plan format. DSP kernels, seeds, stochastic routing, memory ownership and file operations remain owned by their existing native APIs.
