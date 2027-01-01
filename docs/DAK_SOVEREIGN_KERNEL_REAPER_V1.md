# DAK Sovereign Kernel — Reaper Source Integration v1

**Source:** user-supplied “DAK OS: Sovereign Kernel Specification in .RPR”, Ω-2027.  
**Target:** DAK canonical kernel source graph.  
**Status:** Reaper policy integration; native backend and hardware qualification remain separate.

## Decision

The specification is translated into DAK-owned .rpr contracts using the actual Reaper grammar and the existing DAK subsystem owners. This is not a line-for-line conversion of the supplied Rust-like pseudocode: constructs such as module declarations, pub fn, structs, impl blocks, pointer dereferences, Result types, inline-assembly intrinsics and direct extern declarations are not part of the current Reaper language runtime.

The current Reaper toolchain provides a language frontend, reference runtime, VM path and policy execution. It does not yet provide a qualified freestanding x86_64 kernel code generator or privileged Ring 0 runtime. A Reaper policy result therefore authorizes or rejects a request; it does not itself execute rdmsr, wrmsr, cli, sti, hlt, invlpg, write_cr3, DMA or device doorbells.

## Canonical mapping of the supplied specification

| Supplied area | DAK-owned Reaper source | Native mechanism / boundary |
|---|---|---|
| Bootstrap and memory-map parsing | DAK/kernel/boot.rpr, DAK/kernel/boot_info.rpr | Limine BIOS and DAKBoot UEFI handoff adapters validate mapped records and physical memory before Reaper sees decoded values. |
| x86_64 HAL and MSRs | DAK/kernel/hal_x86_64.rpr, DAK/kernel/arch/x86_64.rpr | Native descriptor tables, interrupt stubs, syscall entry and CPU register access. |
| Physical memory and bitmap | DAK/kernel/memory.rpr, DAK/kernel/physical_allocator.rpr | foundation/frame_allocator.c and native page-table/frame providers own physical memory mutation. |
| Virtual memory and COW | DAK/kernel/vm.rpr | Native PTE updates, frame copying, permissions and TLB invalidation. |
| Threads and scheduling | DAK/kernel/threads.rpr, DAK/kernel/scheduler.rpr | Native context frame and scheduler perform the actual switch. |
| IPC and actor/process lifecycle | DAK/kernel/ipc.rpr, DAK/kernel/zero_copy_bus.rpr, DAK/kernel/process.rpr | Native ring buffers, address-space ownership, wakeups and transport. |
| Filesystem and transactions | DAK/storage/vfs.rpr, DAK/storage/block.rpr, DAK/storage/journal.rpr, DAK/storage/dakfs.rpr | Native block/VFS provider owns bytes on media, ordering, flush/FUA and recovery. |
| NVMe driver | DAK/drivers/nvme.rpr | Reviewed native NVMe queue, PCI BAR and DMA implementation. |
| Syscalls | DAK/kernel/syscall.rpr | DABI64 entry stub and native dispatcher. |
| Userland standard I/O | DAK/runtime/userland.rpr | User-space runtime and syscall-backed VFS; this contract does not introduce a hosted libc. |
| Self-build profile | DAK/system/kernel_build.rpr | Existing Clang/LLD freestanding build graph; Reaper-native kernel code generation is not yet qualified. |

## Boot-path compatibility

The source proposal includes a Multiboot2 entry point. DAK already has documented boot contracts and native paths: Limine for the current BIOS route and DAKBoot for UEFI. The integration deliberately retains these two paths and rejects Multiboot2 as an unqualified third loader. The supplied Multiboot2 parser is not copied: its pointer layout and magic handling do not match the current DAK handoff ABI.

## Correctness corrections retained in the translation

- No invented DAKFS numeric constant; DAKFS uses the versioned DAKFS1 format identifier.
- Frame allocation is not described as O(1) merely because a bitmap exists; search and synchronization costs belong to the native allocator implementation and its measurements.
- Frame release requires allocator ownership, non-reserved status, valid references, no pinning and release authority.
- NVMe requests have bounded queue depth, command identifiers, transfer size, DMA mapping and backpressure gates.
- Filesystem commit admission depends on journal state; durable payload/metadata flush and commit-marker semantics belong to the storage provider.
- Syscall and userland requests are validated against caller state and explicit filesystem capabilities.
- Reaper policy modules never claim that a C/Assembly mechanism has been replaced by a policy function.

## Verification

Run with the pinned Reaper package/submodule available:

~~~sh
python -m reaper --check DAK/kernel/hal_x86_64.rpr
python -m reaper --check DAK/kernel/physical_allocator.rpr
python -m reaper --check DAK/drivers/nvme.rpr
python -m reaper --check DAK/storage/dakfs.rpr
python -m reaper --check DAK/runtime/userland.rpr
python -m reaper --check DAK/system/kernel_build.rpr
python -m reaper --check DAK/system/sovereign_kernel.rpr
python -m reaper --check tests/reaper/dak_sovereign_kernel_tests.rpr
python -m reaper tests/reaper/dak_sovereign_kernel_tests.rpr
python -m reaper --engine vm tests/reaper/dak_sovereign_kernel_tests.rpr
~~~

The matching CI workflow is extended to execute these source checks. Native CMake/Clang/LLD kernel builds, QEMU boot tests and target hardware qualification remain independent evidence gates. Passing this Reaper suite proves the specified policy behavior only.
