# DAK 128-Level Logical Address Fabric v1

## Contract

DAK now defines a 128-level logical address hierarchy. One logical address is a 128-component path, with each component holding a 9-bit radix-512 index, followed by a 12-bit byte offset within a 4 KiB page.

| Property | Value |
|---|---:|
| Logical levels | 128 |
| Index width per level | 9 bits |
| Fanout per level | 512 |
| Path width | 1,152 bits |
| Page offset | 12 bits |
| Complete logical address width | 1,164 bits |

The address is represented by `dak_address_path`; it is not an integer pointer and must never be cast to `uintptr_t`, stored in a DABI64 pointer field, or dereferenced by application code. It is a stable logical key that DAK resolves through its sparse address tree.

## Native mechanism

`foundation/dak_address_fabric.h` and `foundation/dak_address_fabric.c` provide the C11 implementation. The tree has a root and up to 128 child edges per mapping. Nodes are sparse and allocated through caller-supplied callbacks. The caller supplies a `node_limit` that includes the root, so memory consumption is explicitly bounded. The allocator callback receives the exact opaque-node size and required alignment.

The contract provides:

- `init` with a physical-address width and a hard metadata-node quota;
- `map` of one aligned 4 KiB physical frame to a page-aligned 128-component path;
- `translate` that returns the physical frame plus the logical page offset;
- `protect` for permission changes;
- `unmap` with empty-branch pruning;
- `destroy` that releases address-tree metadata but never frees mapped physical frames.

The first missing suffix is assembled off-tree and published only when all required nodes exist. Allocation failure releases the unpublished suffix and leaves the existing tree unchanged. Duplicate child components are treated as corruption, indices outside 0..511 are rejected, physical addresses outside the configured width are rejected, and writable-plus-executable mappings are forbidden.

## Hardware boundary — intentionally separate

The 128-level structure is DAK's software logical-address hierarchy. It is **not** a claim that a CPU walks 128 hardware page-table levels or that a 1,164-bit logical path is a native machine pointer.

On x86-64, hardware paging supports four-level translation for 48-bit linear addresses and an optional five-level mode (LA57) for 57-bit linear addresses. The hardware backend must use the depth supported and enabled by the processor; the logical fabric resolves its key to a physical frame, after which a platform adapter can place that frame in a native CPU-visible mapping window. Other architectures provide their own native mapping adapters.

The existing four-level x86-64 routines in `foundation/page_table.*` and the current `kernel/src/memory.c` PML4/PDPT/PD/PT walk remain hardware-specific code. This v1 change exposes and tests the 128-level logical contract and wires it into DAK's native contract build; it does not yet route the boot kernel's raw-pointer address space through this descriptor. That runtime adapter, LA57 detection and QEMU/hardware qualification remain follow-on work. DABI64 pointer layout is unchanged.

## Ownership and security

- The allocator callbacks own node storage; the fabric owns allocated nodes until unmap-pruning or destroy.
- Physical page frames remain owned by the caller's physical memory manager.
- `node_limit` bounds metadata; `mapping_count` and `node_count` expose live usage.
- Permissions must include at least one of READ, WRITE or EXEC; unknown flags and W+X are rejected.
- Callers must serialize concurrent operations on one fabric. This v1 API does not add internal locks, TLB invalidation or cross-core shootdown; those belong to the platform adapter.

## Verification

The host test suite covers a full 128-edge path, offset-preserving translation, duplicate detection, permission changes, shared-prefix reuse, unmap pruning, invalid component/offset/physical address/permission rejection, metadata quota exhaustion, and rollback after allocation failure. Standalone C11 and ASan/UBSan runs use `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`.
