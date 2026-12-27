# Polyglot Native Host Contract v1

**Host contract:** `pytyliki.polyglot-host.v1`  
**Host manifest:** `federation/polyglot/host.v1.json`  
**Schema:** `schemas/pytyliki.polyglot-host.v1.schema.json`  
**Upstream catalog:** [Reaper — 55-technology catalog](https://github.com/Ivan-VHS/Reaper/blob/main/language/polyglot-toolchain-catalog.v1.json)  
**Status:** metadata-only host declaration; no foreign adapter is executable.

## 1. Responsibility boundary

Reaper owns language semantics, typed program meaning, effect policy and application orchestration. Pytyliki owns native mechanisms: fixed-width numeric contracts, memory and buffer lifetimes, SIMD, DSP kernels, embedded targets, MMIO, DMA and IRQ-safe operations. A technology in the upstream catalog does not transfer ownership of these mechanisms.

Pytyliki does not embed 55 language runtimes. The host manifest selects only a narrow group of system, DSP and proof-tool candidates that may eventually produce native artifacts or evidence. Every candidate is currently `catalogued` and `disabled`.

## 2. Current executable boundary

The repository currently exposes `pytyliki_ffi` ABI v1. The ABI is a stable C11 bootstrap boundary, not a general foreign plugin loader. This change does not modify its structs, symbols, calling convention or ownership rules.

A future native artifact must satisfy all of the following before it is considered for build-time linking:

- fixed-width types, explicit alignment and calling convention;
- ABI version and structure-size checks on every public record;
- caller-owned buffers and explicit lifetime/ownership rules;
- allowlisted symbols and a closed, reviewed dependency set;
- exact target triple, pointer width and endianness match;
- recomputed SHA-256 artifact digest and provenance/license data;
- bounded input/output sizes and explicit failure semantics;
- native tests for malformed input, boundaries, overflow, determinism and ABI compatibility.

Dynamic loading, `dlopen`, JIT, runtime source compilation and arbitrary script dispatch remain disabled. Candidate build tools are separate, explicitly invoked build dependencies; they are not invoked by the Pytyliki runtime.

## 3. Audio, DSP and interrupt constraints

The native core and its real-time paths do not inherit the execution model of an external DSP environment. Faust or Csound generated code may be evaluated as offline artifacts. Pure Data, Max/MSP and SuperCollider remain separate hosts/services unless a specific bounded IPC bridge is designed and tested.

No external adapter may be called from an audio callback or IRQ in v1. A future real-time admission requires:

1. static or preallocated memory for the full processing lifetime;
2. no allocation, blocking lock, file/network I/O, process spawn or unbounded wait in the callback;
3. bounded loop/work count and explicit buffer/channel limits;
4. validated sample format, frame count, alignment and channel layout;
5. target-specific worst-case execution/deadline evidence under contention;
6. deterministic failure behavior and a bypass/fallback path.

A DSP label, low average CPU use or successful offline render does not establish deadline safety.

## 4. Formal proof evidence

Coq, Agda, Idris, Lean and Isabelle/HOL are proof-tool candidates, not trusted runtime authorities. A proof result must identify the exact source and artifact digests, property, assumptions, prover version and certificate format. Acceptance requires independent checking of the certificate or a separately justified trusted checker. A process exit code, screenshot or textual theorem statement is not proof.

## 5. Reaper ↔ Pytyliki contract

The intended direction is one-way ownership with explicit requests:

- Reaper sends a versioned native-work contract, target and required capabilities.
- Pytyliki validates the contract and executes only its own implemented native mechanism.
- Results return as fixed-width records with explicit status, diagnostics and source provenance.
- Pytyliki does not reinterpret Reaper application policy or grant itself additional permissions.
- Reaper maps native diagnostics back through the declared source-map identity; missing mapping is reported as unmapped, never guessed.

The existing Reaper IR v1 is not accepted as a universal foreign-language IR. Semantic import remains blocked until a typed successor carries source-byte spans, SourceMap identity, typed operands, effects, ownership and ABI facts and is checked by a shared verifier.

## 6. Security invariants

- Adapter execution, dynamic loading, runtime code generation, process spawning, shell dispatch and network access are disabled by default.
- Hardware access comes only from Pytyliki's own explicit native capabilities.
- No FFI callback is admitted to IRQ or audio callback context.
- No pointer is retained past the documented call unless a separate lifetime contract exists.
- Tool and artifact versions are pinned; artifact digest is recomputed by the host.
- Limits are enforced before dispatch and failure outputs are deterministic.
- The upstream catalog is metadata, not an installation list or a runtime dependency list.

## 7. Delivery gates

| Gate | Deliverable | Current status |
|---|---|---|
| PNF-0 | Host manifest and strict schema | Included as metadata |
| PNF-1 | Read-only discovery of selected toolchains | Not implemented |
| PNF-2 | Artifact manifest and ABI admission validator | Specified upstream; not implemented here |
| PNF-3 | One reviewed static native artifact | Not implemented |
| PNF-4 | Real-time safety evidence for a specific target | Not implemented |
| PNF-5 | Independent formal-proof certificate checker | Not implemented |

Do not change these statuses based on the number of catalog entries. A stage advances only with implementation and test evidence.
