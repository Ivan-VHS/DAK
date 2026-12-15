# NEXT-10 — DAK 128-Level Logical Address Fabric

Task: `dak-128-level-address-fabric-v1`  
Repository: `Ivan-VHS/DAK`  
Branch: `feature/dak-128-level-address-fabric`

## Known, inferred and unknown

**Known:** the repository contains a four-level x86-64 page-table helper and a separate early-kernel PML4/PDPT/PD/PT walk. The generic helper hard-codes four levels, and the kernel path extracts four 9-bit indices. The target repository also has a C11 native-contract build and Reaper language source contracts.

**Verified external constraint:** x86-64 long mode defines four-level paging for 48-bit linear addresses and optional five-level paging for 57-bit linear addresses (LA57). There is no 128-level x86 hardware page walk. The software logical hierarchy must therefore remain a descriptor resolved by DAK, not a raw native pointer or CPU page-table depth.

**Inferred:** a sparse 128-edge radix-512 tree gives the requested software depth without allocating 512 entries at every level. A caller-supplied node quota and transactional suffix publication are required to keep memory consumption bounded and failures reversible.

**Unknown:** the final per-architecture mapping-window policy, the target machine's enabled LA57 state, and runtime performance under real process workloads. The current boot memory path has not yet adopted the new logical descriptor.

## Ten-step forecast

| # | Stage | Why / dependency | Gate and evidence | Status |
|---:|---|---|---|---|
| 1 | Inventory current VM paths and ownership | Establish where the four-level assumption lives before changing contracts. | `foundation/page_table.*`, `kernel/src/memory.c`, CMake and architecture docs inspected. | Complete |
| 2 | Verify processor page-walk limits | Avoid claiming unsupported hardware behavior. | x86-64 four-level/48-bit and optional LA57 five-level/57-bit boundary recorded. | Complete |
| 3 | Define the 128-level logical key | Separate logical addressing from CPU pointer width. | 128 × 9-bit components plus 12-bit page offset; 1,164-bit logical key documented. | Complete |
| 4 | Implement sparse address tree | Provide real resolution, not a constant or documentation-only change. | C11 root/child tree with map, translate, protect, unmap, pruning and metadata quota. | Complete |
| 5 | Add adversarial regression tests | Validate full depth, sharing, offset math and rollback. | Host tests pass for all listed edge cases. | Complete |
| 6 | Wire the contract into the native build | Make the new module discoverable to downstream DAK targets. | CMake library, umbrella link and CTest target added; sanitizer-enabled minimal CMake fixture configures, builds and passes CTest 1/1. | Complete (fixture) |
| 7 | Run strict and sanitizer verification | Catch undefined behavior, leaks and conversion warnings. | C11 warnings-as-errors plus ASan/UBSan and leak check pass. | Complete locally |
| 8 | Publish Reaper contract and architecture note | Keep policy, implementation and CPU boundary consistent. | `.rpr`, architecture section, v1 spec and task manifest agree on 128/9/512/4096; Reaper parser validation is still unavailable. | Complete (source/docs) |
| 9 | Add native hardware mapping adapters | Resolve logical frame into processor-visible mappings without abusing raw pointers. | Separate adapter contract for x86-64 four/five-level and other supported ISAs; requires target ISA survey. | Forecast |
| 10 | Stress, fuzz and qualify runtime integration | Measure lookup, allocation and invalidation costs before claiming production readiness. | Randomized path tests, resource-pressure tests, QEMU boot tests and hardware measurements. | Forecast |

## Current execution boundary

Stages 1–8 are complete for the host-testable contract and repository artifacts. Stage 6 is validated by a minimal sanitizer-enabled CMake fixture, not by a full repository build. Stage 8 source and documentation are present; the Reaper parser itself was not run. Stages 9–10 are not part of this change: no claim is made that the boot kernel now uses 1,164-bit logical paths or that any CPU performs 128 hardware page-table walks.

The forecast is rolling. Re-evaluate remaining stages after CMake/CTest and repository CI evidence arrives; do not promote forecast items to completed without that evidence.
