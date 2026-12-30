#ifndef PYTYLIKI_X86_64_MMU_CONTRACT_H
#define PYTYLIKI_X86_64_MMU_CONTRACT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_X86_64_MMU_ABI_VERSION UINT32_C(0x00010000)
#define PL_X86_64_PAGE_SHIFT 12u
#define PL_X86_64_PAGE_SIZE (UINT64_C(1) << PL_X86_64_PAGE_SHIFT)
#define PL_X86_64_PAGE_ENTRIES 512u
#define PL_X86_64_MAX_PAGING_LEVELS 5u

#define PL_X86_64_PTE_PRESENT (UINT64_C(1) << 0)
#define PL_X86_64_PTE_WRITABLE (UINT64_C(1) << 1)
#define PL_X86_64_PTE_USER (UINT64_C(1) << 2)
#define PL_X86_64_PTE_WRITE_THROUGH (UINT64_C(1) << 3)
#define PL_X86_64_PTE_CACHE_DISABLE (UINT64_C(1) << 4)
#define PL_X86_64_PTE_ACCESSED (UINT64_C(1) << 5)
#define PL_X86_64_PTE_DIRTY (UINT64_C(1) << 6)
#define PL_X86_64_PTE_LARGE (UINT64_C(1) << 7)
#define PL_X86_64_PTE_GLOBAL (UINT64_C(1) << 8)
#define PL_X86_64_PTE_NX (UINT64_C(1) << 63)

typedef enum pl_x86_64_status {
    PL_X86_64_OK = 0,
    PL_X86_64_INVALID_ARGUMENT,
    PL_X86_64_UNSUPPORTED,
    PL_X86_64_NONCANONICAL_ADDRESS,
    PL_X86_64_OUT_OF_RANGE,
    PL_X86_64_MISALIGNED,
    PL_X86_64_PERMISSION_DENIED,
    PL_X86_64_RESERVED_BITS,
    PL_X86_64_NOT_PRESENT
} pl_x86_64_status;

typedef enum pl_x86_64_mapping_flags {
    PL_X86_64_MAP_READ = UINT64_C(1) << 0,
    PL_X86_64_MAP_WRITE = UINT64_C(1) << 1,
    PL_X86_64_MAP_EXECUTE = UINT64_C(1) << 2,
    PL_X86_64_MAP_USER = UINT64_C(1) << 3,
    PL_X86_64_MAP_GLOBAL = UINT64_C(1) << 4,
    PL_X86_64_MAP_WRITE_THROUGH = UINT64_C(1) << 5,
    PL_X86_64_MAP_CACHE_DISABLE = UINT64_C(1) << 6
} pl_x86_64_mapping_flags;

#define PL_X86_64_MAP_KNOWN_FLAGS \
    (PL_X86_64_MAP_READ | PL_X86_64_MAP_WRITE | PL_X86_64_MAP_EXECUTE | \
     PL_X86_64_MAP_USER | PL_X86_64_MAP_GLOBAL | \
     PL_X86_64_MAP_WRITE_THROUGH | PL_X86_64_MAP_CACHE_DISABLE)

typedef struct pl_x86_64_mmu_target {
    uint32_t abi_version;
    uint32_t struct_size;
    uint8_t paging_levels;
    uint8_t physical_address_bits;
    uint8_t nx_enabled;
    uint8_t reserved[5];
} pl_x86_64_mmu_target;

/* Indices are ordered from the root level to the 4 KiB leaf level. */
typedef struct pl_x86_64_address_parts {
    uint16_t index[PL_X86_64_MAX_PAGING_LEVELS];
    uint16_t page_offset;
    uint8_t level_count;
    uint8_t reserved;
} pl_x86_64_address_parts;

typedef struct pl_x86_64_leaf_mapping {
    uint64_t physical_base;
    uint64_t page_size;
    uint64_t flags;
} pl_x86_64_leaf_mapping;

pl_x86_64_status pl_x86_64_mmu_target_validate(
    const pl_x86_64_mmu_target *target
);

int pl_x86_64_address_is_canonical(
    uint64_t address,
    uint8_t paging_levels
);

/* Validates a half-open virtual range. require_user rejects the upper half. */
pl_x86_64_status pl_x86_64_virtual_range_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    uint64_t size,
    int require_user
);

pl_x86_64_status pl_x86_64_physical_range_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    uint64_t size
);

pl_x86_64_status pl_x86_64_split_address(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    pl_x86_64_address_parts *parts
);

/* Validates a page-granular virtual-to-physical mapping before page-table writes. */
pl_x86_64_status pl_x86_64_mapping_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t virtual_base,
    uint64_t physical_base,
    uint64_t size,
    uint64_t flags
);

/* Decodes a present 4 KiB (leaf_level=1) or 2 MiB (leaf_level=2) x86 PTE. */
pl_x86_64_status pl_x86_64_pte_decode(
    const pl_x86_64_mmu_target *target,
    uint64_t entry,
    uint8_t leaf_level,
    pl_x86_64_leaf_mapping *mapping
);

const char *pl_x86_64_status_string(pl_x86_64_status status);

#ifdef __cplusplus
}
#endif

#endif
