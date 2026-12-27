# Pytyliki source decomposition v1

**Status:** six-group native C11 core compilation split implemented; bounded memory extracted as a standalone static leaf; public core and ABI contracts preserved.  
**Scope:** foundations, processor, compute, measurement, flow/runtime and evolution modules.

## 1. Native build modules

The broad `pytyliki_core` source list is now compiled through six independent CMake OBJECT targets:

| Object target | Owned responsibility |
|---|---|
| `pytyliki_foundation_objects` | embedded kernel boundary, low-level contracts, native frameworks, core buffers and embedded support |
| `pytyliki_processor_objects` | processor, processor catalog, CPU suite and hardware rules |
| `pytyliki_compute_objects` | compute operations, metric geometry/registry, accelerator systems, QCS, atomic quantum and three-medium kernels |
| `pytyliki_measurement_objects` | benchmark statistics/regression, TRACE records and budget measurements |
| `pytyliki_flow_runtime_objects` | flow contracts, PFL dependency graph, pipeline/policy, transactions, snapshot store, system arrays and workframes |
| `pytyliki_evolution_objects` | improvement/evolution, APSIA, syntax, Berry, MTTE, Ironclad, Forge66, Trimatrix, architecture atlas, self-product and linguistic systems |

`pytyliki_memory` is a standalone C11 static leaf owning typed views, checked slices, arenas, checkpoints and fixed-block pools; its focused test and example link directly to it. `pytyliki_core` publicly links this leaf and remains the compatibility aggregate. Existing independently linkable `pytyliki_division`, `pytyliki_locale_tag`, `pytyliki_audio_dsp` and `pytyliki_ffi` targets remain intact. The FFI continues to depend on the aggregate core; offline audio DSP remains outside the general-purpose core and FFI.

## 2. Why OBJECT targets first

This separates compilation ownership and provides a direct path to module-local tests without guessing cross-module symbol dependencies. It deliberately preserves the existing archive/link surface. A later conversion to separate static libraries requires an include/symbol graph, direct dependent tests and a verified acyclic link graph.

## 3. Dependency direction

```text
leaf contracts: division / locale / memory
          |
          v
processor + compute + measurement + flow/runtime + evolution
          |
          v
pytyliki_core compatibility aggregate
          |
          v
CLI / Win32 GUI / versioned FFI

pytyliki_memory     (independent C11 memory contract)

pytyliki_audio_dsp  (independent offline analysis library)
```

The diagram shows build ownership, not an assertion that all runtime calls flow through every listed layer. Hardware discovery and source inspection remain read-only. Reaper requests native work through explicit versioned contracts.

## 4. Acceptance gates

The memory leaf is independently compiled and its focused regression executable/example link directly to it. Each further static-library extraction must pass standalone compilation, direct unit tests, full workstation CTest, FFI/ABI tests, sanitizer builds and clean-checkout builds. Preserve C11 ABI layout, numeric precision, ordering, bounded memory behavior and caller-owned-buffer rules. Do not add Python product logic or a second runtime.

**This increment preserves the public core and ABI. It does not claim that all object groups are already independently linkable or that the Python compatibility/support tools have been retired.**
