# DAK Sovereign Kernel on Reaper — Ω-2027

Change set: codex/dak-sovereign-reaper-kernel-omega-v1
Scope: source-level conversion and integration of the supplied Sovereign Kernel specification.
Maturity: Reaper policy integration plus a native Limine memory-map guard. Full hardware and privilege-path qualification remains separate.

## Integration decision

The supplied source is a design sketch, not compilable Reaper. Its module/fn/typed struct/enum/return/pointer-cast/inline-assembly syntax is outside the Reaper grammar currently pinned by DAK. It also contains incomplete or unsafe algorithms. This change preserves subsystem intent and contracts, not invalid syntax or unverified hardware behavior.

DAK uses the Limine boot handoff, not the Multiboot2 path shown in the sketch. The existing boot ABI remains authoritative. Reaper validates decoded handoff descriptors and policy; it does not dereference physical addresses or execute Ring 0 instructions.

## Source mapping

| Specification section | Reaper / native integration | Boundary |
|---|---|---|
| Bootstrap | DAK/kernel/boot_info.rpr and native Limine handoff | Raw Limine map is validated in C11; Reaper normalizes decoded records. |
| x86_64 HAL | DAK/kernel/arch/x86_64.rpr and processor.rpr | CPU, IDT, IPI and port-I/O admission only; privileged instructions stay native. |
| Physical memory | DAK/kernel/memory.rpr, arena.rpr and native/kernel/src/limine_memory.c | Reaper checks ranges; bitmap mutation, page zeroing and HHDM access remain native. |
| Virtual memory | DAK/kernel/vm.rpr and arch/x86_64.rpr | Mapping/fault/COW policy only; PTE edits, CR3 and TLB operations remain native. |
| Scheduler/process | DAK/kernel/scheduler.rpr, process.rpr and kernel/reaper-heritage/kernel_scheduler.rpr | Selection/lifecycle policy; context switching and preemption remain native. |
| IPC/DABI64/syscalls | kernel/reaper-heritage/kernel_ipc.rpr, dabi64_api.rpr and DAK/kernel/syscall.rpr | Admission policy; queue storage, user-copy and privilege transitions remain native. |
| DAKFS/VFS | DAK/storage/dakfs.rpr, vfs.rpr, block.rpr and journal.rpr | Metadata/transaction admission; hashing, durable writes and replay remain native. |
| NVMe | DAK/drivers/nvme.rpr plus abi/dma/mmio policies and native/kernel/src/duck_nvme.c | PCI/queue/DMA/MMIO descriptors are admitted; controller operations remain native. |
| Userland runtime | DAK/userland/standard_runtime.rpr and DAK/kernel/dabi64.rpr | File/buffer/syscall policy; not yet a libc or executable userland runtime. |
| Self-build | DAK/system/build.rpr plus CMake/Make | Reaper validates build targets; host toolchain still compiles and links. |

## Added integration surface

- DAK/kernel/sovereign_kernel.rpr composes boot, memory, VM, x86_64, processes, scheduler, IPC, DABI64, syscalls, DAKFS, NVMe, userland I/O and build-target policy.
- DAK/storage/dakfs.rpr validates inode/content records and journal-coupled write admission. It does not calculate BLAKE3 or commit media writes.
- DAK/drivers/nvme.rpr validates PCI class, queue layout, DMA ownership, MMIO descriptor and command ranges. It does not drive the controller.
- DAK/userland/standard_runtime.rpr validates capability-checked file and user-buffer operations; it is not a libc implementation.
- tests/reaper/sovereign_kernel_tests.rpr contains positive and negative contract cases.
- DAK OneCore and the composition root consume the sovereign-kernel contract probe.

## Limine memory-map safety

The native guard accepts at most 256 entries, rejects null/empty entries, arithmetic overflow, unknown Limine types, unsorted maps and overlapping ranges. It runs before the boot report iterates the map and before the physical allocator initializes.

Reaper maps raw Limine types into DAK's stable vocabulary: usable to available; reserved, executable modules and reserved-mapped to reserved; ACPI reclaimable to ACPI-reclaimable; ACPI NVS to ACPI-NVS; framebuffer to framebuffer; bad-memory and bootloader-reclaimable to unavailable or reclaim-pending.

## Audit corrections

- The original physical allocator comment claiming O(1) does not match its bitmap scan; that complexity claim is not retained.
- The original virtual-memory setup allocates page-table levels in nested loops without pruning unused branches and lacks a complete mapping/ownership contract. Reaper now expresses mapping admission only.
- The original scheduler changes current_idx before comparing page-table roots, making that comparison self-equal; the bug is not copied.
- The original IPC blocking path lacks a defined wake/retry protocol and copies messages despite the zero-copy label. DAK's bounded directional channel contract is reused.
- The original DAKFS sketch has an invalid magic literal and incomplete durability/deduplication coordination. The new module validates metadata and ordering only.
- The original NVMe sketch assumes register/queue/PRP ownership without a complete DMA contract. The new Reaper module requires explicit driver, DMA and MMIO descriptors.
- Raw pointer casts, inline assembly and invented FFI intrinsic names are not introduced into .rpr.

## Verification and remaining gates

The PR workflow checks the new modules, runs the Reaper suite in reference and VM engines, and checks OneCore/composition integration. A new host C11 test covers malformed raw Limine maps. No test is marked passed here: CI must run on the PR.

Still separate: native Ring 3 address-space lifecycle; fault-safe DABI64 user-copy and entry/return; transactional persistent DAKFS with hashing and crash replay; NVMe namespace setup and real DMA queue operation; full userland Reaper runtime and generated native ABI; QEMU boot/filesystem/process tests and hardware qualification.

This increment creates a coherent Reaper policy surface connected to the native memory-map boundary. It does not claim that every kernel service is already executable Reaper code.
