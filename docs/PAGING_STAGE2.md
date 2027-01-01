# DAK x86-64 paging — Stage 2

**Status:** native four-level page-table bootstrap is present in `main`. This increment adds host CTest registration and requires BIOS/UEFI QEMU to assert owned-CR3, kernel-section permissions and the live map/protect/unmap path. D2 remains partial: demand paging, process address spaces, COW and SMP-safe TLB maintenance are still absent.

## Implemented in the active source graph

- Four-level / 48-bit and LA57 five-level / 57-bit canonical virtual-address validation.
- Dynamic 4/5-level create, clone, map, translate, protect, unmap and owned-tree destruction.
- Compatibility wrappers that preserve the original four-level function signatures and behavior.
- Existing 1 GiB and 2 MiB large-page translation and splitting only at the architecturally valid levels.
- CR4.LA57 detection and CPUID feature validation in the x86-64 takeover bridge.
- Limine boot configuration: maximum 5level, minimum 4level. The loader selects five levels when supported and otherwise stays at four.
- CTest registration for tests/test_page_table.c, including LA57 canonical-boundary and deep-clone/mapping regression coverage.

The kernel does not toggle CR4.LA57 after entry. Limine establishes the selected mode before transferring control; the takeover bridge clones the inherited hierarchy without attempting an unsafe live transition.

## Compatibility and architectural limits

The page-table root depth is bounded by x86-64's defined four- or five-level modes. A PS/large-page entry is accepted only at level 3 (1 GiB) or level 2 (2 MiB); it remains invalid at PML4/PML5. The 512 entries per table are an ISA-defined format, not a tunable software cap. Reserved entry bits and unknown permission flags remain rejected.

The previous duckos_page_table_space.reserved byte now records the selected paging depth; the byte's width and position are unchanged. Existing public/default C APIs still create four-level spaces. The new level-aware entry points are additive, and no DABI64 or syscall contract is widened by this change.

## Remaining qualification

- Run C11 host tests with sanitizers and the registered page-table CTest.
- Build the freestanding x86-64 image with the pinned Limine toolchain.
- Boot-test BIOS and UEFI under QEMU, including a CPU profile that exposes LA57 and one that does not.
- Confirm that the five-level selection and kernel takeover are visible in serial boot evidence.
- Keep the disconnected legacy Multiboot2 memory manager and older alternate virtual-memory source out of the active build graph until their ownership and test contracts are reconciled. They still contain four-level assumptions and are not claimed as migrated by this active Limine-path change.

Host CTest covers canonical addresses, mapping, permissions, clone ownership, clone-failure cleanup, huge-page splitting, unmapping and invalid configuration. The BIOS and UEFI QEMU gate requires:
- the CPU exception IDT marker;
- an owned-CR3 marker;
- a live map/protect/unmap marker;
- `DAK_STAGE_OK stage=1` for the validated boot handoff and early frame allocator.
- `DAK_STAGE_OK stage=2` for owned CR3 and kernel-section permission verification.
- `DAK_BOOT_OK stage=2` after the live page-mapping probe.

These are required checks, not evidence of a passed run until GitHub Actions reports success on the current PR head.

## Not yet implemented

This is not a complete VM subsystem. The branch does not yet provide a buddy allocator, demand paging, copy-on-write, recoverable page-fault handling, SMP-safe allocator locks, cross-CPU TLB shootdown, per-process address spaces, user-mode memory isolation or an MMIO/DMA mapping policy. Five-level paging is rejected rather than partially supported. IDT/APIC/timer scheduling, processes, Ring 3, DABI64, filesystem, drivers, native desktop and the remaining Full System domains are separate follow-up work.

The privileged bridge uses narrow freestanding C11 and x86_64 Assembly. Reaper remains the intended native system language and policy/runtime direction; the existing Reaper VM/process files are policy contracts, not the privileged paging implementation.
