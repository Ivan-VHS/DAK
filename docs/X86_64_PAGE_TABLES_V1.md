# x86-64 page-table manager v1

**Status:** implemented and host-tested four- and five-level page-table structure management. Active kernel takeover clones the hierarchy selected by the boot environment.

## Supported paging modes

The native boundary manages four-level (48-bit canonical) and five-level (57-bit canonical) x86-64 page tables with 4 KiB leaf mappings. The compatibility constructors still create four-level tables; the explicit `*_levels` constructors accept four or five levels. Kernel takeover detects CR4.LA57 and clones the matching active hierarchy. It can create missing intermediate tables, map and unmap pages, and translate virtual addresses through the supplied resolver.

The four-level API remains source-compatible: `duckos_page_table_create`, `duckos_page_table_clone`, and `duckos_page_table_is_canonical` retain their original four-level behavior. New `*_with_levels` entry points accept 4 or 5 levels. The `paging_levels` byte occupies the previous reserved byte in `duckos_page_table_space`, so the structure's field width and layout are unchanged.

The DAK Limine entry requests `max_paging_mode: 5level` and `min_paging_mode: 4level`. The paging bridge reads `CR4.LA57`, verifies the CPU feature bit when LA57 is active, and clones the inherited hierarchy using its actual level count. It does not attempt to toggle LA57 after paging has started: switching paging depth is a boot-time transition and must be performed by the bootloader before entering the kernel.

## Page-table behavior

- Each table contains 512 64-bit entries; each table page is 4 KiB.
- The manager creates 4 KiB mappings and translates inherited 1 GiB and 2 MiB large-page entries.
- A large-page entry may occur only at level 3 (1 GiB) or level 2 (2 MiB). The PS bit is rejected at levels 4 and 5; those levels are not large-page leaves in x86-64.
- A 1 GiB or 2 MiB entry is split into lower-level mappings before an individual 4 KiB page is modified.
- Physical-address width is validated against the supplied CPU width (supported API range: 32–52 bits).
- Unknown and reserved leaf bits remain rejected. NX is accepted only when the CPU supports and has enabled it.
- Mutations require caller serialization. The manager does not claim SMP-safe locking or remote-CPU TLB shootdown.

## API and ownership

The root and all intermediate tables are allocated through the caller-supplied allocator. The resolver must return a writable kernel mapping of each table page. Data frames mapped by page-table entries are never released by tree destruction.

`duckos_page_table_destroy` is a no-op while the address space is active. Once inactive, it reclaims owned table pages and preserves mapped data-frame ownership. The optional invalidation callback is invoked for changed leaf addresses only when the caller has marked the space active.

No raw page-table pointer or physical address is exposed through a user ABI. DABI64 and other public interfaces are not widened by this internal paging-mode extension.

## Verification

This module does not load CR3, turn on paging, create a ring-3 task, copy data to/from user memory, handle page faults, flush remote CPU TLBs, free empty page-table levels, implement 2 MiB/1 GiB pages, or manage MMIO/DMA. The current Limine-provided address space remains active unless the kernel takeover path successfully clones and activates the matching four- or five-level hierarchy.

Those features require explicit architecture gates and QEMU coverage before the kernel can claim a running user process. x86-64 hardware page-table depth is four or five levels in this implementation profile; a 128-level logical address model would need a separate software indirection layer above these hardware tables.
