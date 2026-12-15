# DAK 128-Level Logical Address Fabric v1

## Contract

DAK defines a 128-level logical address hierarchy. One logical address is a 128-component path, each component a 9-bit radix-512 index, followed by a 12-bit byte offset in a 4 KiB page.

| Property | Value |
|---|---:|
| Logical levels | 128 |
| Index width per level | 9 bits |
| Fanout per level | 512 |
| Path width | 1,152 bits |
| Page offset | 12 bits |
| Complete logical address width | 1,164 bits |

The address is represented by `dak_address_path`; it is not an integer pointer and must never be cast to `uintptr_t`, stored in a DABI64 pointer field, or dereferenced. It is a stable logical key resolved by DAK.

## Logical fabric and bounded metadata

`foundation/dak_address_fabric.h` and `foundation/dak_address_fabric.c` provide the C11 logical resolver. The implementation is a path-compressed radix tree: leaves retain the complete 128-component key; branch nodes exist only where keys diverge. A single mapping requires one leaf node rather than a 128-node chain.

The caller supplies allocation and release callbacks plus a hard node quota. The maximum tree node requirement for `N` mappings is bounded by `2*N - 1` (one leaf per mapping and at most one branch between leaves). Node allocation callbacks receive the exact size and alignment. Failed branch insertion is transactional: the tree is not published until all required nodes exist.

The contract provides:

- `init` with a physical-address width and metadata-node quota;
- `map_bound` to bind a logical key and physical frame to an opaque backend token;
- `lookup` to resolve the physical frame plus page offset and return flags/binding;
- `protect` for permission changes;
- `unmap` with branch collapse;
- `destroy` to release metadata only; mapped physical frames remain owned by the caller.

## x86-64 virtual-memory integration

The active Limine boot path now uses the logical fabric together with the real x86 page-table and frame-allocation mechanisms through:

- `kernel/arch/x86_64/address_space.c/.h` — per-address-space owner and logical-to-CPU mapping window;
- `foundation/page_table.c/.h` — actual four-level PML4/PDPT/PD/PT entries, protection and translation;
- `kernel/arch/x86_64/paging.c/.h` — CR3 activation and x86 page invalidation;
- `foundation/frame_allocator.c/.h` — allocation, zeroing and release of real 4 KiB physical frames.

Each address space receives its own PML4 root. The x86 backend reserves PML4 slot 128, beginning at CPU virtual address `0x0000400000000000` (64 TiB), as a private user mapping window. Its default bound is 4,096 mappings (16 MiB of 4 KiB slots) and the caller may choose a smaller limit. Initialization fails if the kernel template has already occupied this PML4 slot.

The per-process map operation follows this order:

1. Validate the 128-component key and require page alignment.
2. Reserve a free virtual slot and allocate a 4 KiB physical frame.
3. Zero the frame through the HHDM mapping.
4. Install a user PTE in that address space's private page-table subtree.
5. Insert the logical-key record with the physical frame and virtual-window binding.
6. Publish the linear address only after both mappings succeed.

If a later step fails, the new PTE, frame and virtual slot are rolled back. The resolver looks up the logical key, translates the resulting CPU virtual address through the real PTE hierarchy, and checks that physical frame and access permissions agree before returning the native linear address. Thus the 1,164-bit logical key is never dereferenced as a pointer: it is resolved once to a normal 64-bit CPU virtual address.

## Kernel sharing and process isolation

`duckos_page_table_clone_kernel_shared` creates a private PML4 root while sharing supervisor-only kernel PML4 subtrees as borrowed, immutable page-table metadata. It does not duplicate kernel page-table pages for every process. Kernel root entries are marked borrowed; process map/protect/unmap operations reject attempts to mutate those entries, and destroying the process root never frees shared kernel tables.

The kernel template must not contain inherited user-accessible root entries. Copying page-table metadata would still point to the same physical data frames, so the clone rejects such a template instead of silently sharing user memory. The reserved user window is checked to be empty before the process address space is created.

Every process allocates its own user frames and PTE subtree. The same logical key may resolve to the same CPU virtual slot in two roots while resolving to different physical frames. A mapping created in one root is absent from the other. Kernel supervisor mappings remain identical in each process root and remain supervisor-only.

User mappings require READ and USER. Writable-plus-executable (W+X) mappings are rejected. With NX support, writable data mappings are NX and executable mappings are read-only. On an x86-64 CPU without NX, the backend fails closed and permits only read-only executable user mappings; writable user pages are not admitted.

## Hardware boundary

The 128-level structure is DAK's software logical-address hierarchy. It is **not** a 128-level CPU page walk or a 1,164-bit native pointer.

The current x86-64 backend uses four-level paging and 48-bit canonical linear addresses. The existing takeover checks CR4.LA57 and rejects a five-level-enabled CPU rather than misinterpreting its active root. LA57 support is a separate versioned backend extension; it is not emulated by the logical fabric. DABI64 pointer layout remains 64-bit and unchanged.

CR3 activation switches between the private roots. Reloading CR3 flushes non-global translations; global kernel mappings are shared identically. User mappings are not marked global. The current active-page-table tracker and address-space switch API are serialized single-CPU mechanisms: SMP per-CPU root tracking, cross-core TLB shootdown, scheduler context-switch integration and concurrent address-space locking are not claimed by this stage. Callers must serialize operations on one address-space object.

## Boot evidence and current limit

The Stage 1 boot path runs a smoke check that creates two process address spaces, maps the same 128-component key to the same virtual slot but distinct physical frames, checks a private key is absent from the other process and kernel root, validates shared supervisor kernel translation, exercises permission checks, switches CR3 A → B → kernel, then destroys both spaces and checks frame-accounting conservation.

The QEMU BIOS/UEFI Stage 1 smoke script requires the address-space isolation marker in the serial log in addition to the normal boot marker. This verifies the actual boot image's native memory path; it does not claim that the kernel scheduler has begun launching user processes or entering CPL3. The scheduler/process runtime still needs to attach this address-space object to each runnable process and switch it during a real context switch.

## Ownership and security invariants

- Fabric metadata is owned by its allocator callbacks; physical frames are owned by the frame allocator.
- A data frame is released only after its mapping has been removed.
- An active address space cannot be destroyed.
- Borrowed supervisor page-table branches are never mutated or freed by a process root.
- The kernel template's reserved user PML4 slot must be empty.
- Address-space objects are non-movable after initialization because allocator callbacks retain their address.
- User mappings are bounded by a caller-selected limit, with a maximum of 4,096 slots per address space in this backend.
- Logical fabric and address-space operations require external serialization.

## Verification state

The path-compressed logical fabric has passed strict C11 and ASan/UBSan/leak-detection tests locally. The new x86 address-space source and its integration test pass strict C11 syntax checks against the declared kernel interfaces. The full page-table build, CTest suite, boot-image link and QEMU BIOS/UEFI smoke checks are delegated to the repository CI for this branch; until those results complete, they are not reported as passed.
