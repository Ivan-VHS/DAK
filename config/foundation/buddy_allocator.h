#ifndef DAK_BUDDY_ALLOCATOR_H
#define DAK_BUDDY_ALLOCATOR_H

#include <stdatomic.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BUDDY_PAGE_SIZE 4096u
#define DAK_BUDDY_MAX_ORDER 12u
#define DAK_BUDDY_MAX_PAGES (1u << DAK_BUDDY_MAX_ORDER)
#define DAK_BUDDY_BITMAP_WORDS (DAK_BUDDY_MAX_PAGES / 64u)

typedef enum dakos_buddy_status {
    DAK_BUDDY_OK = 0,
    DAK_BUDDY_INVALID_ARGUMENT,
    DAK_BUDDY_INVALID_RANGE,
    DAK_BUDDY_OUT_OF_MEMORY,
    DAK_BUDDY_INVALID_FREE,
    DAK_BUDDY_CORRUPT
} dakos_buddy_status;

/*
 * Bounded power-of-two arena. Each order has a free-block bitmap; the head
 * page of each live allocation stores its order plus one. Metadata is external
 * to the arena, so initialization never overwrites managed memory.
 *
 * The spin guard serializes ordinary callers. It is not NMI-safe; interrupt
 * paths must not call this allocator until IRQ-save/per-CPU locking is added.
 */
typedef struct dakos_buddy_allocator {
    uint64_t base_physical;
    uintptr_t base_virtual;
    uint32_t page_count;
    uint32_t free_pages;
    uint32_t allocated_pages;
    uint8_t max_order;
    uint8_t initialized;
    uint8_t reserved[2];
    atomic_uint lock_word;
    uint64_t free_bitmap[DAK_BUDDY_MAX_ORDER + 1u][DAK_BUDDY_BITMAP_WORDS];
    uint8_t allocation_order[DAK_BUDDY_MAX_PAGES];
} dakos_buddy_allocator;

dakos_buddy_status dakos_buddy_init(
    dakos_buddy_allocator *allocator,
    uint64_t base_physical,
    uintptr_t base_virtual,
    uint32_t page_count
);

dakos_buddy_status dakos_buddy_allocate(
    dakos_buddy_allocator *allocator,
    uint8_t order,
    uint64_t *physical_address,
    uintptr_t *virtual_address
);

dakos_buddy_status dakos_buddy_free(
    dakos_buddy_allocator *allocator,
    uint64_t physical_address
);

/* Diagnostic conservation check; use while allocations are quiescent. */
int dakos_buddy_accounting_valid(const dakos_buddy_allocator *allocator);

const char *dakos_buddy_status_name(dakos_buddy_status status);

#ifdef __cplusplus
}
#endif

#endif
