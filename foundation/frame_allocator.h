#ifndef DAK_FRAME_ALLOCATOR_H
#define DAK_FRAME_ALLOCATOR_H

#include <stdint.h>
#include "boot_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Legacy default used by dakos_frame_allocator_init(); x86-64 Stage-1 profile. */
#define DAK_FRAME_PAGE_SIZE 4096u
#define DAK_FRAME_ALLOCATOR_MAX_RANGES (DAK_BOOT_MAX_MEMORY_REGIONS * 2u)
#define DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS (DAK_BOOT_MAX_MEMORY_REGIONS * 4u)

typedef struct dakos_frame_range {
    uint64_t next;
    uint64_t end;
} dakos_frame_range;

typedef struct dakos_frame_allocation {
    uint64_t base;
    uint64_t page_count;
} dakos_frame_allocation;

/*
 * Single-core bootstrap allocator. All addresses are physical and ranges are
 * half-open [begin, end). The bounded allocation ledger permits exact release
 * and rejects foreign or duplicate frees without dynamic allocation.
 */
typedef struct dakos_frame_allocator {
    uint32_t range_count;
    uint32_t active_range;
    uint32_t allocation_count;
    uint32_t reserved;
    uint64_t total_pages;
    uint64_t free_pages;
    uint64_t allocated_pages;
    uint64_t reserved_pages;
    uint64_t managed_pages;
    uint64_t page_size;
    dakos_frame_range ranges[DAK_FRAME_ALLOCATOR_MAX_RANGES];
    dakos_frame_allocation allocations[DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS];
} dakos_frame_allocator;

typedef enum dakos_frame_allocator_status {
    DAK_FRAME_ALLOCATOR_OK = 0,
    DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT = 1,
    DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP = 2,
    DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY = 3,
    DAK_FRAME_ALLOCATOR_EXHAUSTED = 4,
    DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED = 5,
    DAK_FRAME_ALLOCATOR_INVALID_FREE = 6
} dakos_frame_allocator_status;


/* Canonical DAK names; the lowercase dakos API remains as a source-compatible adapter. */
typedef dakos_frame_range DAK_frame_range;
typedef dakos_frame_allocation DAK_frame_allocation;
typedef dakos_frame_allocator DAK_frame_allocator;
typedef dakos_frame_allocator_status DAK_frame_allocator_status;

typedef dakos_frame_allocator_status duckos_frame_allocator_status;
typedef dakos_frame_allocator duckos_frame_allocator;
#define DUCKOS_FRAME_ALLOCATOR_OK DAK_FRAME_ALLOCATOR_OK
#define DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT
#define DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP
#define DUCKOS_FRAME_ALLOCATOR_NO_USABLE_MEMORY DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY
#define DUCKOS_FRAME_ALLOCATOR_EXHAUSTED DAK_FRAME_ALLOCATOR_EXHAUSTED
#define DUCKOS_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED
#define DUCKOS_FRAME_ALLOCATOR_INVALID_FREE DAK_FRAME_ALLOCATOR_INVALID_FREE

/*
 * Builds the allocator transactionally from a sorted, non-overlapping memory
 * map. total_pages is the initial allocatable capacity. reserved_pages counts
 * all complete RAM pages not available to the allocator, including firmware
 * regions and usable pages excluded by min_address. managed_pages is exactly
 * total_pages + reserved_pages. MMIO and BAD regions are not RAM.
 */
dakos_frame_allocator_status dakos_frame_allocator_init(
    dakos_frame_allocator *allocator,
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
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t page_size
);

/* Exact conservation: free + allocated + reserved == managed. */
int dakos_frame_allocator_accounting_valid(
    const dakos_frame_allocator *allocator
);
int duckos_frame_allocator_accounting_valid(
    const dakos_frame_allocator *allocator
);

/* Returns one physical page aligned to allocator->page_size. */
dakos_frame_allocator_status dakos_frame_allocator_allocate(
    dakos_frame_allocator *allocator,
    uint64_t *physical_address
);

/* Allocates a bounded contiguous run below an exclusive physical-address limit. */
dakos_frame_allocator_status dakos_frame_allocator_allocate_contiguous_below(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t max_address,
    uint64_t *physical_address
);

/* Convenience allocator for devices limited to 32-bit DMA addresses. */
dakos_frame_allocator_status dakos_frame_allocator_allocate_dma32(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
);

/* Allocates a bounded, contiguous run with power-of-two page alignment. */
dakos_frame_allocator_status dakos_frame_allocator_allocate_contiguous(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
);

/* Frees an exact subrange of a previously allocated extent. */
dakos_frame_allocator_status dakos_frame_allocator_free(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);

/* Compatibility synonym for free(). */
dakos_frame_allocator_status dakos_frame_allocator_release(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);

/* Legacy DuckOS names are thin wrappers over the canonical dakos API. */
duckos_frame_allocator_status duckos_frame_allocator_allocate(
    duckos_frame_allocator *allocator,
    uint64_t *physical_address
);
duckos_frame_allocator_status duckos_frame_allocator_allocate_contiguous(
    duckos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
);
duckos_frame_allocator_status duckos_frame_allocator_free(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);
duckos_frame_allocator_status duckos_frame_allocator_release(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
);


/* Canonical DAK-prefixed API. */
DAK_frame_allocator_status DAK_frame_allocator_init(
    DAK_frame_allocator *allocator,
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address
);
DAK_frame_allocator_status DAK_frame_allocator_init_with_page_size(
    DAK_frame_allocator *allocator,
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t page_size
);
int DAK_frame_allocator_accounting_valid(const DAK_frame_allocator *allocator);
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
