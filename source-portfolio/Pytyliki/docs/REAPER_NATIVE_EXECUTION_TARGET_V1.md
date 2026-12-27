# Reaper native execution target for Pytyliki v1

**Contract ID:** `reaper.pytyliki.native-execution.target.v1`  
**Status:** `specified` — target architecture only; not a shipped Reaper compiler backend  
**Owner of source language and semantics:** Reaper  
**Owner of native primitives and target execution substrate:** Pytyliki  
**Related source specification:** [Reaper Language Complete Specification v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md)  
**Existing metric ABI:** `pytyliki.c-abi.v1` — unchanged and separate  
**Date:** 2026-12-02

## 1. Purpose

This document defines the repository boundary for the future native execution path of Reaper programs. Reaper owns the `.rpr` language, grammar, semantics, type/effect analysis, canonical IR, bytecode, optimizer, diagnostics and developer tools. Pytyliki provides the bounded native execution counterpart: CPU/memory/compute primitives, target descriptors, native ABI services and platform adapters under explicit capabilities.

This is a target contract, not a claim that Pytyliki currently compiles or executes general Reaper programs. The current Pytyliki application remains a native C11 processor-systems workstation. Its existing Reaper integration runs pinned Reaper policy checks in CI; it does not install a Reaper runtime dependency into the desktop application.

## 2. Ownership model

| Concern | Owner | Rule |
|---|---|---|
| `.rpr` grammar and lexer | Reaper | Pytyliki does not parse or fork source syntax |
| AST, resolver and type checker | Reaper | Canonical language meaning stays upstream |
| Effects and capabilities at source level | Reaper | Native layer enforces the declared boundary |
| Typed IR and optimizer | Reaper | Pytyliki consumes verified target-neutral inputs |
| VM and bytecode semantics | Reaper | Native code must preserve Semantic Core behavior |
| Target descriptions and native primitives | Pytyliki | Expose bounded, versioned, evidence-backed services |
| Native execution adapter | Pytyliki, under Reaper contract | No independent language semantics |
| Cross-backend conformance | Shared | Reaper owns canonical fixtures; Pytyliki owns native ABI tests |
| Product/CI policy integration | Existing Pytyliki workflow | It remains separate from general program execution |

No third application-language layer is introduced. C11 is the current Pytyliki implementation substrate and its existing source tree is not relabelled as Reaper. A future migration of compiler/native responsibilities must preserve existing public ABI contracts and tests.

## 3. Current implementation facts

The repositories currently provide the following relevant pieces:

- Reaper has a normative Semantic Core v1 for its implemented language slice, an exact grammar profile, a seed conformance corpus, a Python compatibility runtime, a Python-hosted bytecode VM, a partial Reaper-authored compiler pipeline, a structural `reaper.ir.v1` verifier and an experimental scalar native AOT subset.
- Reaper's current pipeline is not a full self-hosting compiler. Its Typed AST/IR production and native backend integration are partial.
- Pytyliki provides the opt-in `pytyliki.c-abi.v1` native API for its documented operations, caller-owned buffer conventions and a separate diagnostics extension. Those APIs are not a general Reaper execution ABI.
- Pytyliki's C11 source inspection and system-array syntax validator are not general source-language compilers. Pytyliki must not duplicate Reaper's parser.
- Reaper's DABI64 Desktop Host contract is a separate pointer-free desktop service message boundary. It is not automatically the Reaper-to-Pytyliki in-process calling convention or a compiler backend ABI.

These facts constrain migration and must not be rewritten by a documentation-only change.

## 4. Target pipeline

The target path is:

```text
.rpr source
  -> Reaper lexer / parser
  -> canonical AST
  -> resolver + type/effect analysis
  -> Typed AST
  -> verified HIR / MIR
  -> optimizer + verifier
  -> target-independent native contract
  -> Pytyliki target adapter
  -> native execution or object output
```

The pipeline is one-way with respect to language authority: Pytyliki does not decide what a Reaper expression means. A backend request is accepted only when the input has a supported schema version, valid source provenance, valid types/effects and a successful verifier result.

The target bridge must not accept raw `.rpr` source and parse it independently. A source-text convenience endpoint, if ever proposed, must call the canonical Reaper frontend or use the exact same versioned parser component; a second grammar implementation is prohibited.

## 5. Version boundary

The proposed bridge identifier is `reaper.pytyliki.native-execution.target.v1`. This is a document-level target identifier, not yet an ABI implemented by an exported function.

It must not reuse or silently extend:
- `pytyliki.c-abi.v1`, which remains the existing metric/native operations ABI;
- `pytyliki.diagnostics-abi.v1`, which remains its separately versioned diagnostics extension;
- `reaper.dabi64.desktop.v1` / DABI64 Desktop Host, which defines a different desktop request/response boundary;
- the current Reaper System Runtime ABI, which has its own scope and host-dispatch maturity.

A concrete execution ABI is a separate decision. It requires its own public header or equivalent machine contract, version negotiation, exact layout, tests, change policy and migration notes. No compatibility claim is implied by the proposed identifier.

## 6. Request model

A future request must be fixed-width and explicitly versioned. It may contain:

| Field | Meaning | Validation |
|---|---|---|
| `struct_size` | Actual caller-provided record capacity | Must cover the required version prefix |
| `abi_version` | Execution ABI version | Exact supported version or explicit compatible prefix |
| `request_id` | Caller-chosen request identity | Bounded, non-secret, duplicate policy defined |
| `target_id` | Qualified platform/architecture profile | Must exist in target registry |
| `ir_schema` | Typed IR version | Must be explicitly supported |
| `module_size` | Serialized module byte count | Bounded before reading |
| `module_data` | Borrowed module bytes or opaque buffer handle | No retention after sync call unless separately registered |
| `capability_mask` | Explicit operation grants | Unknown bits rejected; deny takes precedence |
| `resource_budget` | Time, memory, output and instruction ceilings | Values validated against host policy |
| `flags` | Defined execution options | Unknown flags rejected |

Exact field widths, alignment, offsets and encoding must be frozen only when the ABI is implemented. This table is a design requirement, not a binary-layout declaration. Raw C structure layout must not be used as a cross-process wire format.

## 7. Response model

A response reports:
- ABI version and struct size;
- matching request identity;
- stable machine status;
- execution state (completed, rejected, cancelled, timed out, partial or failed);
- output/result buffer size and validity;
- diagnostic code/severity and source span when available;
- resource counters with explicit units;
- target identity and backend version;
- optional trace/provenance digest;
- a flag indicating whether any externally observable effect was committed.

Human-readable diagnostic text is explanatory only. Consumers branch on stable codes and statuses. A failed operation must not expose an unmarked partial result as a complete value. The contract must define whether output remains untouched on failure or contains a versioned partial record.

## 8. Buffer ownership and lifetime

The default interface uses caller-owned buffers and synchronous borrowed arguments:

1. Caller allocates request, module and response buffers.
2. Caller supplies the true writable capacity for every output.
3. Pytyliki validates all sizes and alignment before access.
4. The callee may read borrowed inputs only for the duration of the call.
5. The callee writes no more than the declared response capacity.
6. The callee does not retain pointers after return.
7. The callee does not allocate memory that the caller is expected to free unless a separate allocator contract exists.
8. On failure, output state follows the documented unchanged/partial rule.
9. Count × element-size and all offset computations use overflow-checked arithmetic.
10. Reusing one mutable output buffer concurrently is unsupported unless the ABI explicitly defines synchronization.

A future asynchronous API requires explicit buffer registration, lifetime handles, cancellation, completion polling and release semantics. It must not be inferred from a synchronous call.

## 9. Execution effects and safety

Pytyliki must not infer permission from the existence of a source operation. Before executing a request, it validates the effect set and explicit grants. Unknown grants fail closed. Device writes, MMIO, DMA submission, privileged CPU operations, process creation, filesystem mutation, network transmission and driver/firmware operations are excluded from the default native execution profile.

The native adapter runs only operations included in its target feature matrix. A feature absent from the matrix returns a stable unsupported-target status before partial execution. A fake backend is useful for tests, but it remains a fake backend and does not qualify physical hardware support.

No hidden network, shell, subprocess, driver installation or firmware programming is introduced by compiler execution. Local execution is the default. Optional telemetry is off unless separately and explicitly enabled.

## 10. Diagnostics and source mapping

The source-language diagnostic contract belongs to Reaper. Pytyliki may return a native failure code or backend detail, but it must not invent source coordinates.

Where a backend error can be associated with an IR instruction, the request must carry sufficient source identity and mapping metadata to return the original Reaper span. Coordinates must be explicitly identified as UTF-8 byte offsets, code points or UTF-16 units; the values are not interchangeable.

Diagnostic records separate machine status from user-facing message. Any ABI diagnostic extension must have its own version, size and layout checks and must not silently mutate the existing `pytyliki.diagnostics-abi.v1`.

## 11. Determinism and resource budgets

The target adapter validates a bounded execution budget before entering the native path. At minimum, the future contract must define maximum module bytes, instruction/operation count, stack/frame bytes, heap/arena bytes, output bytes, call depth, external-call duration and concurrent work count.

If determinism is claimed, it must define stable input ordering, numeric rules, seed handling, external input transcript and observable effect order. Wall-clock time, hardware counters, concurrent scheduling and physical device behavior are nondeterministic inputs unless captured or excluded.

Cancellation and timeout must leave the response in a defined state. Retrying a request must not repeat non-idempotent effects unless the request identity and deduplication policy guarantee safe replay.

## 12. Target and feature negotiation

The target descriptor includes architecture, operating system, word width, byte order, calling convention, alignment, usable instruction-set features, object format and runtime restrictions. A CPU feature is usable only when hardware support and OS-managed state are both validated.

Feature support is reported per construct/opcode/type and runtime effect. A backend does not claim general Reaper support because it can run scalar arithmetic. The matrix distinguishes:
- accepted by lexer/parser;
- accepted by semantic analysis;
- represented in typed IR;
- accepted by native backend;
- executed and verified on a target;
- covered by cross-backend conformance.

Unsupported combinations fail explicitly. No silent fallback to an unreported interpreter or another backend is allowed.

## 13. Required verification

### 13.1. ABI layout

For every public record, native tests assert:
- total size;
- alignment;
- every field offset;
- fixed-width integer type;
- calling convention;
- symbol visibility;
- version constants.

The checks run on every supported ABI/target combination. A layout change that affects existing consumers requires a new ABI version.

### 13.2. Contract tests

The test suite must include:
- valid request/response;
- unsupported ABI version;
- undersized request and response;
- incorrect declared capacity;
- null pointer with non-zero size;
- overflow in count/size arithmetic;
- unknown target;
- unsupported IR schema;
- malformed typed IR;
- unknown opcode/flag/capability;
- denied effect;
- exhausted budget;
- timeout and cancellation;
- partial output;
- diagnostic mapping;
- repeated request identity;
- concurrent independent buffers;
- deterministic replay;
- corrupted or truncated module bytes.

### 13.3. Differential conformance

Reaper owns the canonical source fixtures and expected semantic behavior. Pytyliki supplies target execution evidence for the features it implements. For every overlapping supported feature, tests compare return/result, output sequence, stable error class/code, observable effect order and declared resource counters.

No overall parity percentage is inferred from a small seed corpus. Coverage is reported by semantic feature and target profile. A mismatch blocks the affected feature from the native support matrix.

## 14. Integration with the existing Pytyliki product

The current Pytyliki product remains a local C11 processor-systems workstation. Existing processor discovery stays read-only; metrics and buffers stay bounded; hardware abstractions using fake backends remain simulations; no physical MMIO/DMA backend is implied.

The existing `reaper-policy.yml` workflow continues to pin Reaper and evaluate the explicit resource policy fixture in CI. That policy integration is not converted into application runtime execution. The future native compiler/backend target is a separate migration workstream and does not alter the installed desktop application dependency model by itself.

The existing `pytyliki.c-abi.v1` symbols and layouts remain unchanged. The metric bridge stays opt-in and requires an explicitly selected trusted library. New compiler functions are added only after the execution ABI has been designed, tested and reviewed.

## 15. Migration gates

**Gate N0 — contract review:** approve ownership, data model, effect policy and version boundaries. No ABI symbols are exported.

**Gate N1 — ABI prototype:** implement fixed-width records, version negotiation, size/layout assertions and caller-owned buffers. No general source parsing and no privileged effects.

**Gate N2 — verified IR request:** accept one narrowly defined, verified IR slice. Reaper provides canonical serialization; Pytyliki rejects unsupported schema/opcodes.

**Gate N3 — scalar execution:** run a small documented scalar subset with exact error and output parity. Keep unsupported features explicit.

**Gate N4 — control flow and memory:** add blocks, branches, calls, bounded memory and ownership only with new conformance fixtures and verifier invariants.

**Gate N5 — target qualification:** qualify each architecture/OS/compiler combination separately. Do not infer ARM64 or other target support from x86-64 results.

**Gate N6 — removal of bootstrap paths:** retire a compatibility component only after clean-checkout Reaper/Pytyliki CI, semantic parity, runtime tests, tool integration and migration evidence pass.

## 16. Explicit non-goals

This contract does not add a Pytyliki parser for `.rpr`; does not turn Pytyliki into the language authority; does not make `pytyliki.c-abi.v1` a general compiler ABI; does not conflate DABI64 Desktop Host with native calls; does not enable physical MMIO, DMA or privileged registers; does not install drivers or flash firmware; does not claim a full self-hosting Reaper compiler; and does not remove the current Python/C17 bootstrap code.

## 17. Acceptance summary

The target is ready to move from `specified` to an implemented ABI only when:
1. the versioned request/response schema and public layout are frozen;
2. the native producer/consumer code is present;
3. ABI size/alignment/offset tests pass;
4. malformed input and resource boundaries are covered;
5. source mapping and stable diagnostics are available;
6. denied effects are proven to have no external impact;
7. Reaper and Pytyliki run the same conformance fixtures for the shared feature subset;
8. clean-checkout CI exercises the complete path;
9. docs, project contracts and release notes show the exact supported matrix;
10. independent review confirms there is no hidden fallback or duplicated language semantics.

Until then, this page is a target architecture document and must remain labelled `specified`.


## Stream processing companion contract

The proposed ten-stage flow profile and its single canonical source-level graph are described in the upstream [Reaper Stream Processing v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_STREAM_PROCESSING_V1.md). Pytyliki's stage-by-stage native boundary, numeric preconditions, memory rules and CTest/ABI acceptance gates are recorded in [Reaper Stream Native Primitives v1](REAPER_STREAM_NATIVE_PRIMITIVES_V1.md).

Both documents are target specifications only. The Stream Processing syntax is not part of the current Reaper Semantic Core v1 grammar, and none of the ten stream stages is hereby declared a shipped Pytyliki runtime function. The existing C11 ABI and the current Reaper CI policy integration remain unchanged.
