# Pytyliki 43-Framework Architecture

**Status:** integration catalogue proposed for review  
**Registry cap:** 43 entries, inclusive  
**Native owner:** Pytyliki C11 core

## Purpose

Pytyliki is being organised as one low-level processor-systems workstation with a bounded set of composable frameworks. The catalogue groups existing C11 modules, open implementation proposals and peer-repository capabilities without pretending that every item is already shipped.

A framework is a stable capability boundary with an identifier, ownership, evidence, maturity and explicit dependencies. It is not automatically a separate executable, language, process or permission domain.

The C11 registry in `src/framework_catalog.c` is the machine-readable source of truth for this catalogue. It uses static descriptors, performs no allocation, and writes JSON only to a caller-supplied `FILE *`. The CLI is:

```sh
./build/pytyliki-frameworks
./build/pytyliki-frameworks --show science.atomic-quantum-simulator
./build/pytyliki-frameworks --json
```

## Maturity vocabulary

| Status | Meaning |
|---|---|
| `implemented` | The capability has corresponding code and tests on Pytyliki main. |
| `partial` | A bounded slice exists; its broader hardware, runtime or native-validation claim is not complete. |
| `in-review` | A matching Pytyliki pull request exists; it is not merged or assumed to pass. |
| `peer` | The capability belongs to another ecosystem repository and is consumed through a versioned boundary. |
| `planned` | No implementation is claimed yet. |

Evidence paths and PR numbers are traceability references, not independent proof that an item is complete.

## Framework catalogue

| # | Stable ID | Framework | Status | Owner / evidence |
|---:|---|---|---|---|
| 01 | `processor.inventory` | Processor Inventory | implemented | `src/processor.c` |
| 02 | `processor.topology-placement` | Topology and Placement | in-review | Pytyliki PR #314, #307 |
| 03 | `processor.isa-vector-state` | ISA and Vector State | implemented | `src/processor.c` |
| 04 | `benchmark.bounded-workloads` | Bounded Workloads | implemented | `src/cpu_suite.c` |
| 05 | `benchmark.statistics` | Benchmark Statistics | implemented | `src/benchmark_stats.c` |
| 06 | `memory.views-arenas-pools` | Memory Views, Arenas and Pools | implemented | `src/memory.c` |
| 07 | `memory.cache-numa-model` | Cache and NUMA Cost Model | planned | measured target-cost model |
| 08 | `platform.thermal-energy-evidence` | Thermal and Energy Evidence | planned | qualified read-only adapters |
| 09 | `metrics.vector-geometry` | Vector and Geometry Metrics | implemented | `src/metric_geometry.c` |
| 10 | `metrics.matrix-compute` | Matrix and Compute Kernels | implemented | `src/compute_ops.c` |
| 11 | `metrics.tensor-dimensional-ir` | Tensor and Dimensional IR | in-review | Pytyliki PR #306 |
| 12 | `runtime.snapshot-store` | Snapshot Store | implemented | `src/snapshot_store.c` |
| 13 | `runtime.trace-provenance` | Trace and Provenance | implemented | `src/trace.c` |
| 14 | `diagnostics.versioned-c-abi` | Versioned Diagnostics ABI | implemented | `src/diagnostics_abi.c` |
| 15 | `diagnostics.qcs-source-inspection` | QCS Source Inspection | implemented | `src/qcs.c` |
| 16 | `language.system-array-frontend` | System-Array Frontend | implemented | `src/system_array.c` |
| 17 | `language.gorn-heterogeneous-mathematics` | GORN Heterogeneous Mathematics | in-review | Pytyliki PR #322 |
| 18 | `mathematics.research-workbench` | Mathematical Research Workbench | in-review | Pytyliki PR #311 |
| 19 | `language.rfs-rhythm-field` | Rhythm-Field Syntax | in-review | Pytyliki PR #292 |
| 20 | `language.nijra-operator-notation` | Nijra Operator Notation | in-review | Pytyliki PR #321 |
| 21 | `language.iron-syntax-frontend` | IRON Syntax Frontend | in-review | Pytyliki PR #300 |
| 22 | `language.processor-hardware-dsl` | Processor Hardware DSL | in-review | Pytyliki PR #299, #304 |
| 23 | `hardware.processor-fabric-ppf` | Processor Fabric and PPF | in-review | Pytyliki PR #315, #307 |
| 24 | `hardware.resource-topology-api` | Hardware Resource Topology API | in-review | Pytyliki PR #314 |
| 25 | `hardware.low-level-device-contracts` | Low-Level Device Contracts | partial | `src/low_level_contract.c` |
| 26 | `embedded.silicon-runtime` | Embedded Silicon Runtime | in-review | Pytyliki PR #287 |
| 27 | `science.atomic-quantum-simulator` | Atomic and Quantum State Simulator | implemented | `src/atomic_quantum.c` |
| 28 | `hardware.atomic-memory-order` | Atomic Memory Ordering | peer | DAK `duckos/kernel/atomic.rpr` |
| 29 | `neural.system-profile-suite` | Neural Systems Profile Suite | in-review | Pytyliki PR #295 |
| 30 | `robotics.motion-control` | Robotics and Motion Control | in-review | Pytyliki PR #279 |
| 31 | `runtime.realtime-irq-context` | Real-Time and IRQ Context | planned | deterministic target contracts |
| 32 | `hardware.device-evidence-adapter` | Device Evidence Adapter | peer | OPlague read-only evidence boundary |
| 33 | `kernel.platform-abi-bridge` | Kernel Platform ABI Bridge | peer | DAK and Reaper contracts |
| 34 | `audio.dsp-native-engine` | Native Audio and DSP Engine | peer | VentuSample owns the DSP engine |
| 35 | `audio.transactional-chain-bridge` | Transactional DSP Chain Bridge | peer | VentuSample chain contract |
| 36 | `resources.budget-planner` | Resource Budget Planner | implemented | `src/budget.c` |
| 37 | `embedded.device-models` | Embedded Device Models | partial | `src/embedded.c`, `src/embedded_kernel.c` |
| 38 | `security.capability-admission` | Capability Admission and Isolation | planned | explicit grants and isolation |
| 39 | `runtime.resilience-recovery` | Resilience and Fault Recovery | partial | `src/resilience.c` |
| 40 | `runtime.transactional-execution` | Transactional Execution | implemented | `src/runtime_transaction.c` |
| 41 | `governance.native-contract-validation` | Native Contract Validation | partial | project contract and current CI |
| 42 | `federation.versioned-peer-interop` | Versioned Peer Interoperability | partial | federation contract and C ABI |
| 43 | `catalog.framework-capability-graph` | Framework Catalog and Capability Graph | in-review | `src/framework_catalog.c` |

## Cross-repository ownership

The suite is deliberately federated rather than copied into one giant codebase:

- **Reaper** owns the systems-language compiler, typed language IR, native runtime and language frontends. Pytyliki consumes only versioned, validated interfaces.
- **VentuSample** owns audio/DSP execution and transactional DSP chains. Pytyliki contributes measurement and syntax evidence; it does not duplicate the audio engine.
- **OPlague** owns device inspection, security-facing UI and read-only device evidence consumers. Pytyliki does not load arbitrary drivers.
- **DAK** owns the operating-system kernel, scheduler, memory management, atomics and platform ABI consumers.
- **Kaskad** owns mathematical theories and scientific claim status. Pytyliki may validate bounded evidence but cannot promote a conjecture or certify mathematical truth.

Peer capabilities remain peer-owned. No source tree is copied merely to make the catalogue look complete.

## Implementation order

1. **Stabilise foundations:** keep the current processor, memory, numerical, trace, snapshot, diagnostics and embedded contracts green.
2. **Qualify active PRs:** reconcile GORN, Nijra, IRON, RFS, hardware DSL, PPF and research workbench branches one at a time. Resolve CI failures before changing maturity.
3. **Build hardware semantics:** complete typed resource topology, target descriptors, explicit MMIO backends, DMA rules, interrupt contexts, atomics and deterministic replay. Keep host tests on fake backends.
4. **Add peer adapters:** pin exact ABI versions and commits for Reaper, OPlague, VentuSample, DAK and Kaskad; preserve each repository's implementation ownership.
5. **Prove operational quality:** require C11 build/test parity, boundary and negative tests, resource budgets, provenance, sanitizer coverage and release evidence.

Each implementation wave must be a focused, independently reviewable PR. The catalogue cap remains 43: a new framework must merge with an existing boundary or replace a retired entry rather than silently growing the registry.


## Native workstation visual enhancements

The visual layer is a cross-cutting part of the workstation, not a forty-fourth framework. Its job is to make dense processor and systems evidence understandable without turning the application into a decorative dashboard.

- **Processor Atlas:** a readable topology view for logical processors, cache groups, ISA support and verified vector state. It is observational; it does not set affinity or scheduling policy.
- **Benchmark Observatory:** compare runs side by side, show distributions and percentiles, and keep machine profile, workload bounds and run provenance visible beside every chart.
- **Memory and Resource Lens:** show arena high-water marks, pool occupancy, allocation budgets and declared memory regions. Keep raw addresses hidden by default.
- **Syntax Studio:** present dialect-aware source highlighting, exact diagnostic spans, source maps and a separate canonical-IR view. Inspection never executes the selected source.
- **Hardware Lab:** distinguish simulated targets, fake backends and qualified physical adapters visually. A simulation must never look like a live hardware connection.
- **Polished native ergonomics:** DPI-aware layouts, keyboard-first navigation, clear empty/error/loading states, accessible contrast, scalable typography, reduced-motion support and a consistent token system. Keep assets local and avoid cloud fonts or remote UI dependencies.

The first visual pass should improve information hierarchy and navigation before adding animation. Motion is reserved for explaining state transitions; it must not obscure measurements or reduce responsiveness. Each surface needs screenshot/regression evidence at compact, standard and wide window sizes.

## Low-level and experimental boundaries

"Low-level" means explicit types, memory layout, lifetimes, ownership, atomic ordering, target capabilities, MMIO/DMA contracts, interrupt context, calling conventions and bounded execution. It does not mean removing safety checks or pretending that unspecified hardware has universal semantics.

The current atomic/quantum module is a **software state-vector simulator** with a ten-qubit implementation bound. It does not program or manipulate physical atoms. Future laboratory controllers require a named device, validated transport, calibration model, timing guarantees, interlocks and an independently tested hardware backend. Until then, such work remains simulation or read-only evidence.

The language may support many specialised notations and hardware models, but every operation must declare its effects and target assumptions. No hidden network access, automatic driver/firmware installation, firmware writes or implicit device access is introduced by this framework catalogue.
