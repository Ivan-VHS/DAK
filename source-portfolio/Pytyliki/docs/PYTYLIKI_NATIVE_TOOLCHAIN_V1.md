# Pytyliki native language and systems-toolchain contract v1

**Workstream:** RPR-PYT-MIGRATION-2026 · **Slice:** MIG-03  
**Status:** target contract; the complete Pytyliki compiler/runtime and native toolchain are not yet qualified.  
**Owner:** Ivan-VHS/Pytyliki

## 1. Purpose

Pytyliki is the sole native systems and compute language in the VHS ecosystem. It provides bounded, deterministic mechanisms that Reaper and other products consume through explicit versioned interfaces.

The current C11 implementation is a bootstrap of the native layer. It is not the final language contract and does not authorize new permanent C/C++ subsystems or a parallel implementation language.

## 2. Ownership boundary

Pytyliki owns:

- processor topology and ISA discovery, target descriptors and hardware capability records;
- typed memory regions, allocators, address-space primitives and bounded resource operations;
- MMIO, DMA, IRQ, timer, bus and device mechanisms behind target-specific capability grants;
- processor/MCU programming primitives, target profiles, transport adapters and read-back verification;
- native binary parsing, hashing, codecs and bounded byte-buffer operations;
- deterministic numerical, vector, DSP, resampling, spectral and audio-buffer kernels;
- native OS mechanisms used by DAK, with Reaper retaining policy and admission decisions.

Reaper owns application workflows, musical intent, pack recipes, manifests, policy, device/driver evidence interpretation, OS service policy and orchestration.

Pytyliki must not absorb Reaper policy or product UI. Reaper must not reproduce Pytyliki kernels or reach hardware through an undocumented path.

## 3. Target language and compiler requirements

The Pytyliki language/toolchain must be specified and tested as a real language, not inferred from the current C11 source tree.

Required stages:

1. Normative UTF-8 lexical and grammar rules, token IDs, source spans and bounded parsing.
2. Canonical AST/typed hardware IR with explicit units, address spaces, regions, effects, ownership and target constraints.
3. Independent IR verification: symbol references, type/dimension consistency, source bounds, effect allowlists and memory-region permissions.
4. A qualified compiler/backend with reproducible output, explicit target triple and versioned object/relocation contracts.
5. DABI64-compatible native calling convention, fixed-width types, alignment/layout rules and explicit error/ownership semantics.
6. Native runtime and target adapters whose privileged operations require an explicit capability grant.
7. Reaper-facing typed request/response contracts and a compatibility suite.

A restricted host backend or structural parser is a milestone, not a complete production compiler. C code generation may exist only as a bounded bootstrap bridge; it is not the long-term Pytyliki execution model.

## 4. Native systems and processor programming

### P0 — safe target model

- Target identity is checked before any write operation.
- Memory maps, register banks, address ranges, erase/write units and device capabilities are declared by versioned target data.
- Parsing and image loading are bounded; integer overflow, overlap, path traversal and unsupported formats are rejected.
- Read/write/erase operations are separate capabilities. Read-only inventory is the default.
- Every write has an explicit dry run, target identity check, expected range, precondition report and read-back verification.
- Irreversible protection changes are represented as separate high-risk operations with explicit consequence text and a deliberate confirmation step.
- Interrupted programming produces an incomplete transaction record and a recovery path; it must not report success.

### P1 — qualified transport and debug path

Only add a transport after it has a tested target profile and hardware evidence:

- SWD/JTAG and CMSIS-DAP/ST-Link/J-Link adapters where licensing and protocol requirements permit;
- UART/DFU bootloader transports with bounded retry and timeout policy;
- flash algorithms, sector planning, read-back/hash verification and preservation of calibration/OTP areas;
- GDB-compatible debug transport, breakpoints/watchpoints, register views and fault decoding;
- SVD-derived peripheral views with access semantics and safe register write policy.

Do not claim a physical programmer, debugger or target family is supported until a real board test, read-back verification and failure-path test exist. Simulator/fake-backend tests are explicitly labeled.

## 5. DSP and numerical engine

Pytyliki is the canonical owner of native DSP kernels used by VentuSample.

Required foundations:

- checked audio-buffer descriptors: sample rate, channels, frame count, layout, precision and capacity;
- float64 internal accumulation for the deterministic offline mastering path, with conversion only at export boundaries;
- deterministic PRNG with stable algorithm/version and domain-separated seed streams;
- bounded filters, resamplers, saturation, compressor/limiter and measurement kernels;
- sample peak and true-peak measurement as distinct metrics;
- short one-shot loudness analysis based on peak, true peak, attack-window RMS and crest factor; integrated LUFS reserved for material long enough for the measurement model;
- one-shot fade and loop seam policies kept separate;
- NaN/Inf, DC, clipping, buffer-shape and boundary validation;
- PCM16/PCM24/Float32 serialization and deterministic dither only when reducing integer bit depth.

The Reaper side owns musical/profile policy, the ordered mastering graph, variation decisions, recipes and pack manifest. Pytyliki computes the requested native operations and returns bounded measurements.

Do not create a duplicate permanent DSP implementation in another repository. Move canonical kernel ownership together with source provenance, ABI, tests and a compatibility window.

## 6. Reaper integration contract

- Native interfaces are versioned and fixed-width; every structure carries version and size fields.
- Buffers are caller-owned unless ownership transfer is explicit in the contract.
- Pointer, length, alignment, stride and capacity are validated before access.
- Errors use stable codes and structured payloads; no ambiguous success values.
- Device, memory, clock, file, network and privileged operations are explicit effects and capability-gated.
- FFI loads only a caller-selected trusted library; no implicit library search or execution.
- Deterministic kernels expose algorithm/version identifiers and reference vectors.
- Compatibility changes require a new ABI/schema version or a documented compatibility adapter.

## 7. Bootstrap and migration policy

The current repository contains a C11 native core/ABI and Python-based support tools/tests. These are bootstrap sources and compatibility references only.

- No new permanent product subsystem or canonical test runner may be added in a third language.
- Do not remove current bootstrap files until their Reaper/Pytyliki replacement builds and passes positive, negative, boundary, fuzz and differential tests.
- A C11 source file may be changed only when it is required to keep the existing bootstrap operational or to establish the migration bridge; the PR must name its Pytyliki replacement and retirement condition.
- Do not claim that C11 syntax, a parser marker, a C backend, a fake MMIO backend or a profile catalogue is a complete Pytyliki compiler or physical hardware implementation.
- Preserve existing public ABI v1 until a reviewed versioned successor and compatibility period exist.

## 8. Required verification

- golden token/AST/typed-IR vectors, including malformed and deeply nested sources;
- verifier rejection tests for bad types, units, source spans, effects and memory regions;
- deterministic compiler output and reproducible target artifacts;
- ABI layout, alignment, version/size, caller-owned buffer and error-mapping tests;
- overflow, bounds, invalid alignment, stale-handle and capability-denial tests;
- deterministic numeric/DSP reference vectors, partitioned-versus-whole-buffer equivalence and adversarial input tests;
- target-specific hardware-in-the-loop tests before any physical-support claim;
- clean-checkout Reaper/Pytyliki build and test path with no third-language runtime dependency after migration.

## 9. Completion gates

### P0 — language and ABI foundation

- [ ] Normative Pytyliki grammar and source/diagnostic model.
- [ ] Canonical typed IR and independent verifier.
- [ ] Compiler/backend and versioned DABI64-compatible ABI.
- [ ] Reproducible host build and deterministic artifact tests.
- [ ] Explicit memory/effect/capability model.
- [ ] Reaper request/response and compatibility fixtures.

### P1 — native domains

- [ ] Qualified processor and target-description model.
- [ ] Safe transport abstraction with at least one real target and full read-back verification.
- [ ] Native memory/MMIO/DMA/IRQ backend qualified per target.
- [ ] Shared deterministic DSP kernels with true-peak and format tests.
- [ ] Native test and build tooling no longer depends on third-language runners.

## 10. Dependency order

This contract is MIG-03 and depends on the ecosystem charter MIG-01.

- MIG-16: language frontend and stable source/AST contract;
- MIG-17: typed hardware IR, dimensions, regions, effects and provenance;
- MIG-18: compiler/backend, object format, DABI64 and reproducible builds;
- MIG-19: MMIO, DMA, IRQ, topology and target primitives;
- MIG-20: deterministic numeric, DSP and compute libraries;
- MIG-21: native tooling migration and retirement of legacy helpers.

DAK, OPlague and VentuSample must consume versioned, tested interfaces rather than copying native implementations.

## 11. Non-goals

This contract does not claim an already completed Pytyliki compiler, a production MCU programmer, support for all processors, a production driver installer, real-time DSP guarantees or a complete OS backend. Those are separate capabilities and require target-specific evidence.
