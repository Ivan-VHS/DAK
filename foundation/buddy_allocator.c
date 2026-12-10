#include "buddy_allocator.h"

#include <stddef.h>
#include <stdint.h>

static int is_power_of_two(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static uint8_t highest_order(uint32_t value) {
    uint8_t order = 0u;
    while (value > 1u) {
        value >>= 1u;
        ++order;
    }
    return order;
}

static void buddy_lock(dakos_buddy_allocator *allocator) {
    while (atomic_exchange_explicit(&allocator->lock_word, 1u, memory_order_acquire) != 0u) {
#if defined(__x86_64__) || defined(__i386__)
        __asm__ volatile ("pause");
#else
        atomic_signal_fence(memory_order_seq_cst);
#endif
    }
}

static void buddy_unlock(dakos_buddy_allocator *allocator) {
    atomic_store_explicit(&allocator->lock_word, 0u, memory_order_release);
}

static uint32_t blocks_at_order(const dakos_buddy_allocator *allocator, uint8_t order) {
    return allocator->page_count >> order;
}

static int free_bit_is_set(
    const dakos_buddy_allocator *allocator,
    uint8_t order,
    uint32_t index
) {
    const uint32_t word = index >> 6u;
    const uint32_t bit = index & 63u;
    return (allocator->free_bitmap[order][word] & (UINT64_C(1) << bit)) != 0u;
}

static void free_bit_set(dakos_buddy_allocator *allocator, uint8_t order, uint32_t index) {
    const uint32_t word = index >> 6u;
    const uint32_t bit = index & 63u;
    allocator->free_bitmap[order][word] |= UINT64_C(1) << bit;
}

static void free_bit_clear(dakos_buddy_allocator *allocator, uint8_t order, uint32_t index) {
    const uint32_t word = index >> 6u;
    const uint32_t bit = index & 63u;
    allocator->free_bitmap[order][word] &= ~(UINT64_C(1) << bit);
}

static int find_free_block(
    const dakos_buddy_allocator *allocator,
    uint8_t order,
    uint32_t *index_out
) {
    if (index_out == NULL) return 0;
    const uint32_t count = blocks_at_order(allocator, order);
    for (uint32_t index = 0u; index < count; ++index) {
        if (free_bit_is_set(allocator, order, index)) {
            *index_out = index;
            return 1;
        }
    }
    return 0;
}

dakos_buddy_status dakos_buddy_init(
    dakos_buddy_allocator *allocator,
    uint64_t base_physical,
    uintptr_t base_virtual,
    uint32_t page_count
) {
    if (allocator == NULL || !is_power_of_two(page_count) ||
        page_count > DAK_BUDDY_MAX_PAGES ||
        (base_physical & (DAK_BUDDY_PAGE_SIZE - 1u)) != 0u ||
        (base_virtual & (uintptr_t)(DAK_BUDDY_PAGE_SIZE - 1u)) != 0u) {
        return DAK_BUDDY_INVALID_ARGUMENT;
    }

    const uint64_t arena_bytes =
        (uint64_t)page_count * (uint64_t)DAK_BUDDY_PAGE_SIZE;
    if (base_physical > UINT64_MAX - arena_bytes ||
        base_virtual > UINTPTR_MAX - (uintptr_t)arena_bytes ||
        (base_physical & (arena_bytes - 1u)) != 0u) {
        return DAK_BUDDY_INVALID_RANGE;
    }

    uint8_t *storage = (uint8_t *)allocator;
    for (size_t index = 0u; index < sizeof(*allocator); ++index) {
        storage[index] = 0u;
    }
    atomic_init(&allocator->lock_word, 0u);

    allocator->base_physical = base_physical;
    allocator->base_virtual = base_virtual;
    allocator->page_count = page_count;
    allocator->free_pages = page_count;
    allocator->max_order = highest_order(page_count);
    allocator->initialized = 1u;
    free_bit_set(allocator, allocator->max_order, 0u);
    return DAK_BUDDY_OK;
}

dakos_buddy_status dakos_buddy_allocate(
    dakos_buddy_allocator *allocator,
    uint8_t order,
    uint64_t *physical_address,
    uintptr_t *virtual_address
) {
    if (physical_address != NULL) *physical_address = 0u;
    if (virtual_address != NULL) *virtual_address = (uintptr_t)0u;
    if (allocator == NULL || physical_address == NULL ||
        virtual_address == NULL || allocator->initialized == 0u ||
        order > allocator->max_order) {
        return DAK_BUDDY_INVALID_ARGUMENT;
    }

    buddy_lock(allocator);
    uint8_t found_order = order;
    uint32_t found_index = 0u;
    while (found_order <= allocator->max_order &&
           !find_free_block(allocator, found_order, &found_index)) {
        ++found_order;
    }

    if (found_order > allocator->max_order) {
        buddy_unlock(allocator);
        return DAK_BUDDY_OUT_OF_MEMORY;
    }

    /* Validate the eventual leftmost child before changing any bitmap bits. */
    const uint32_t final_index = found_index << (found_order - order);
    const uint32_t first_page = final_index << order;
    const uint32_t allocated_pages = UINT32_C(1) << order;
    if (first_page >= allocator->page_count ||
        allocated_pages > allocator->page_count - first_page ||
        allocator->allocation_order[first_page] != 0u ||
        allocator->free_pages < allocated_pages) {
        buddy_unlock(allocator);
        return DAK_BUDDY_CORRUPT;
    }

    free_bit_clear(allocator, found_order, found_index);
    while (found_order > order) {
        --found_order;
        found_index *= 2u;
        free_bit_set(allocator, found_order, found_index + 1u);
    }

    allocator->allocation_order[first_page] = (uint8_t)(order + 1u);
    allocator->free_pages -= allocated_pages;
    allocator->allocated_pages += allocated_pages;
    *physical_address = allocator->base_physical +
        (uint64_t)first_page * (uint64_t)DAK_BUDDY_PAGE_SIZE;
    *virtual_address = allocator->base_virtual +
        (uintptr_t)first_page * (uintptr_t)DAK_BUDDY_PAGE_SIZE;
    buddy_unlock(allocator);
    return DAK_BUDDY_OK;
}

dakos_buddy_status dakos_buddy_free(
    dakos_buddy_allocator *allocator,
    uint64_t physical_address
) {
    if (allocator == NULL || allocator->initialized == 0u ||
        physical_address < allocator->base_physical) {
        return DAK_BUDDY_INVALID_ARGUMENT;
    }

    const uint64_t offset = physical_address - allocator->base_physical;
    const uint64_t arena_bytes =
        (uint64_t)allocator->page_count * (uint64_t)DAK_BUDDY_PAGE_SIZE;
    if (offset >= arena_bytes ||
        (offset & ((uint64_t)DAK_BUDDY_PAGE_SIZE - 1u)) != 0u) {
        return DAK_BUDDY_INVALID_RANGE;
    }

    const uint32_t first_page = (uint32_t)(offset / DAK_BUDDY_PAGE_SIZE);
    buddy_lock(allocator);
    const uint8_t encoded_order = allocator->allocation_order[first_page];
    if (encoded_order == 0u) {
        buddy_unlock(allocator);
        return DAK_BUDDY_INVALID_FREE;
    }

    const uint8_t order = (uint8_t)(encoded_order - 1u);
    if (order > allocator->max_order) {
        buddy_unlock(allocator);
        return DAK_BUDDY_CORRUPT;
    }
    const uint32_t pages = UINT32_C(1) << order;
    if ((first_page & (pages - 1u)) != 0u ||
        pages > allocator->page_count - first_page ||
        allocator->allocated_pages < pages ||
        allocator->free_pages > allocator->page_count - pages) {
        buddy_unlock(allocator);
        return DAK_BUDDY_CORRUPT;
    }

    allocator->allocation_order[first_page] = 0u;
    allocator->allocated_pages -= pages;
    allocator->free_pages += pages;

    uint32_t block_index = first_page >> order;
    uint8_t merge_order = order;
    while (merge_order < allocator->max_order) {
        const uint32_t sibling_index = block_index ^ 1u;
        if (!free_bit_is_set(allocator, merge_order, sibling_index)) break;
        free_bit_clear(allocator, merge_order, sibling_index);
        block_index >>= 1u;
        ++merge_order;
    }

    if (free_bit_is_set(allocator, merge_order, block_index)) {
        buddy_unlock(allocator);
        return DAK_BUDDY_CORRUPT;
    }
    free_bit_set(allocator, merge_order, block_index);
    buddy_unlock(allocator);
    return DAK_BUDDY_OK;
}

int dakos_buddy_accounting_valid(const dakos_buddy_allocator *allocator) {
    if (allocator == NULL || allocator->initialized == 0u ||
        allocator->page_count == 0u ||
        allocator->page_count > DAK_BUDDY_MAX_PAGES ||
        allocator->max_order != highest_order(allocator->page_count)) {
        return 0;
    }

    uint64_t free_pages = 0u;
    uint64_t allocated_pages = 0u;
    for (uint8_t order = 0u; order <= allocator->max_order; ++order) {
        const uint32_t count = blocks_at_order(allocator, order);
        for (uint32_t index = 0u; index < count; ++index) {
            if (free_bit_is_set(allocator, order, index)) {
                free_pages += UINT64_C(1) << order;
            }
        }
    }

    for (uint32_t page = 0u; page < allocator->page_count; ++page) {
        const uint8_t encoded_order = allocator->allocation_order[page];
        if (encoded_order == 0u) continue;
        const uint8_t order = (uint8_t)(encoded_order - 1u);
        if (order > allocator->max_order) return 0;
        const uint32_t pages = UINT32_C(1) << order;
        if ((page & (pages - 1u)) != 0u ||
            pages > allocator->page_count - page) return 0;
        allocated_pages += pages;
    }

    return free_pages == allocator->free_pages &&
        allocated_pages == allocator->allocated_pages &&
        free_pages + allocated_pages == allocator->page_count;
}

const char *dakos_buddy_status_name(dakos_buddy_status status) {
    switch (status) {
    case DAK_BUDDY_OK: return "ok";
    case DAK_BUDDY_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_BUDDY_INVALID_RANGE: return "invalid-range";
    case DAK_BUDDY_OUT_OF_MEMORY: return "out-of-memory";
    case DAK_BUDDY_INVALID_FREE: return "invalid-free";
    case DAK_BUDDY_CORRUPT: return "corrupt";
    default: return "unknown";
    }
}
