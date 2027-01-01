#ifndef DAK_FRAME_ALLOCATOR_H
#define DAK_FRAME_ALLOCATOR_H

#include <stdint.h>
#include "boot_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Legacy default used by dakos_frame_allocator_init(); x86-64 Stage-1 profile. */
#define DAK_FRAME_PAGE_SIZE 4096u
#define DAK_FRAME_ALLOCATOR_MAX_RANGES DAK_BOOT_MAX_MEMORY_REGIONS

typedef struct DAK_frame_range {
    uint64_t next;
    uint64_t end;
} DAK_frame_range;

typedef struct DAK_frame_allocator {
    uint32_t range_count;
    uint32_t active_range;
    uint64_t total_pages;
    uint64_t allocated_pages;
    uint64_t reserved_pages;
    uint64_t managed_pages;
    DAK_frame_range ranges[DAK_FRAME_ALLOCATOR_MAX_RANGES];
} DAK_frame_allocator;

typedef enum DAK_frame_allocator_status {
    DAK_FRAME_ALLOCATOR_OK = 0,
    DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT,
    DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP,
    DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY,
    DAK_FRAME_ALLOCATOR_EXHAUSTED,
    DAK_FRAME_ALLOCATOR_CORRUPT_STATE
} DAK_frame_allocator_status;

/*
 * Builds a single-core bootstrap frame allocator transactionally.
 * total_pages counts only allocatable complete 4 KiB pages.
 * reserved_pages counts complete RAM pages unavailable to this allocator,
 * including firmware memory and usable pages below min_address.
 * managed_pages is exactly total_pages + reserved_pages.
 * MMIO and BAD memory are not counted as managed RAM.
 */
DAK_frame_allocator_status DAK_frame_allocator_init(
    DAK_frame_allocator *allocator,
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address
);
/*
 * Architecture-aware initializer. page_size must be a non-zero power of two
 * reported as usable by the selected architecture/platform profile. The
 * allocator does not bake a page-size ceiling into its arithmetic. The legacy
 * initializer above remains a 4 KiB wrapper for the current x86-64 boot path.
 */
dakos_frame_allocator_status dakos_frame_allocator_init_with_page_size(
    dakos_frame_allocator *allocator,
    const dakos_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t page_size
);

/* Verify free + allocated + reserved == managed for complete physical pages. */
int DAK_frame_allocator_accounting_valid(
    const DAK_frame_allocator *allocator
);

/* Returns one aligned 4 KiB physical page. Pages are never returned twice. */
DAK_frame_allocator_status DAK_frame_allocator_allocate(
    DAK_frame_allocator *allocator,
    uint64_t *physical_address
);
DAK_frame_allocator_status DAK_frame_allocator_allocate_contiguous(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
);
DAK_frame_allocator_status DAK_frame_allocator_allocate_contiguous_below(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t max_address,
    uint64_t *physical_address
);
DAK_frame_allocator_status DAK_frame_allocator_allocate_dma32(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
);
DAK_frame_allocator_status DAK_frame_allocator_free(
    DAK_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);
DAK_frame_allocator_status DAK_frame_allocator_release(
    DAK_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);

#ifdef __cplusplus
}
#endif

#endif
