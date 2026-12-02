#include "frame_allocator.h"

#include <stddef.h>
#include <stdint.h>

typedef struct duckos_frame_extent {
    uint64_t page_count;
    uint64_t next_phys;
} duckos_frame_extent;

_Static_assert(sizeof(duckos_frame_extent) <= DUCKOS_FRAME_PAGE_SIZE,
    "free-extent metadata must fit inside one physical page");

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 0;
    *result = left + right;
    return 1;
}

static int align_up(uint64_t value, uint64_t alignment, uint64_t *result) {
    uint64_t remainder;
    if (alignment == 0u || result == NULL) return 0;
    remainder = value % alignment;
    if (remainder == 0u) {
        *result = value;
        return 1;
    }
    return add_u64(value, alignment - remainder, result);
}

static duckos_frame_extent *extent_at(
    const duckos_frame_allocator *allocator,
    uint64_t physical_address
) {
    uint64_t virtual_address;
    if (allocator == NULL ||
        (physical_address & (DUCKOS_FRAME_PAGE_SIZE - 1u)) != 0u ||
        !add_u64(allocator->hhdm_offset, physical_address, &virtual_address) ||
        virtual_address > (uint64_t)UINTPTR_MAX) {
        return NULL;
    }
    return (duckos_frame_extent *)(uintptr_t)virtual_address;
}

static int extent_size_bytes(const duckos_frame_extent *extent, uint64_t *bytes) {
    if (extent == NULL || bytes == NULL || extent->page_count == 0u ||
        extent->page_count > UINT64_MAX / DUCKOS_FRAME_PAGE_SIZE) {
        return 0;
    }
    *bytes = extent->page_count * DUCKOS_FRAME_PAGE_SIZE;
    return 1;
}

static int managed_range_contains(
    const duckos_frame_allocator *allocator,
    uint64_t base,
    uint64_t end
) {
    if (allocator == NULL || base >= end) return 0;
    for (uint32_t index = 0u; index < allocator->range_count; ++index) {
        const duckos_frame_managed_range *range = &allocator->ranges[index];
        if (base >= range->base && end <= range->end) return 1;
    }
    return 0;
}

static void write_extent(
    const duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count,
    uint64_t next_phys
) {
    duckos_frame_extent *extent = extent_at(allocator, physical_address);
    extent->page_count = page_count;
    extent->next_phys = next_phys;
}

duckos_frame_allocator_status duckos_frame_allocator_init(
    duckos_frame_allocator *allocator,
    const duckos_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t hhdm_offset
) {
    uint64_t previous_end = 0u;
    uint64_t tail_phys = 0u;

    if (allocator == NULL || regions == NULL || region_count == 0u ||
        region_count > DUCKOS_BOOT_MAX_MEMORY_REGIONS) {
        return DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT;

    allocator->hhdm_offset = hhdm_offset;
    allocator->free_head_phys = 0u;
    allocator->total_pages = 0u;
    allocator->free_pages = 0u;
    allocator->allocated_pages = 0u;
    allocator->free_count = 0u;
    allocator->reserved = 0u;
    for (uint32_t index = 0u; index < DUCKOS_FRAME_ALLOCATOR_MAX_RANGES; ++index) {
        allocator->ranges[index].start = 0u;
        allocator->ranges[index].next = 0u;
        allocator->ranges[index].end = 0u;
    }

    for (uint32_t index = 0u; index < region_count; ++index) {
        const duckos_memory_region *region = &regions[index];
        uint64_t region_end;

        if (region->type < (uint32_t)DUCKOS_MEMORY_USABLE ||
            region->type > (uint32_t)DUCKOS_MEMORY_BAD ||
            region->length == 0u ||
            !add_u64(region->base, region->length, &region_end) ||
            (index != 0u && region->base < previous_end)) {
            return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
        previous_end = region_end;

        uint64_t base;
        if (!align_up(region->base > min_address ? region->base : min_address,
                      DUCKOS_FRAME_PAGE_SIZE, &base)) return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        const uint64_t aligned_end = end & ~(DUCKOS_FRAME_PAGE_SIZE - 1u);
        if (base >= aligned_end) continue;
        const uint64_t pages = (aligned_end - base) / DUCKOS_FRAME_PAGE_SIZE;
        if (allocator->total_pages > UINT64_MAX - pages) return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;

        uint64_t begin = region->base > min_address ? region->base : min_address;
        uint64_t end = region_end & ~((uint64_t)DUCKOS_FRAME_PAGE_SIZE - 1u);
        if (!align_up(begin, DUCKOS_FRAME_PAGE_SIZE, &begin)) {
            return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
        if (begin >= end) continue;

        uint64_t mapped_end;
        if (!add_u64(hhdm_offset, end - 1u, &mapped_end) ||
            mapped_end > (uint64_t)UINTPTR_MAX) {
            return DUCKOS_FRAME_ALLOCATOR_ADDRESS_ERROR;
        }

        if (allocator->range_count != 0u) {
            duckos_frame_managed_range *previous =
                &allocator->ranges[allocator->range_count - 1u];
            if (previous->end == begin) {
                previous->end = end;
                const uint64_t extra_pages = (end - begin) / DUCKOS_FRAME_PAGE_SIZE;
                if (allocator->total_pages > UINT64_MAX - extra_pages) {
                    return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
                }
                allocator->total_pages += extra_pages;
                allocator->free_pages += extra_pages;
                duckos_frame_extent *tail = extent_at(allocator, tail_phys);
                if (tail == NULL || tail->page_count > UINT64_MAX - extra_pages) {
                    return DUCKOS_FRAME_ALLOCATOR_ADDRESS_ERROR;
                }
                tail->page_count += extra_pages;
                continue;
            }
        }

        if (allocator->range_count >= DUCKOS_FRAME_ALLOCATOR_MAX_RANGES) {
            return DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }

        duckos_frame_range *range = &allocator->ranges[allocator->range_count++];
        range->start = begin;
        range->next = begin;
        range->end = aligned_end;
        allocator->total_pages += pages;
        allocator->free_pages += pages;

        write_extent(allocator, begin, pages, 0u);
        if (allocator->free_head_phys == 0u) {
            allocator->free_head_phys = begin;
        } else {
            duckos_frame_extent *tail = extent_at(allocator, tail_phys);
            if (tail == NULL) return DUCKOS_FRAME_ALLOCATOR_ADDRESS_ERROR;
            tail->next_phys = begin;
        }
        tail_phys = begin;
    }

    if (allocator->total_pages == 0u) return DUCKOS_FRAME_ALLOCATOR_NO_USABLE_MEMORY;
    allocator->free_pages = allocator->total_pages;
    return DUCKOS_FRAME_ALLOCATOR_OK;
}

duckos_frame_allocator_status duckos_frame_allocator_allocate_contiguous(
    duckos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    if (!allocator || !physical_address || page_count == 0u) return DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    if (!power_of_two(alignment_pages) || alignment_pages > UINT64_MAX / DUCKOS_FRAME_PAGE_SIZE)
        return DUCKOS_FRAME_ALLOCATOR_INVALID_ALIGNMENT;
    if (page_count > UINT64_MAX / DUCKOS_FRAME_PAGE_SIZE) return DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    if (allocator->free_pages > allocator->total_pages ||
        allocator->allocated_pages != allocator->total_pages - allocator->free_pages ||
        allocator->free_range_count > DUCKOS_FRAME_ALLOCATOR_MAX_RANGES ||
        allocator->allocated_range_count > DUCKOS_FRAME_ALLOCATOR_MAX_ALLOCATED_RANGES)
        return DUCKOS_FRAME_ALLOCATOR_CORRUPT_STATE;
    if (page_count > allocator->free_pages) return DUCKOS_FRAME_ALLOCATOR_EXHAUSTED;

    if (allocator->free_count != 0u) {
        *physical_address = allocator->free_pages[--allocator->free_count];
        ++allocator->allocated_pages;
        return DUCKOS_FRAME_ALLOCATOR_OK;
    }

    while (allocator->active_range < allocator->range_count) {
        duckos_frame_range *range = &allocator->ranges[allocator->active_range];
        if (range->end >= DUCKOS_FRAME_PAGE_SIZE &&
            range->next <= range->end - DUCKOS_FRAME_PAGE_SIZE) {
            *physical_address = range->next;
            range->next += DUCKOS_FRAME_PAGE_SIZE;
            ++allocator->allocated_pages;
            return DUCKOS_FRAME_ALLOCATOR_OK;
        }
        ++allocator->active_range;
    }

        const uint64_t old_end = free_range->end;
        const int keep_left = free_range->base < base;
        const int keep_right = end < old_end;
        if (keep_left && keep_right && allocator->free_range_count >= DUCKOS_FRAME_ALLOCATOR_MAX_RANGES)
            return DUCKOS_FRAME_ALLOCATOR_METADATA_EXHAUSTED;
        if (keep_left && keep_right) {
            for (uint32_t j = allocator->free_range_count; j > i + 1u; --j)
                allocator->free_ranges[j] = allocator->free_ranges[j - 1u];
            allocator->free_ranges[i].end = base;
            allocator->free_ranges[i + 1u].base = end;
            allocator->free_ranges[i + 1u].end = old_end;
            ++allocator->free_range_count;
        } else if (keep_left) free_range->end = base;
        else if (keep_right) free_range->base = end;
        else erase(allocator->free_ranges, &allocator->free_range_count, i);

        insert_range(allocator->allocated_ranges, &allocator->allocated_range_count,
                     alloc_at, base, end, alloc_left, alloc_right);
        allocator->free_pages -= page_count;
        allocator->allocated_pages += page_count;
        *physical_address = base;
        return DUCKOS_FRAME_ALLOCATOR_OK;
    }
    return DUCKOS_FRAME_ALLOCATOR_EXHAUSTED;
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
