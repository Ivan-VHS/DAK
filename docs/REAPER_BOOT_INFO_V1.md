# Reaper boot-info v1 contract

**Status:** executable Reaper-language reference validator for decoded boot-info v1 values. The C11 bootstrap remains the pointer-bearing ABI boundary. This contract is not a bootloader, kernel, memory manager, or proof that a platform consumes the handoff.

## Canonical record

The C ABI record is 88 bytes, aligned to 8 bytes. The memory-map entry is 24 bytes, aligned to 8 bytes. The C11 layout assertions remain authoritative for byte layout; this Reaper module validates the decoded semantic representation.

| Reaper index | C field | Width |
|---:|---|---:|
| 0 | struct_size | u32 |
| 1 | version | u32 |
| 2 | flags | u64 |
| 3 | kernel_phys_base | u64 |
| 4 | kernel_size | u64 |
| 5 | initramfs_phys_base | u64 |
| 6 | initramfs_size | u64 |
| 7 | framebuffer_phys_base | u64 |
| 8 | framebuffer_size | u64 |
| 9 | framebuffer_width | u32 |
| 10 | framebuffer_height | u32 |
| 11 | framebuffer_pitch | u32 |
| 12 | framebuffer_bpp | u32 |
| 13 | memory_region_count | u32 |
| 14 | reserved | u32 |

Each memory-map entry is decoded as `[base:u64, length:u64, type:u32, flags:u32]`. Region types 1 through 6 are the v1 catalogue; type 2 is reserved memory and type 5 is MMIO.

## Validation behavior

`duckos/kernel/boot_info.rpr` exports:

- `range_end(base, length)` — rejects zero/negative lengths and unsigned 64-bit overflow.
- `memory_map_valid(regions)` — requires 1–256 entries, four fields per entry, valid type/flags, non-empty non-overflowing ranges and ascending non-overlapping order.
- `range_covered_by_type(...)` — requires continuous coverage by the requested region type.
- `framebuffer_valid(info)` — validates optional framebuffer metadata, supported 16/24/32-bit formats, minimum pitch, extent and address range.
- `validation_status(info, regions)` — applies the v1 validation order and returns a stable status name.

The decoded Reaper representation requires exactly 15 fields and exactly four fields per memory-map entry. A future extension may increase `struct_size` while retaining the known 15-field prefix. The caller must still provide a fully mapped record and array before decoding.

## Boundary and ownership

The C11 adapter must validate non-null pointers, accessible allocation lengths and the byte-level layout before constructing the decoded Reaper values. Reaper does not receive physical pointers and does not dereference physical addresses. The validator is deterministic and read-only; it does not map memory, allocate kernel pages, enter privileged mode, or transfer control to an init process.

The C11 and Reaper validators are intended to enforce the same v1 value rules. The Reaper test suite exercises valid handoffs, appended compatible records, malformed sizes and versions, reserved fields, overflow, memory-map ordering and coverage, image overlap, initramfs consistency, and framebuffer bounds. CI runs the contract through both the tree-walk and VM engines.

## Verification

From the DAK checkout with the pinned Reaper package available:

```sh
PYTHONPATH=projects/reaper python -m reaper duckos/kernel/boot_info_contract.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm duckos/kernel/boot_info_contract.rpr
```

A successful contract test proves only that the decoded-value reference validator passes its fixtures on the selected Reaper engine. It does not prove bootloader integration, physical memory safety, kernel execution, or a complete operating system.
