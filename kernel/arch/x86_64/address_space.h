#ifndef DAK_X86_64_ADDRESS_SPACE_H
#define DAK_X86_64_ADDRESS_SPACE_H

#include <stdint.h>

#include "dak_address_fabric.h"
#include "frame_allocator.h"
#include "page_table.h"
#include "pytyliki/x86_64_mmu_contract.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_X86_ADDRESS_SPACE_MAX_MAPPINGS 4096u
#define DAK_X86_ADDRESS_SPACE_DEFAULT_MAPPINGS DAK_X86_ADDRESS_SPACE_MAX_MAPPINGS
#define DAK_X86_ADDRESS_SPACE_BASE UINT64_C(0x0000400000000000)

typedef struct dak_x86_address_space_slab dak_x86_address_space_slab;

typedef struct dak_x86_address_space {
    duckos_page_table_space hardware;
    pl_x86_64_mmu_target mmu_target;
    dak_address_fabric logical;
    dakos_frame_allocator *frames;
    dak_x86_address_space_slab *slabs;
    uint64_t hhdm_offset;
    uint64_t virtual_base;
    uint64_t mapped_pages;
    uint64_t occupied[64];
    uint32_t mapping_limit;
    uint32_t next_hint;
    uint32_t slab_count;
    uint32_t slab_limit;
    uint8_t initialized;
    uint8_t supports_nx;
    uint8_t reserved[6];
} dak_x86_address_space;

typedef enum dak_x86_address_space_status {
    DAK_X86_ADDRESS_SPACE_OK = 0,
    DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT = -1,
    DAK_X86_ADDRESS_SPACE_UNSUPPORTED = -2,
    DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY = -3,
    DAK_X86_ADDRESS_SPACE_ALREADY_MAPPED = -4,
    DAK_X86_ADDRESS_SPACE_NOT_MAPPED = -5,
    DAK_X86_ADDRESS_SPACE_CORRUPT = -6,
    DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED = -7,
    DAK_X86_ADDRESS_SPACE_ACTIVE = -8
} dak_x86_address_space_status;

/*
 * The object is non-movable after initialization: its allocator callbacks use
 * the object address as context. The selected PML4 slot must be empty in the
 * kernel template; supervisor-only kernel root subtrees are shared read-only
 * as page-table metadata, while this slot and its user mappings are private.
 */
dak_x86_address_space_status dak_x86_address_space_init(
    dak_x86_address_space *space,
    const duckos_page_table_space *kernel_template,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    uint32_t mapping_limit
);

/* Allocate a zeroed physical frame and bind it to a logical 128-level key. */
dak_x86_address_space_status dak_x86_address_space_map(
    dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t flags,
    uint64_t *linear_address
);

dak_x86_address_space_status dak_x86_address_space_unmap(
    dak_x86_address_space *space,
    const dak_address_path *path
);

dak_x86_address_space_status dak_x86_address_space_protect(
    dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t flags
);


dak_x86_address_space_status dak_x86_address_space_resolve(
    const dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t *linear_address,
    uint64_t *physical_address,
    uint64_t *effective_flags
);

/* CR3 switch on the current CPU; the caller must serialize address-space use. */
dak_x86_address_space_status dak_x86_address_space_activate(
    dak_x86_address_space *space
);

/* An active space cannot be destroyed. Data frames and private page tables are released. */
dak_x86_address_space_status dak_x86_address_space_destroy(
    dak_x86_address_space *space
);

#ifdef __cplusplus
}
#endif

#endif
