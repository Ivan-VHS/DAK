# Pytyliki Architectural Restructuring Program v1

**Status:** initial leaf-library extraction staged in PR; broader decomposition remains staged (CI pending).  
**Review basis:** C11 source tree, CMake layout, ABI and architecture documentation inspected on 2026-12-02

## Mission

Turn the broad native source collection into a set of cohesive C11 components with explicit ownership, bounded interfaces and independently testable build targets—without changing the public ABI or hardware-safety model.

## Non-negotiable invariants

- Pytyliki remains the native C11 systems/workstation layer; Reaper owns higher-level language policy and orchestration.
- Keep processor/device/source inspection read-only by default. No implicit MMIO, DMA, IRQ, firmware, driver or device writes.
- Preserve C ABI version, struct size/alignment, caller-owned buffers, ownership, numeric precision, ordering and error semantics.
- Keep low-level code freestanding or allocation-bounded where the owning contract requires it. Do not introduce hidden global state or unbounded work.
- Do not add new third-language product/runtime dependencies. Existing compatibility tools/tests retire only after native parity.
- GUI and CLI are clients of the core, never dependencies of native mechanisms.

## Observed structural baseline

The CMake project has a large flat `src/` directory with many paired C11 modules and headers. Existing seams include `interop`, `diagnostics_abi`, `low_level_contract`, `processor`, `memory`, `trace`, `pfl_dependency`, audio modules, CLI entry points and `win_gui`. Contracts, integrations, schemas, tests and documentation already exist as separate repository areas.

## Native source decomposition — staged in PR

The current CMake graph has eight independent STATIC leaf libraries outside the six responsibility OBJECT groups:

- `pytyliki_division` — checked Euclidean division.
- `pytyliki_locale_tag` — locale-tag validation and casing.
- `pytyliki_qcs` — bounded QCS parser and AST construction.
- `pytyliki_atomic_quantum` — bounded state-vector numerical engine.
- `pytyliki_trace` — measurement records and cadence analysis.
- `pytyliki_budget` — deterministic budget planning.
- `pytyliki_self_product` — bounded matrix self-composition.
- `pytyliki_architecture_atlas` — read-only architecture profiles.

The aggregate `pytyliki_core` links all eight static leaves via explicit PUBLIC dependencies. Their focused tests now link directly to the owning static libraries. TRACE and atomic-quantum declare their UNIX math dependencies at the leaf boundary. The public architecture-atlas header is included in the installed interface.

The remainder of the C11 code compiles through six OBJECT responsibility groups: foundations, processor, compute, measurement, flow/runtime and evolution. These groups are independent compilation units but are not yet claimed to be standalone static archives; cross-group symbols and ownership must be mapped before further conversion. `pytyliki_audio_dsp` and `pytyliki_ffi` remain separate libraries.

The broad workstation architecture still has substantial work: platform probes, metric/accelerator dependencies, PFL/workframe planning, storage transactions, native framework integration and Win32 presentation require narrower versioned interfaces. This increment is a real static-leaf extraction plus object-level decomposition, not a claim that all sources have become independent libraries.

## Target component families

| Component family | Candidate ownership | Dependency rule |
|---|---|---|
| Core and safety | core, checked arithmetic, budget, memory, resilience | dependency-free base; no UI or platform polling |
| Platform/native probes | processor, CPU suite, clock, low-level and embedded contracts | platform adapter -> core contract |
| Measurement and analysis | trace, benchmark statistics/regression, metric geometry/registry, snapshot store | consume normalized observations; never own device access |
| Dependency/workflow | PFL graph, flow contracts, pipeline, transactions, workframe | pure planning over validated inputs |
| Audio/DSP | audio DSP and genre-envelope analysis | bounded offline/native kernels; no desktop dependency |
| Interoperability | C ABI, diagnostics ABI, Reaper frontend and federation adapters | explicit versioned boundary; caller-selected trusted library |
| Presentation | CLI and Win32 GUI, themes and UX policy | depends inward on public core APIs only |

The table describes intended ownership; each file must be assigned by inspecting its callers and CMake target before any physical move.

## Reconstruction sequence

1. Inventory every `src/` translation unit, public header, CMake target, exported symbol, direct include and test.
2. Capture clean CMake/CTest, ABI-layout, static-analysis and platform-build baselines.
3. Separate public headers from private implementation headers; document ownership, allocation, threading, error and numeric contracts.
4. Form small libraries by responsibility, with explicit dependency edges and no circular target links.
5. Move platform discovery behind narrow provider interfaces; make pure analysis consume caller-supplied snapshots.
6. Keep CLI/Win32 GUI, integrations and optional FFI as outer adapters.
7. Consolidate compatibility tests only after matching native C11 behavior and recorded fixtures.
8. Update architecture maps, CMake target graph and public documentation from the verified component layout.

## Priority seams

- Core safety primitives versus platform-specific probes.
- Hardware observation versus metric/graph derivation.
- Caller-owned ABI buffers versus internal data structures.
- PFL pure graph evaluation versus data collection.
- Audio kernels versus CLI/GUI and offline reporting.
- CLI and Win32 presentation versus native C11 library targets.

## Acceptance gates

- Acyclic CMake target graph with documented public/private include boundaries.
- ABI tests prove version, size, alignment, ownership and stable error behavior.
- Core and pure-analysis tests run without hardware access.
- Platform-specific tests are explicitly gated and never fabricate physical-device evidence.
- C11 compiler warnings, CTest, sanitizer/static-analysis and supported platform checks pass.
- No UI dependency is linked into the core/native libraries.

## Explicitly out of scope

No wholesale source-file move, ABI reset, forced abstraction layer, UI rewrite, unrestricted hardware access or migration of compatibility tooling without parity evidence.
