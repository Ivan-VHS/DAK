# VHS Ecosystem 2035 — Pytyliki Project Profile

**Profile:** `vhs-ecosystem.pytyliki.v1`  
**Revision:** 2026-12-01  
**Status:** repository-specific architecture profile; not a completion certificate  
**Owner:** Pytyliki  
**Canonical project:** [Ivan-VHS/Pytyliki](https://github.com/Ivan-VHS/Pytyliki)

## 1. Mission and ownership

Pytyliki is the ecosystem's **native processor, measurement and low-level systems workstation**. Its strongest contribution is evidence grounded in C11 code: hardware discovery, bounded benchmarks, memory and numerical primitives, diagnostics, target contracts and explicitly versioned native interoperability.

Pytyliki is not a second implementation of the Reaper language and is not an operating system. It provides bounded native capabilities that Reaper and other peers can call through explicit contracts.

- **Pytyliki owns:** C11 processor and memory primitives, hardware observation, measurement provenance, benchmark statistics, numerical/geometry kernels, low-level target descriptors, diagnostics ABI and the delivered offline audio-analysis slice.
- **Reaper owns:** source-language grammar and semantics, canonical typed IR, policy, orchestration and language-level mathematical contracts.
- **Platform owners:** retain driver installation, firmware, kernel privilege, device lifecycle and production hardware qualification.

The shared VHS common core should be implemented as **compatible envelopes and stable contracts**, not copied as a large service framework into a C11 workstation. A common feature is included only when it improves native diagnostics, reproducibility, interoperability or safety.

## 2. Ten ecosystem domains mapped to Pytyliki

| VHS domain | Pytyliki role | Current evidence / boundary |
|---|---|---|
| 1. Common Core | **Native contract producer** for diagnostics, ABI identity, bounded reports and provenance | C11/CMake targets, `pytyliki.c-abi.v1`, diagnostics records, report envelopes and trace records exist. A universal config service, remote logger, package manager, updater or signature authority is not claimed. |
| 2. AI Core | **Bounded native inference/research provider only where implemented** | Model descriptors and research contracts must state implementation maturity, resource limits and uncertainty. Pytyliki does not require hosted inference or autonomous repository mutation. |
| 3. DSP Framework | **Native offline analysis provider** | `pytyliki_audio_analyze_v1` measures bounded mono/stereo float buffers. It is not a real-time effects rack, synthesizer, source-separation engine, LUFS/EBU R128 meter or PCM16/WAV mastering pipeline. |
| 4. Driver Platform | **Primary observation and evidence provider** | Read-only processor/ISA discovery, memory/target descriptions and bounded diagnostics fit the project. Physical driver installation, firmware updates and uncontrolled register writes remain outside the shipped product boundary. |
| 5. Embedded Studio | **Reference target and validation provider** | MCU profiles, memory accounting, simulated MMIO masks and target contracts are useful. The reference workbench is not a physical debugger, flash programmer, cycle-accurate simulator or power meter. |
| 6. VHS Language | **Native systems substrate, not language authority** | C11 public APIs and bounded syntax inspection support native work. Reaper remains the canonical owner of general source grammar, application semantics and typed IR. |
| 7. VHS OS | **User-space platform observer** | Pytyliki may inspect OS-reported topology, memory and events. It does not own kernel scheduling, virtual memory, driver isolation or privilege enforcement. |
| 8. Mathematics Engine | **Native numerical and measurement provider** | Metric geometry, vector operations, benchmark statistics and delivered mathematical kernels are native capabilities. A model catalogue or a finite numerical result is not a proof of an open mathematical conjecture. |
| 9. Repository Intelligence | **Evidence and validation participant** | CMake, CTest, CI, schemas, contract validators and quality evidence establish reproducible delivery. Automated findings remain review input, not self-authorizing changes. |
| 10. Meta Platform | **Peer capability provider** | Pytyliki publishes versioned C ABI and evidence for consumers such as Reaper. It does not become a central runtime, global data bus, identity provider or remote telemetry collector. |

## 3. Common Core: Pytyliki-specific interpretation

| Concern | Pytyliki implementation rule | Maturity boundary |
|---|---|---|
| Configuration | Keep target profiles, benchmark parameters and toolchain selection explicit. Validate all sizes, enums, ranges and defaults before use. | No universal inherited VHS Config runtime is established. |
| Logging and diagnostics | Prefer stable error codes, caller-owned diagnostic records, bounded text and explicit source offsets. | A structured local diagnostic ABI is not a distributed logging service. |
| Metadata | Include ABI version, target identity, build context and source provenance in exported reports where applicable. | A report fingerprint is not a signed build attestation. |
| Cryptography | Use cryptographic digests for provenance only where the producer and verification semantics are specified. | CRC/checksum fields are not signatures; this profile does not introduce a new crypto provider. |
| Plugins | Keep any plugin catalogue declarative and validate IDs, versions, capabilities and resource limits before dispatch. | A catalogue or descriptor does not prove dynamic loading, process isolation or hot reload. |
| Packages | Keep native libraries and toolchains caller-selected and explicitly versioned. | No ecosystem-wide package resolver or atomic updater is claimed. |
| Telemetry | Record local measurements with units, context, sample count, uncertainty and source digest. | No remote telemetry by default; no raw personal or sensitive device identifiers in trace labels. |
| Updates | Validate ABI and artifact identity before consumers adopt a new library. | The project does not install drivers or update firmware. |
| Documentation | Tie every claimed API to a header, implementation, test and build target; label simulated and reference-only behavior. | Documentation does not replace hardware qualification. |

## 4. Native C11 and evidence invariants

1. Public ABI records use fixed-width fields, explicit versioning and documented alignment. Consumers must check ABI versions and structure sizes before using extensions.
2. Inputs and outputs are caller-owned unless an API explicitly documents otherwise. A call must not retain pointers after return, free caller memory or silently allocate across an ABI boundary.
3. Every buffer length, multiplication, offset, address range, sample count and table capacity is checked before dereference or mutation.
4. Invalid input fails deterministically. Where documented, output records remain unchanged on failure.
5. Unknown hardware facts remain unknown. Do not infer an ISA feature from a CPU name, a physical sensor from an absent reading, or a CPU identity from an event that does not contain one.
6. Hardware discovery and evidence collection are read-only by default. A reference MMIO backend or simulated register mask is not physical device access.
7. Benchmarks remain workload- and machine-specific. Preserve compiler, flags, target, OS, warm-up, sample count, timing window and uncertainty before comparing results.
8. Numerical APIs reject or explicitly classify NaN, infinity, overflow, invalid dimensions and unsupported ranges.
9. Real-time DSP, if introduced, needs separate allocation, deadline, latency and thread-safety contracts. The offline analysis API must not be relabelled as a real-time engine.
10. Native FFI is opt-in and requires an explicitly trusted ABI-compatible library. ABI availability does not grant hardware permissions.

## 5. Reaper ↔ Pytyliki boundary

| Interface family | Pytyliki responsibility | Reaper responsibility |
|---|---|---|
| `pytyliki.c-abi.v1` | Publish stable C11 entry points, fixed-width records, version checks and caller-owned buffer semantics. | Load only an explicitly trusted library path and validate all returned status and bounds. |
| Platform evidence | Produce read-only observations with provenance, source digest, quality and explicit unknown values. | Validate schema and chain semantics; never invent missing hardware attribution. |
| Processor / memory evidence | Publish target, ISA, topology and benchmark data with measurement context. | Apply deterministic language-level policies and present conclusions as bounded evidence, not certification. |
| Offline audio analysis | Provide finite, bounded, read-only sample analysis through the companion library. | Own higher-level graph, routing and product workflow semantics; do not assume real-time guarantees. |
| GodRa / GDX exchange | Validate the agreed source corpus and map supported numeric/model constructs to Pytyliki domain APIs. | Own canonical source-language semantics and Reaper IR mapping. |
| Mathematical kernels | Implement native kernels only with defined units, bounds, errors and reference fixtures. | Own canonical typed contracts, domain preconditions and bounded call-plan semantics. |

A shared source format does not mean shared AST layout or shared runtime. A versioned JSON envelope does not imply a live message bus. A native library must remain optional to consumers that do not need it.

## 6. DSP scope: what the current slice actually provides

The current `pytyliki_audio_analyze_v1` contract accepts an interleaved mono/stereo `float` view, within declared sample-rate and frame bounds. It reports peak, RMS, crest factor, channel DC/RMS, Mid/Side RMS, stereo correlation and descriptive low/mid/high band RMS estimates.

It is synchronous, read-only, allocation-free and does not retain the input pointer. The caller is responsible for providing the actual readable allocation behind the view.

The current contract does **not** provide:

- PCM16/WAV file decoding or encoding;
- integrated, momentary or short-term LUFS / EBU R128;
- true-peak estimation or loudness normalization;
- phase-linear crossover reconstruction;
- EQ, compression, limiting, saturation, reverb or other effect processing;
- synthesis, granular rendering or physical modelling;
- ML source separation, preset generation or automatic mastering;
- a real-time callback engine or a latency guarantee.

Those are separate features with separate APIs, test vectors and measured guarantees. Do not add them to the implemented capability list until the corresponding code and conformance evidence exist.

## 7. Embedded and hardware safety

- Processor inventory and host diagnostics consume OS-reported facts; they do not configure BIOS/UEFI, clocks, voltage, firmware, microcode or drivers.
- The embedded workbench describes targets and validates memory maps. Simulated MMIO is an analysis model, not permission to touch physical registers.
- Any future physical backend must be opt-in, board-specific and capability-gated. It requires a declared address map, access width, register semantics, ordering/fence rules, interrupt ownership, DMA lifecycle and a recovery strategy.
- DMA buffers need explicit direction, ownership, lifetime, alignment and addressability checks. A valid span does not prove that a device accepted the transfer.
- Stress tests must be bounded, cancellable and clearly distinguished from passive diagnostics. Never run destructive tests automatically.

## 8. Delivery order

1. **Evidence correctness:** reconcile capability inventories with the actual source tree and distinguish implemented, partial, planned and simulated behavior.
2. **ABI hardening:** fixed-width layouts, version/size checks, caller ownership, negative fixtures and cross-platform C11 builds.
3. **Measurement quality:** provenance, uncertainty, comparable windows, repeatability and workload context.
4. **Hardware boundaries:** read-only providers first; keep simulated target backends separate from qualified physical backends.
5. **DSP progression:** complete offline analysis fixtures before adding file decoding, loudness, effect processing or real-time execution.
6. **Peer qualification:** run reciprocal Reaper/Pytyliki fixtures for ABI, evidence envelopes, source-exchange formats and numerical edge cases.
7. **Repository automation:** keep CMake/CTest, CI, schemas, README claims and project-contract entries synchronized.

## 9. VHS Gatekeeper for Pytyliki changes

For every proposal, record its concrete effect on delivery speed, maintainability, modularity, reproducibility, security, measurement/output quality, technical debt, documentation, automation and ecosystem coherence.

Accept a change when it improves at least one measurable engineering outcome, preserves the read-only and bounded default, and supplies evidence appropriate to its risk. Hardware writes, unbounded workloads, silent telemetry and hidden dependencies are hard-boundary violations even when a feature appears convenient.

Reject duplicate registries, vague AI placeholders, unsupported benchmark claims and DSP names that exceed the delivered implementation.

## 10. Explicit non-goals

This profile does not turn Pytyliki into an OS kernel, general-purpose programming language, driver store, firmware flasher, cloud telemetry agent, package manager, universal AI platform or full real-time audio workstation. It defines Pytyliki's contribution to VHS ECOSYSTEM 2035 and the gates required before expanding that contribution.

**Completion rule:** update `project-contract.json`, the relevant C11 headers/sources, tests, CMake targets and documentation together. Architecture prose cannot upgrade implementation maturity by declaration.
