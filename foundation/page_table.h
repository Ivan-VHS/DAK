#ifndef DUCKOS_PAGE_TABLE_H
#define DUCKOS_PAGE_TABLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCKOS_PAGE_TABLE_PAGE_SIZE 4096u
#define DUCKOS_PAGE_TABLE_ENTRIES 512u
#define DUCKOS_PAGE_TABLE_DEFAULT_LEVELS 4u
#define DUCKOS_PAGE_TABLE_MIN_LEVELS 4u
#define DUCKOS_PAGE_TABLE_MAX_LEVELS 5u
/* Source-compatibility alias: legacy callers create four-level tables. */
#define DUCKOS_PAGE_TABLE_LEVELS DUCKOS_PAGE_TABLE_DEFAULT_LEVELS

#define DUCKOS_PAGE_PRESENT  (UINT64_C(1) << 0)
#define DUCKOS_PAGE_WRITABLE (UINT64_C(1) << 1)
#define DUCKOS_PAGE_USER     (UINT64_C(1) << 2)
#define DUCKOS_PAGE_PWT      (UINT64_C(1) << 3)
#define DUCKOS_PAGE_PCD      (UINT64_C(1) << 4)
#define DUCKOS_PAGE_ACCESSED (UINT64_C(1) << 5)
#define DUCKOS_PAGE_DIRTY    (UINT64_C(1) << 6)
#define DUCKOS_PAGE_LARGE    (UINT64_C(1) << 7)
#define DUCKOS_PAGE_GLOBAL   (UINT64_C(1) << 8)
#define DUCKOS_PAGE_NX       (UINT64_C(1) << 63)

typedef enum duckos_page_table_status {
    DUCKOS_PAGE_TABLE_OK = 0,
    DUCKOS_PAGE_TABLE_INVALID_ARGUMENT = -1,
    DUCKOS_PAGE_TABLE_INVALID_ADDRESS = -2,
    DUCKOS_PAGE_TABLE_INVALID_FLAGS = -3,
    DUCKOS_PAGE_TABLE_NOT_MAPPED = -4,
    DUCKOS_PAGE_TABLE_ALREADY_MAPPED = -5,
    DUCKOS_PAGE_TABLE_OUT_OF_MEMORY = -6,
    DUCKOS_PAGE_TABLE_UNSUPPORTED = -7,
    DUCKOS_PAGE_TABLE_PERMISSION_CONFLICT = -8,
    DUCKOS_PAGE_TABLE_CORRUPT = -9
} duckos_page_table_status;

typedef uint64_t (*duckos_page_table_allocate_fn)(void *context);
typedef void (*duckos_page_table_release_fn)(void *context, uint64_t physical_address);
typedef uint64_t *(*duckos_page_table_map_fn)(void *context, uint64_t physical_address);
typedef void (*duckos_page_table_invalidate_fn)(void *context, uint64_t virtual_address);

typedef struct duckos_page_table_ops {
    void *context;
    duckos_page_table_allocate_fn allocate_page;
    duckos_page_table_release_fn release_page;
    duckos_page_table_map_fn map_page;
    duckos_page_table_invalidate_fn invalidate_page;
} duckos_page_table_ops;

typedef struct duckos_page_table_space {
    uint64_t root_physical;
    uint64_t physical_address_mask;
    uint8_t physical_address_bits;
    uint8_t supports_nx;
    uint8_t active;
    uint8_t reserved;
    uint8_t paging_levels;
    /* Root entries borrowed from the immutable supervisor kernel map. */
    uint64_t borrowed_root_entries[DUCKOS_PAGE_TABLE_ENTRIES / 64u];
    duckos_page_table_ops ops;
} duckos_page_table_space;

/* Four- or five-level x86-64 hardware page-table operations.
 * DAK's 128-level logical address descriptor is defined in
 * dak_address_fabric.h and is not a CPU hardware page-table depth. */
int duckos_page_table_is_canonical(uint64_t virtual_address);
int duckos_page_table_is_canonical_for_levels(
    uint64_t virtual_address,
    uint8_t paging_levels
);

/* Create an empty PML4/PML5 root or clone the currently active hierarchy into owned pages. */
duckos_page_table_status duckos_page_table_create(
    duckos_page_table_space *space,
    uint8_t physical_address_bits,
    int supports_nx,
    const duckos_page_table_ops *ops
);

duckos_page_table_status duckos_page_table_create_with_levels(
    duckos_page_table_space *space,
    uint8_t physical_address_bits,
    uint8_t paging_levels,
    int supports_nx,
    const duckos_page_table_ops *ops
);

duckos_page_table_status duckos_page_table_clone(
    duckos_page_table_space *space,
    uint64_t source_root_physical,
    uint8_t physical_address_bits,
    int supports_nx,
    const duckos_page_table_ops *ops
);

/* Copy the PML4 root and borrow supervisor-only kernel subtrees. Child-root
 * map/protect/unmap calls cannot mutate borrowed branches. Reject templates
 * with user-accessible root entries: copying PTE metadata alone would still
 * alias the same data frames. Shared pages remain owned by the kernel root. */
duckos_page_table_status duckos_page_table_clone_kernel_shared(
    duckos_page_table_space *space,
    uint64_t source_root_physical,
    uint8_t physical_address_bits,
    uint8_t paging_levels,
    int supports_nx,
    const duckos_page_table_ops *ops
);

/* Copy the active PML4/PML5 root and borrow supervisor-only kernel subtrees.
 * Child-root map/protect/unmap calls cannot mutate borrowed branches. Reject
 * templates with user-accessible root entries: copying PTE metadata alone
 * would still alias the same data frames. */
duckos_page_table_status duckos_page_table_clone_kernel_shared(
    duckos_page_table_space *space,
    uint64_t source_root_physical,
    uint8_t physical_address_bits,
    uint8_t paging_levels,
    int supports_nx,
    const duckos_page_table_ops *ops
);

/* True only when the top-level PML4/PML5 slot used by virtual_address is empty. */
int duckos_page_table_root_slot_available(
    const duckos_page_table_space *space,
    uint64_t virtual_address
);

/* Release owned page-table pages only after the space is inactive. This is a no-op while active != 0; mapped data frames are never released. */
void duckos_page_table_destroy(duckos_page_table_space *space);

duckos_page_table_status duckos_page_table_map(
    duckos_page_table_space *space,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t flags
);

/* Map one aligned 2 MiB leaf without allocating a 4 KiB page-table page. */
duckos_page_table_status duckos_page_table_map_2m(
    duckos_page_table_space *space,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t flags
);

duckos_page_table_status duckos_page_table_unmap(
    duckos_page_table_space *space,
    uint64_t virtual_address
);

duckos_page_table_status duckos_page_table_protect(
    duckos_page_table_space *space,
    uint64_t virtual_address,
    uint64_t flags
);

/* Returns the physical address including the in-page offset and effective leaf flags. */
duckos_page_table_status duckos_page_table_translate(
    const duckos_page_table_space *space,
    uint64_t virtual_address,
    uint64_t *physical_address,
    uint64_t *effective_flags
);

#ifdef __cplusplus
}
#endif

#endif
