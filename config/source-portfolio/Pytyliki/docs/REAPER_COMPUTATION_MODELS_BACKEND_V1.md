# Reaper Computation Models Backend v1

**Status:** native integration crosswalk and verification contract. This document does not introduce a second language or claim all fifteen model families are implemented.

Reaper owns source grammar, application semantics, evaluation order, policy, canonical graph meaning and high-level orchestration. Pytyliki owns bounded native mechanisms that Reaper may request through explicit versioned contracts: processor/platform descriptions, memory and capability checks, transactional buffers, measurements and DSP.

## 1. Model-to-native mapping

| Model family | Pytyliki ownership | Existing implementation anchor | Explicit non-claim |
|---|---|---|---|
| KINETIC | Native pipeline-stage planning and bounded stream measurements | `src/pipeline.c`, `src/trace.c` | The pipeline planner is a deterministic plan, not a scheduler. It does not implement backpressure or a hard real-time stream graph. |
| LEXICON | Validation of native target, memory-map, capability and numeric preconditions | `src/low_level_contract.c`, `src/budget.c` | No general theorem prover or cross-repository policy engine. |
| TOPOS | Architecture catalogues and bounded dependency metadata | `src/architecture_atlas.c`, `src/architecture_atlas.h` | Architecture profiles are metadata; they do not probe all hardware or execute routes. |
| VESSEL | Explicit staged/committed state and rollback | `src/runtime_transaction.c` | The transaction object is not a formal finite-state-machine language or reachability proof. |
| COVENANT | Capability-gated memory, MMIO and interrupt operations | `src/low_level_contract.c` | A descriptor does not establish Rust-like borrow checking or page ownership by itself. |
| CONSTELLATION | Target profiles and fixed subsystem boundaries | `src/architecture_atlas.c`, `src/low_level_contract.h` | No implicit cross-domain wiring or hidden device discovery. |
| PULSE | Measurement of repeated cadence and drift | `src/trace.c`, `src/clock.c` | Cadence analysis is descriptive and is not a scheduler, deadline guarantee or WCET certificate. |
| AEGIS | Explicit native capability checks and ABI diagnostics | `src/low_level_contract.c`, `src/diagnostics_abi.c` | No general effect inference engine; capability bits do not make arbitrary native calls safe. |
| INVARIANT | Bounded numeric, budget, range and buffer validation | `src/budget.c`, `src/audio_dsp.c`, `src/low_level_contract.c` | No general SMT solver or arbitrary invariant proof. |
| CHRONICLE | Measurement provenance, checksummed snapshots and recovery | `src/trace.c`, `src/snapshot_store.c` | A checksum detects accidental corruption; it does not prove origin authenticity or provide a cryptographic signature. |
| QUORUM | No native consensus owner in v1 | None | Distributed quorum/consensus is not implemented and must not be approximated by a local counter. |
| TESSERA | Bounded numeric field/array processing and audio metrics | `src/system_array.c`, `src/audio_dsp.c`, `src/compute_ops.c` | No general tensor compiler or unconditional SIMD/vectorization promise. |
| NEXUS | Read-only observational analysis and trace capture | `src/audio_dsp.c`, `src/trace.c` | The audio analyzer is allocation-free and does not mutate input. Hard real-time timing/non-interference has not been certified. |
| VOW | Versioned capability descriptors and bounded DMA/MMIO/IRQ contracts | `src/low_level_contract.h`, `src/low_level_contract.c` | Validating a DMA capability is not page pinning, DMA submission or hardware activation. |
| CODEX | Native pipeline/build validation; native transformation mechanisms only when explicitly specified | `src/pipeline.c`, CMake/CTest | No general user-authored IR rewrite engine or termination proof. Reaper remains owner of language-level optimization semantics. |

## 2. Stable ownership boundary

The native side accepts concrete, validated requests. It must not accept Reaper source text and reinterpret language semantics independently.

The intended call path is:

```text
Reaper .rpr
  -> canonical semantics / typed IR / effect and capability check
  -> versioned Pytyliki request
  -> native boundary validation
  -> bounded C11 mechanism
  -> versioned result / diagnostic / provenance
  -> Reaper continuation
```

Native contracts must validate ABI version, structure size where the ABI uses sized structures, lengths, dimensions, integer overflow, target limits and required capabilities before touching data or a host callback. Outputs are published only after successful completion when the operation promises transactional output.

No implicit network, shell, process, filesystem mutation, firmware installation or physical hardware write is introduced by this crosswalk. A host-provided fake backend remains suitable for deterministic tests; it is not evidence of real hardware behavior.

## 3. Shared acceptance invariants

- **Bounded inputs:** every count, byte length, index, rate, dimension and identifier is range-checked before pointer arithmetic or host access.
- **Capability gate:** native reads/writes/IRQ/DMA use the exact operation capability; a declared memory region alone is not authorization.
- **Explicit ownership:** caller-owned views are not retained after return. Any persistent state has a named lifecycle and destroy/recovery path.
- **Transactional publication:** on validation or computation failure, caller-visible output remains unchanged unless the API explicitly documents otherwise.
- **Deterministic behavior:** planners and canonical summaries use stable ordering. Measurement values retain their provenance and are not silently promoted to certified facts.
- **Read-only taps:** observation APIs do not alter the source buffer or control device state.
- **Versioned evidence:** ABI schema, source digest, measurement window and quality metadata remain explicit.
- **No fabricated guarantees:** a cadence score is not WCET; a capability descriptor is not a physical operation; a profile catalogue is not a probe; a local staged state is not a distributed consensus.

## 4. Integration test

`tests/test_computation_models_integration.c` exercises the existing native building blocks together:

1. deterministic C11 pipeline planning;
2. architecture profile lookup;
3. cadence analysis at a declared sample interval;
4. staged/committed transaction rollback;
5. read-only DSP input analysis.

This is an integration crosswalk, not proof that the fifteen language-level models have become executable features. The test is registered as `computation-model-crosswalk-tests` in CTest.

Build and run:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R computation-model-crosswalk
```

## 5. Future native work gates

A new native primitive needs a versioned API, bounded ownership/lifecycle, explicit error model, positive and negative C tests, sanitizer coverage where supported, and a Reaper/Pytyliki contract fixture. Real-time, SIMD, DMA, MMIO and WCET claims require target-specific measurements and hardware evidence; host-only tests cannot establish them.
