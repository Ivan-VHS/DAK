# NEXT-10 — DAK 128-Level Logical Address Fabric and Runtime VM

Task: `dak-128-level-address-fabric-v1`  
Repository: `Ivan-VHS/DAK`  
Branch: `feature/dak-128-level-address-fabric`

## Known, inferred and unknown

**Known:** the active Limine Stage 1 entry path clones the loader's four-level PML4 hierarchy through `kernel/arch/x86_64/paging.c` and `foundation/page_table.c`; it did not link `kernel/src/memory.c` as its live VM manager. The architecture uses 48-bit canonical x86-64 addresses and explicitly rejects CR4.LA57 in the current takeover. The C11 frame allocator and page-table helper are freestanding.

**Verified design constraint:** four-level and optional five-level x86 hardware translation remain hardware mechanisms. The 128-level namespace is a software key; it resolves to a real 64-bit linear mapping backed by a process PML4 root and physical frame.

**Known current limit:** the boot Stage 1 has no active scheduler/CPL3 launch. The new boot smoke test exercises two independent roots and CR3 switches on the bootstrap CPU, but does not claim scheduled user processes or SMP.

## Ten-step rolling horizon

| # | Stage | Dependency / reason | Acceptance evidence | Status |
|---:|---|---|---|---|
| 1 | Identify the live VM and boot path | Avoid changing the unused multiboot memory path. | Limine entry, page-table takeover, frame allocator and CMake/build-ISO source graph inspected. | Complete |
| 2 | Compress logical metadata | Prevent 128 metadata nodes per mapping. | Path-compressed radix tree; one leaf for one mapping, branch only at diverging components. | Implemented locally; branch upload pending |
| 3 | Add safe shared-kernel root cloning | Keep kernel mappings shared without sharing user data. | Private PML4 roots; supervisor branches borrowed and kernel-owned; kernel template with user roots rejected. | Implemented in source blobs; CI pending |
| 4 | Implement per-process address-space manager | Connect logical key, physical frame and hardware VA. | Bounded 64-TiB user window, zeroed frame allocation, PTE installation, lookup/PTE cross-check, W^X and rollback. | Implemented in source blobs; CI pending |
| 5 | Add isolation and rollback tests | Verify same-key/different-frame isolation and frame conservation. | Page-table test covers clone, borrowed roots, permission prevalidation, OOM rollback; integration test exercises two process roots. | Added; runtime test awaits CI |
| 6 | Connect active Stage 1 and QEMU gates | Ensure the bootable target includes the real manager. | Freestanding source list/link updated; boot self-test creates two roots, verifies supervisor sharing/private user entries and switches CR3; QEMU smoke requires marker. | Implemented in source blobs; build/boot pending |
| 7 | Run strict local and CI verification | Catch compile, link, CTest and boot regressions. | Strict C11 syntax check for manager/tests and logical fabric tests pass locally; full target CI and QEMU BIOS/UEFI results are the gate. | Partially verified |
| 8 | Wire process lifecycle and scheduler | Make every actual runnable process own/switch its VM object. | Process create/exit owns/destroys its address-space object; scheduler activates matching CR3 before context restore. | Forecast |
| 9 | Add SMP correctness | Global CR3 tracker is only single-CPU today. | Per-CPU active root tracking, shootdown protocol, locked lifetime and multicore tests. | Forecast |
| 10 | Benchmark and expand architecture coverage | Establish production costs and future backend parity. | Radix-trie workloads, page-table memory, TLB/CR3 switch timings; LA57 and other ISA adapters only with conformance tests. | Forecast |

## Verification truth

**Passed locally:** compressed fabric strict C11 compile and its host tests; ASan/UBSan with leak detection; strict C11 syntax-only check of the x86 manager and its integration test against declared kernel interfaces.

**Not yet verified:** the combined real `foundation/page_table.c` plus manager integration executable, full repository CMake build, freestanding ISO link, QEMU BIOS/UEFI boot markers and repository CI. Those are being added as CI gates, not treated as completed.

The active Stage 1 boot test is evidence for a real two-root isolation path only. The scheduler/CPL3 and SMP stages remain open.
