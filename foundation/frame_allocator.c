#include "frame_allocator.h"

#include "invariants.h"

#include <stdint.h>

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 0;
    *result = left + right;
    return 1;
}

static int align_up_page(uint64_t value, uint64_t *aligned) {
    const uint64_t mask = (uint64_t)DAK_FRAME_PAGE_SIZE - 1u;
    if (aligned == NULL || value > UINT64_MAX - mask) return 0;
    *aligned = (value + mask) & ~mask;
    return 1;
}

static int region_end(const dak_memory_region *region, uint64_t *end) {
    if (region == NULL || end == NULL || region->length == 0u ||
        region->base > UINT64_MAX - region->length) {
        return 0;
    }
    *bytes = extent->page_count * DUCKOS_FRAME_PAGE_SIZE;
    return 1;
}

dak_frame_allocator_status dak_frame_allocator_init(
    dak_frame_allocator *allocator,
    const dak_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t hhdm_offset
) {
    uint64_t previous_end = 0u;
    duckos_frame_allocator next = {0};

    if (allocator == NULL || regions == NULL || region_count == 0u ||
        region_count > DAK_BOOT_MAX_MEMORY_REGIONS) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }

    allocator->range_count = 0u;
    allocator->active_range = 0u;
    allocator->total_pages = 0u;
    allocator->allocated_pages = 0u;
    for (uint32_t index = 0u; index < DAK_FRAME_ALLOCATOR_MAX_RANGES; ++index) {
        allocator->ranges[index].next = 0u;
        allocator->ranges[index].end = 0u;
    }

    for (uint32_t index = 0u; index < region_count; ++index) {
        const dak_memory_region *region = &regions[index];
        uint64_t end;
        uint64_t whole_pages = 0u;

        if (region->type < (uint32_t)DAK_MEMORY_USABLE ||
            region->type > (uint32_t)DAK_MEMORY_BAD ||
            !region_end(region, &end) ||
            (index != 0u && region->base < previous_end)) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
        previous_end = region_end;

        if (region->type != (uint32_t)DAK_MEMORY_USABLE) continue;

        uint64_t begin = region->base > min_address ? region->base : min_address;
        if (!align_up_page(begin, &begin)) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
        const uint64_t aligned_end = end & ~((uint64_t)DAK_FRAME_PAGE_SIZE - 1u);
        if (begin >= aligned_end) continue;

        const uint64_t pages = (aligned_end - begin) / DAK_FRAME_PAGE_SIZE;
        if (allocator->total_pages > UINT64_MAX - pages ||
            allocator->range_count >= DAK_FRAME_ALLOCATOR_MAX_RANGES) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }

        dak_frame_range *range = &allocator->ranges[allocator->range_count++];
        range->next = begin;
        range->end = aligned_end;
        allocator->total_pages += pages;
    }

    return allocator->total_pages != 0u ?
        DAK_FRAME_ALLOCATOR_OK : DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY;
}

dak_frame_allocator_status dak_frame_allocator_allocate(
    dak_frame_allocator *allocator,
    uint64_t *physical_address
) {
    if (allocator == NULL || physical_address == NULL) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }

    while (allocator->active_range < allocator->range_count) {
        dak_frame_range *range = &allocator->ranges[allocator->active_range];
        if (range->end >= DAK_FRAME_PAGE_SIZE &&
            range->next <= range->end - DAK_FRAME_PAGE_SIZE) {
            *physical_address = range->next;
            range->next += DAK_FRAME_PAGE_SIZE;
            ++allocator->allocated_pages;
            return DAK_FRAME_ALLOCATOR_OK;
        }
        ++next.active_range;
    }

    return DAK_FRAME_ALLOCATOR_EXHAUSTED;
}


duckos_frame_allocator_status duckos_frame_allocator_release(
    duckos_frame_allocator *allocator,
    uint64_t physical_address
) {
    if (allocator == NULL ||
        (physical_address & ((uint64_t)DUCKOS_FRAME_PAGE_SIZE - 1u)) != 0u) {
        return DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }
    if (allocator->allocated_pages == 0u) {
        return DUCKOS_FRAME_ALLOCATOR_INVALID_FREE;
    }

    int was_allocated = 0;
    for (uint32_t index = 0u; index < allocator->range_count; ++index) {
        const duckos_frame_range *range = &allocator->ranges[index];
        if (physical_address >= range->start && physical_address < range->next) {
            was_allocated = 1;
            break;
        }
    }
    if (was_allocated == 0) return DUCKOS_FRAME_ALLOCATOR_INVALID_FREE;

    for (uint32_t index = 0u; index < allocator->free_count; ++index) {
        if (allocator->free_pages[index] == physical_address) {
            return DUCKOS_FRAME_ALLOCATOR_INVALID_FREE;
        }
    }
    if (allocator->free_count >= DUCKOS_FRAME_ALLOCATOR_FREE_CAPACITY) {
        return DUCKOS_FRAME_ALLOCATOR_FREE_LIST_FULL;
    }

    allocator->free_pages[allocator->free_count++] = physical_address;
    --allocator->allocated_pages;
    return DUCKOS_FRAME_ALLOCATOR_OK;
}
