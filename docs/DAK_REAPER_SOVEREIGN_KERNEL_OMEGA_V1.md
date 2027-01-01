# DAK Sovereign Kernel Ω-2027 — Reaper source realization

**Status:** Reaper policy composition integrated; native Ring 0 execution is not qualified.  
**Canonical source:** `DAK/kernel/sovereign_kernel.rpr`  
**Regression:** `tests/reaper/sovereign_kernel_omega_tests.rpr`

## Purpose

The supplied `DAK OS: Sovereign Kernel Specification in .RPR` describes ten domains: bootstrap/HAL, memory, scheduler, IPC, filesystem, drivers, syscalls, userland, build and final system guarantees. Its original source resembles a mixture of Rust and pseudocode rather than the current Reaper grammar. Renaming the file or mechanically translating tokens would leave invalid Reaper source and unsafe kernel claims.

This integration converts the specification's policy and validation semantics into Reaper's implemented source form and composes them with DAK's existing subsystem contracts. It deliberately does not create a parallel allocator, scheduler, VFS or driver implementation.

## Source mapping

| Supplied specification | Reaper source in DAK | Native mechanism boundary |
|---|---|---|
| Multiboot2 bootstrap and HAL | `DAK/kernel/boot_info.rpr`, `boot.rpr`, `sovereign_kernel.rpr` | `foundation/boot_info.c`, architecture-specific boot and interrupt code |
| Physical and virtual memory | `DAK/kernel/memory.rpr`, `vm.rpr`, `arena.rpr` | frame allocator, page tables and address-space implementation |
| Scheduler and task context | `DAK/kernel/scheduler.rpr`, `threads.rpr`, `processor.rpr` | native scheduler and DABI64 context frame |
| IPC channels | `DAK/kernel/ipc.rpr`, `zero_copy_bus.rpr` | bounded native IPC ring and scheduler wakeups |
| Filesystem and transactions | `DAK/storage/vfs.rpr`, `block.rpr`, `journal.rpr` | native VFS, block-device and durable journal providers |
| NVMe, DMA and MMIO | `DAK/drivers/abi.rpr`, `dma.rpr`, `mmio.rpr`, plus NVMe descriptor checks in `sovereign_kernel.rpr` | PCI enumeration, BAR mapping, DMA/IOMMU, queue doorbells and interrupt completion |
| Syscalls and DABI64 | `DAK/kernel/syscall.rpr`, `dabi64.rpr` | kernel-owned syscall entry, caller validation and DABI64 ABI implementation |
| Userland runtime | `DAK/system/program_runtime.rpr` and process contracts | trusted process broker and executable loader |
| Build and verification | `DAK/system/build.rpr` | compiler, linker, image builder, signing and emulator/hardware verification |

The system composition root imports `sovereign_kernel.rpr` and includes its contract checks in `owned_contracts_valid()`. The installed `DAK/system/onecore.rpr` entrypoint also exposes `sovereign_kernel_contracts_valid()`, so the same contract is reachable through the single system application. CMake installs the module together with the relative Reaper modules required by its imports and runs the new Reaper contract test through CTest.

## Corrections required by the real Reaper language

The translation uses the currently supported Reaper surface: `import`, `export craft`, `make`, `vary`, `change`, `when`, `each` and `yield`. The supplied `module`, `use`, `pub fn`, Rust-style structs/traits, `@ffi_intrinsic` blocks and direct pointer dereferences are not silently treated as supported Reaper syntax.

Privileged instructions, raw pointer traversal, physical page allocation, page-table mutation, TLB invalidation, interrupt control, context switching, DMA submission, MMIO access and NVMe queue publication stay in DAK's native mechanism boundary. Reaper decides whether a decoded request or descriptor is admissible; the kernel and trusted driver must independently validate the request and perform the operation.

The NVMe additions validate PCI/controller identity and the shape of a submission entry. They do not map BAR0, allocate DMA memory, submit a command or handle a completion. PRP1 may contain an offset into the first page; a non-zero PRP2 page pointer is page-aligned.

The supplied DAKFS/BLAKE3 content-addressing sketch is not represented as an already implemented filesystem. DAK's existing VFS, block and journal contracts remain authoritative; the new content-reference check validates metadata only.

## Readiness and qualification

`contracts_valid()` checks the composed Reaper policy surface and the existing Core 55 ownership registry. `readiness_status()` intentionally reports:

`policy-contracts-valid-native-integration-and-ring0-qualification-pending`

This is not a claim that a Reaper-generated kernel was linked or booted. The current Reaper DAK systems target supports a constrained native scalar/DABI64 smoke path, not the complete source constructs and privileged mechanisms in the supplied specification. Promotion to a native Reaper kernel requires a supported typed source subset, DAK DABI64 lowering, freestanding object/linker integration, relocation and privilege validation, then QEMU and hardware evidence.

## Verification

Run from the DAK repository root:

```sh
cmake -S . -B build/duck-os -DBUILD_TESTING=ON
cmake --build build/duck-os --parallel 2
ctest --test-dir build/duck-os -R dak-sovereign-kernel-omega-reaper --output-on-failure
```

The Reaper test is registered with CTest. A local execution result is not asserted in this change; the exact branch must pass its configured CI before merge.
