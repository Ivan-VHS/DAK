# DuckOS paging Stage 2 — PR #162

**Status:** native four-level page-table bootstrap is present in `main`. This increment adds host CTest registration and requires BIOS/UEFI QEMU to assert owned-CR3, kernel-section permissions and the live map/protect/unmap path. D2 remains partial: demand paging, process address spaces, COW and SMP-safe TLB maintenance are still absent.

## Scope

The branch adds a host-testable four-level x86_64 page-table manager with:
- PML4 creation and deep cloning of the active Limine hierarchy;
- 48-bit canonical virtual-address checks and physical-address-width validation;
- 4 KiB map, unmap, protect and translate operations;
- 1 GiB and 2 MiB huge-page splitting;
- release of empty intermediate page-table pages;
- W^X enforcement when NX is supported.

The frame allocator gains a bounded release/reuse list with duplicate-free and foreign-address rejection.

## Native takeover

The x86_64 bridge clones the active page-table tree into DuckOS-owned frames, switches CR3 to the new PML4, enables EFER.NXE when available and sets CR0.WP. Cloning the active hierarchy is intended to preserve the current kernel, stack, HHDM and framebuffer mappings while the kernel assumes page-table ownership.

Linker symbols delimit page-aligned sections. The boot path attempts to make text executable/read-only, rodata and Limine request pages read-only/NX, and data writable/NX.

A boot-time smoke test attempts a live 4 KiB map, translate, permission change, unmap and frame release.

## Verification gates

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
