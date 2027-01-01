#include "frame_allocator.h"

#include "invariants.h"

#include <stddef.h>

/*
 * Local overlap-safe byte move for the freestanding kernel build. All current
 * call sites move entries within one allocator-owned array; no libc is needed.
 */
static void *move_bytes(void *destination, const void *source, size_t length) {
    unsigned char *target = (unsigned char *)destination;
    const unsigned char *origin = (const unsigned char *)source;

    if (target < origin) {
        for (size_t index = 0U; index < length; ++index) {
            target[index] = origin[index];
        }
    } else if (target > origin) {
        while (length != 0U) {
            --length;
            target[length] = origin[length];
        }
    }

    return destination;
}

static void copy_bytes(void *destination, const void *source, size_t length) {
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;
    for (size_t index = 0u; index < length; ++index) {
        out[index] = in[index];
    }
}

static void move_bytes(void *destination, const void *source, size_t length) {
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;

    if (out == in || length == 0u) return;
    if ((uintptr_t)out < (uintptr_t)in) {
        for (size_t index = 0u; index < length; ++index) {
            out[index] = in[index];
        }
    } else {
        while (length != 0u) {
            --length;
            out[length] = in[length];
        }
    }
}


static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == NULL || left > UINT64_MAX - right) return 0;
    *result = left + right;
    return 1;
}

static int page_size_is_valid(uint64_t page_size) {
    return page_size != 0U &&
        (page_size & (page_size - UINT64_C(1))) == 0U;
}

static int multiply_pages(
    uint64_t pages,
    uint64_t page_size,
    uint64_t *bytes
) {
    if (bytes == NULL || !page_size_is_valid(page_size) ||
        pages > UINT64_MAX / page_size) {
        return 0;
    }
    *bytes = pages * page_size;
    return 1;
}

static int align_up(uint64_t value, uint64_t alignment, uint64_t *result) {
    uint64_t adjusted;
    if (result == NULL || alignment == 0u ||
        (alignment & (alignment - 1u)) != 0u ||
        !add_u64(value, alignment - 1u, &adjusted)) {
        return 0;
    }
    *result = adjusted & ~(alignment - 1u);
    return 1;
}

static int region_end(const dakos_memory_region *region, uint64_t *end) {
    if (region == NULL || end == NULL || region->length == 0u) return 0;
    return add_u64(region->base, region->length, end);
}

static int memory_type_is_ram(uint32_t type) {
    return type == (uint32_t)DAK_MEMORY_USABLE ||
        type == (uint32_t)DAK_MEMORY_RESERVED ||
        type == (uint32_t)DAK_MEMORY_ACPI_RECLAIMABLE ||
        type == (uint32_t)DAK_MEMORY_ACPI_NVS ||
        type == (uint32_t)DAK_MEMORY_RESERVED_MAPPED;
}

static int insert_free_range(
    dakos_frame_allocator *allocator,
    uint64_t begin,
    uint64_t end
) {
    uint32_t first = 0u;
    uint32_t last;
    uint32_t removed;
    uint64_t merged_begin = begin;
    uint64_t merged_end = end;

    if (allocator == NULL || begin >= end ||
        !page_size_is_valid(allocator->page_size) ||
        (begin % allocator->page_size) != 0u ||
        (end % allocator->page_size) != 0u) {
        return 0;
    }

    while (first < allocator->range_count &&
           allocator->ranges[first].end < merged_begin) {
        ++first;
    }

    last = first;
    while (last < allocator->range_count &&
           allocator->ranges[last].next <= merged_end) {
        if (allocator->ranges[last].end >= merged_begin) {
            if (allocator->ranges[last].next < merged_begin) {
                merged_begin = allocator->ranges[last].next;
            }
            if (allocator->ranges[last].end > merged_end) {
                merged_end = allocator->ranges[last].end;
            }
        }
        ++last;
    }

    removed = last - first;
    if (allocator->range_count - removed >= DAK_FRAME_ALLOCATOR_MAX_RANGES) {
        return 0;
    }

    move_bytes(
        &allocator->ranges[first + 1u],
        &allocator->ranges[last],
        (size_t)(allocator->range_count - last) * sizeof(allocator->ranges[0])
    );
    allocator->ranges[first].next = merged_begin;
    allocator->ranges[first].end = merged_end;
    allocator->range_count = allocator->range_count - removed + 1u;
    allocator->active_range = 0u;
    return 1;
}

static int allocation_end(
    const dakos_frame_allocator *allocator,
    const dakos_frame_allocation *allocation,
    uint64_t *end
) {
    uint64_t bytes;
    if (allocator == NULL || allocation == NULL ||
        !multiply_pages(allocation->page_count, allocator->page_size, &bytes)) {
        return 0;
    }
    return add_u64(allocation->base, bytes, end);
}

/*
 * Hot-path validation checks only bounded metadata. Full range/ledger
 * validation remains available through dakos_frame_allocator_accounting_valid
 * for initialization, diagnostics and tests.
 */
static int allocator_header_valid(const dakos_frame_allocator *allocator) {
    if (allocator == NULL ||
        allocator->range_count > DAK_FRAME_ALLOCATOR_MAX_RANGES ||
        allocator->allocation_count > DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS ||
        allocator->reserved != 0u ||
        allocator->active_range > allocator->range_count ||
        allocator->free_pages > allocator->total_pages ||
        allocator->allocated_pages > allocator->total_pages ||
        allocator->free_pages > UINT64_MAX - allocator->allocated_pages ||
        allocator->free_pages + allocator->allocated_pages != allocator->total_pages ||
        allocator->total_pages > allocator->managed_pages ||
        allocator->reserved_pages != allocator->managed_pages - allocator->total_pages) {
        return 0;
    }
    return 1;
}

/* Preflight the exact bounded-array capacity check used by insert_free_range. */
static int free_range_insertion_fits(
    const dakos_frame_allocator *allocator,
    uint64_t begin,
    uint64_t end
) {
    uint32_t first = 0u;
    uint32_t last;
    uint64_t merged_begin = begin;
    uint64_t merged_end = end;

    if (allocator == NULL || begin >= end ||
        !page_size_is_valid(allocator->page_size) ||
        (begin % allocator->page_size) != 0u ||
        (end % allocator->page_size) != 0u) {
        return 0;
    }

    while (first < allocator->range_count &&
           allocator->ranges[first].end < merged_begin) {
        ++first;
    }

    last = first;
    while (last < allocator->range_count &&
           allocator->ranges[last].next <= merged_end) {
        if (allocator->ranges[last].end >= merged_begin) {
            if (allocator->ranges[last].next < merged_begin)
                merged_begin = allocator->ranges[last].next;
            if (allocator->ranges[last].end > merged_end)
                merged_end = allocator->ranges[last].end;
        }
        ++last;
    }

    return allocator->range_count - (last - first) <
        DAK_FRAME_ALLOCATOR_MAX_RANGES;
}

static int insert_allocation(
    dakos_frame_allocator *allocator,
    uint64_t begin,
    uint64_t end
) {
    uint32_t first = 0u;
    uint32_t last;
    uint32_t removed;
    uint64_t merged_begin = begin;
    uint64_t merged_end = end;

    if (allocator == NULL || begin >= end) return 0;

    while (first < allocator->allocation_count) {
        uint64_t current_end;
        if (!allocation_end(allocator, &allocator->allocations[first], &current_end)) {
            return 0;
        }
        if (current_end >= merged_begin) break;
        ++first;
    }

    last = first;
    while (last < allocator->allocation_count &&
           allocator->allocations[last].base <= merged_end) {
        uint64_t current_end;
        if (!allocation_end(allocator, &allocator->allocations[last], &current_end)) {
            return 0;
        }
        if (current_end < merged_begin) {
            ++last;
            continue;
        }
        if (allocator->allocations[last].base < merged_begin) {
            merged_begin = allocator->allocations[last].base;
        }
        if (current_end > merged_end) merged_end = current_end;
        ++last;
    }

    removed = last - first;
    if (allocator->allocation_count - removed >=
        DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS) {
        return 0;
    }

    move_bytes(
        &allocator->allocations[first + 1u],
        &allocator->allocations[last],
        (size_t)(allocator->allocation_count - last) *
            sizeof(allocator->allocations[0])
    );
    allocator->allocations[first].base = merged_begin;
    allocator->allocations[first].page_count =
        (merged_end - merged_begin) / allocator->page_size;
    allocator->allocation_count =
        allocator->allocation_count - removed + 1u;
    return 1;
}

static void erase_free_range(dakos_frame_allocator *allocator, uint32_t index) {
    if (allocator == NULL || index >= allocator->range_count) return;
    move_bytes(
        &allocator->ranges[index],
        &allocator->ranges[index + 1u],
        (size_t)(allocator->range_count - index - 1u) *
            sizeof(allocator->ranges[0])
    );
    --allocator->range_count;
    allocator->active_range = 0u;
}

static int remove_allocation(
    dakos_frame_allocator *allocator,
    uint64_t begin,
    uint64_t end
) {
    for (uint32_t index = 0u; index < allocator->allocation_count; ++index) {
        const dakos_frame_allocation current = allocator->allocations[index];
        uint64_t current_end;
        uint64_t prefix_pages;
        uint64_t suffix_pages;

        if (!allocation_end(allocator, &current, &current_end)) return 0;
        if (begin < current.base || end > current_end) continue;

        prefix_pages = (begin - current.base) /
            allocator->page_size;
        suffix_pages = (current_end - end) /
            allocator->page_size;

        if (prefix_pages != 0u && suffix_pages != 0u) {
            if (allocator->allocation_count >=
                DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS) {
                return 0;
            }
            move_bytes(
                &allocator->allocations[index + 2u],
                &allocator->allocations[index + 1u],
                (size_t)(allocator->allocation_count - index - 1u) *
                    sizeof(allocator->allocations[0])
            );
            allocator->allocations[index].base = current.base;
            allocator->allocations[index].page_count = prefix_pages;
            allocator->allocations[index + 1u].base = end;
            allocator->allocations[index + 1u].page_count = suffix_pages;
            ++allocator->allocation_count;
        } else if (prefix_pages != 0u) {
            allocator->allocations[index].base = current.base;
            allocator->allocations[index].page_count = prefix_pages;
        } else if (suffix_pages != 0u) {
            allocator->allocations[index].base = end;
            allocator->allocations[index].page_count = suffix_pages;
        } else {
            move_bytes(
                &allocator->allocations[index],
                &allocator->allocations[index + 1u],
                (size_t)(allocator->allocation_count - index - 1u) *
                    sizeof(allocator->allocations[0])
            );
            --allocator->allocation_count;
        }
        return 1;
    }
    return 0;
}

/* Check remove_allocation without changing the ledger. */
static int allocation_removal_possible(
    const dakos_frame_allocator *allocator,
    uint64_t begin,
    uint64_t end
) {
    if (allocator == NULL || begin >= end ||
        !page_size_is_valid(allocator->page_size)) {
        return 0;
    }

    for (uint32_t index = 0u; index < allocator->allocation_count; ++index) {
        const dakos_frame_allocation *current = &allocator->allocations[index];
        uint64_t current_end;
        if (!allocation_end(current, &current_end)) return 0;
        if (begin < current->base || end > current_end) continue;

        const uint64_t prefix_pages =
            (begin - current->base) / allocator->page_size;
        const uint64_t suffix_pages =
            (current_end - end) / allocator->page_size;
        return !(prefix_pages != 0u && suffix_pages != 0u &&
                 allocator->allocation_count >=
                     DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS);
    }
    return 0;
}

int dakos_frame_allocator_accounting_valid(
    const dakos_frame_allocator *allocator
) {
    uint64_t free_sum = 0u;
    uint64_t allocated_sum = 0u;
    uint64_t previous_end = 0u;

    if (allocator == NULL ||
        allocator->range_count > DAK_FRAME_ALLOCATOR_MAX_RANGES ||
        allocator->allocation_count > DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS ||
        allocator->reserved != 0u ||
        !page_size_is_valid(allocator->page_size) ||
        allocator->active_range > allocator->range_count ||
        allocator->free_pages > allocator->total_pages ||
        allocator->allocated_pages > allocator->total_pages ||
        allocator->free_pages > UINT64_MAX - allocator->allocated_pages ||
        allocator->free_pages + allocator->allocated_pages != allocator->total_pages ||
        allocator->total_pages > allocator->managed_pages ||
        allocator->reserved_pages != allocator->managed_pages - allocator->total_pages) {
        return 0;
    }

    for (uint32_t index = 0u; index < allocator->range_count; ++index) {
        const dakos_frame_range *range = &allocator->ranges[index];
        uint64_t pages;
        if (range->next >= range->end ||
            (range->next % allocator->page_size) != 0u ||
            (range->end % allocator->page_size) != 0u ||
            (index != 0u && previous_end >= range->next)) {
            return 0;
        }
        previous_end = range->end;
        pages = (range->end - range->next) / allocator->page_size;
        if (!add_u64(free_sum, pages, &free_sum)) return 0;
    }

    previous_end = 0u;
    for (uint32_t index = 0u; index < allocator->allocation_count; ++index) {
        const dakos_frame_allocation *allocation = &allocator->allocations[index];
        uint64_t end;
        if (allocation->page_count == 0u ||
            (allocation->base % allocator->page_size) != 0u ||
            !allocation_end(allocator, allocation, &end) ||
            (index != 0u && previous_end >= allocation->base)) {
            return 0;
        }
        previous_end = end;
        if (!add_u64(allocated_sum, allocation->page_count, &allocated_sum)) {
            return 0;
        }
    }

    /*
     * Both ledgers are already validated as sorted, non-overlapping interval
     * sets. A merge-style walk detects cross-ledger overlap in O(R + A),
     * replacing the former O(R * A) pairwise scan.
     */
    uint32_t free_index = 0u;
    uint32_t allocated_index = 0u;
    while (free_index < allocator->range_count &&
           allocated_index < allocator->allocation_count) {
        const dakos_frame_range *range = &allocator->ranges[free_index];
        const dakos_frame_allocation *allocation =
            &allocator->allocations[allocated_index];
        uint64_t allocated_end;

        if (!allocation_end(allocation, &allocated_end)) return 0;
        if (range->next < allocated_end && allocation->base < range->end)
            return 0;

        if (range->end < allocated_end) {
            ++free_index;
        } else if (allocated_end < range->end) {
            ++allocated_index;
        } else {
            ++free_index;
            ++allocated_index;
        }
    }

    return free_sum == allocator->free_pages &&
        allocated_sum == allocator->allocated_pages &&
        duckos_kernel_memory_accounting_valid(
            allocator->managed_pages,
            allocator->free_pages,
            allocator->allocated_pages,
            allocator->reserved_pages
        );
}

int duckos_frame_allocator_accounting_valid(
    const dakos_frame_allocator *allocator
) {
    return dakos_frame_allocator_accounting_valid(allocator);
}

dakos_frame_allocator_status dakos_frame_allocator_init_with_page_size(
    dakos_frame_allocator *allocator,
    const dakos_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t page_size
) {
    dakos_frame_allocator next = {0};
    uint64_t previous_end = 0u;

    if (allocator == NULL || regions == NULL || region_count == 0u ||
        region_count > DAK_BOOT_MAX_MEMORY_REGIONS ||
        !page_size_is_valid(page_size)) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }
    next.page_size = page_size;

    for (uint32_t index = 0u; index < region_count; ++index) {
        const dakos_memory_region *region = &regions[index];
        uint64_t end;
        uint64_t aligned_begin;
        uint64_t aligned_end;
        uint64_t begin;
        uint64_t pages;

        if (region->type < (uint32_t)DAK_MEMORY_USABLE ||
            region->type > (uint32_t)DAK_MEMORY_RESERVED_MAPPED ||
            !region_end(region, &end) ||
            (index != 0u && region->base < previous_end)) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
        previous_end = end;

        if (!memory_type_is_ram(region->type)) continue;

        if (!align_up(
                region->base,
                page_size,
                &aligned_begin)) {
            continue;
        }
        aligned_end = end &
            ~(page_size - UINT64_C(1));
        if (aligned_begin >= aligned_end) continue;

        pages = (aligned_end - aligned_begin) /
            page_size;
        if (!add_u64(next.managed_pages, pages, &next.managed_pages)) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }

        if (region->type != (uint32_t)DAK_MEMORY_USABLE) continue;

        begin = aligned_begin;
        if (begin < min_address) {
            if (min_address >= aligned_end) {
                begin = aligned_end;
            } else if (!align_up(
                           min_address,
                           page_size,
                           &begin)) {
                return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
            }
        }

        if (begin >= aligned_end) continue;
        pages = (aligned_end - begin) /
            page_size;
        if (!add_u64(next.total_pages, pages, &next.total_pages) ||
            !add_u64(next.free_pages, pages, &next.free_pages) ||
            !insert_free_range(&next, begin, aligned_end)) {
            return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
        }
    }

    if (next.total_pages == 0u) {
        return DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY;
    }
    next.reserved_pages = next.managed_pages - next.total_pages;
    if (!dakos_frame_allocator_accounting_valid(&next)) {
        return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
    }

    copy_bytes(allocator, &next, sizeof(next));
    return DAK_FRAME_ALLOCATOR_OK;
}

dakos_frame_allocator_status dakos_frame_allocator_allocate_contiguous_below(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t max_address,
    uint64_t *physical_address
) {
    uint64_t bytes;
    uint64_t alignment_bytes;
    uint64_t allocated_pages;

    if (allocator == NULL || physical_address == NULL ||
        page_count == 0u || alignment_pages == 0u ||
        (alignment_pages & (alignment_pages - 1u)) != 0u ||
        !page_size_is_valid(allocator->page_size) ||
        !multiply_pages(page_count, allocator->page_size, &bytes) ||
        !multiply_pages(alignment_pages, allocator->page_size, &alignment_bytes)) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }
    if (!allocator_header_valid(allocator))
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    if (page_count > allocator->free_pages)
        return DAK_FRAME_ALLOCATOR_EXHAUSTED;
    if (allocator->allocation_count >=
        DAK_FRAME_ALLOCATOR_MAX_ALLOCATIONS) {
        return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;
    }
    if (!add_u64(allocator->allocated_pages, page_count, &allocated_pages))
        return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;

    for (uint32_t index = 0u; index < allocator->range_count; ++index) {
        const dakos_frame_range range = allocator->ranges[index];
        uint64_t candidate;
        uint64_t candidate_end;

        if (!align_up(range.next, alignment_bytes, &candidate) ||
            !add_u64(candidate, bytes, &candidate_end) ||
            candidate_end > range.end || candidate_end > max_address) {
            continue;
        }

        const int keep_prefix = range.next < candidate;
        const int keep_suffix = candidate_end < range.end;
        const uint32_t residual_count =
            (uint32_t)keep_prefix + (uint32_t)keep_suffix;
        const uint32_t new_range_count =
            allocator->range_count - 1u + residual_count;
        if (new_range_count > DAK_FRAME_ALLOCATOR_MAX_RANGES)
            return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;

        /*
         * Record the allocation first: insert_allocation is internally
         * transactional. The remaining range edit is bounded and cannot fail.
         */
        if (!insert_allocation(allocator, candidate, candidate_end))
            return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;

        if (keep_prefix && keep_suffix) {
            memmove(
                &allocator->ranges[index + 2u],
                &allocator->ranges[index + 1u],
                (size_t)(allocator->range_count - index - 1u) *
                    sizeof(allocator->ranges[0])
            );
            allocator->ranges[index].next = range.next;
            allocator->ranges[index].end = candidate;
            allocator->ranges[index + 1u].next = candidate_end;
            allocator->ranges[index + 1u].end = range.end;
            ++allocator->range_count;
        } else if (keep_prefix) {
            allocator->ranges[index].end = candidate;
        } else if (keep_suffix) {
            allocator->ranges[index].next = candidate_end;
        } else {
            memmove(
                &allocator->ranges[index],
                &allocator->ranges[index + 1u],
                (size_t)(allocator->range_count - index - 1u) *
                    sizeof(allocator->ranges[0])
            );
            --allocator->range_count;
        }

        allocator->active_range = 0u;
        allocator->free_pages -= page_count;
        allocator->allocated_pages = allocated_pages;
        *physical_address = candidate;
        return DAK_FRAME_ALLOCATOR_OK;
    }

    return DAK_FRAME_ALLOCATOR_EXHAUSTED;
}

dakos_frame_allocator_status dakos_frame_allocator_allocate_dma32(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous_below(
        allocator, page_count, alignment_pages,
        UINT64_C(0x100000000), physical_address
    );
}

dakos_frame_allocator_status dakos_frame_allocator_allocate_contiguous(
    dakos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous_below(
        allocator, page_count, alignment_pages, UINT64_MAX, physical_address
    );
}

dakos_frame_allocator_status dakos_frame_allocator_allocate(
    dakos_frame_allocator *allocator,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous(
        allocator, 1u, 1u, physical_address
    );
}

dakos_frame_allocator_status dakos_frame_allocator_free(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    uint64_t bytes;
    uint64_t end;

    if (allocator == NULL || page_count == 0u ||
        !page_size_is_valid(allocator->page_size) ||
        (physical_address % allocator->page_size) != 0u ||
        !multiply_pages(page_count, allocator->page_size, &bytes) ||
        !add_u64(physical_address, bytes, &end)) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }
    if (!allocator_header_valid(allocator) ||
        page_count > allocator->allocated_pages) {
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    }

    /* Preserve failure atomicity without cloning the entire allocator object. */
    if (!allocation_removal_possible(allocator, physical_address, end))
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    if (!free_range_insertion_fits(allocator, physical_address, end))
        return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;

    if (!remove_allocation(allocator, physical_address, end))
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    if (!insert_free_range(allocator, physical_address, end))
        return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;

    allocator->allocated_pages -= page_count;
    allocator->free_pages += page_count;
    return DAK_FRAME_ALLOCATOR_OK;
}

dakos_frame_allocator_status dakos_frame_allocator_release(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_free(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_allocate_contiguous(
    duckos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous(
        allocator, page_count, alignment_pages, physical_address
    );
}

duckos_frame_allocator_status duckos_frame_allocator_free(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_free(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_release(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_release(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_allocate(
    duckos_frame_allocator *allocator,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate(allocator, physical_address);
}
/* Canonical DAK-prefixed ABI retained for current kernel consumers. */
DAK_frame_allocator_status DAK_frame_allocator_init(
    DAK_frame_allocator *allocator,
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address
) {
    return dakos_frame_allocator_init(allocator, regions, region_count, min_address);
}

DAK_frame_allocator_status DAK_frame_allocator_init_with_page_size(
    DAK_frame_allocator *allocator,
    const DAK_memory_region *regions,
    uint32_t region_count,
    uint64_t min_address,
    uint64_t page_size
) {
    return dakos_frame_allocator_init_with_page_size(
        allocator, regions, region_count, min_address, page_size
    );
}

int DAK_frame_allocator_accounting_valid(
    const DAK_frame_allocator *allocator
) {
    return dakos_frame_allocator_accounting_valid(allocator);
}

DAK_frame_allocator_status DAK_frame_allocator_allocate(
    DAK_frame_allocator *allocator,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate(allocator, physical_address);
}

DAK_frame_allocator_status DAK_frame_allocator_allocate_contiguous(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous(
        allocator, page_count, alignment_pages, physical_address
    );
}

DAK_frame_allocator_status DAK_frame_allocator_allocate_contiguous_below(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t max_address,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous_below(
        allocator, page_count, alignment_pages, max_address, physical_address
    );
}

DAK_frame_allocator_status DAK_frame_allocator_allocate_dma32(
    DAK_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_dma32(
        allocator, page_count, alignment_pages, physical_address
    );
}

DAK_frame_allocator_status DAK_frame_allocator_free(
    DAK_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_free(allocator, physical_address, page_count);
}

DAK_frame_allocator_status DAK_frame_allocator_release(
    DAK_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_release(allocator, physical_address, page_count);
}

dakos_frame_allocator_status dakos_frame_allocator_allocate(
    dakos_frame_allocator *allocator,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous(
        allocator, 1u, 1u, physical_address
    );
}

dakos_frame_allocator_status dakos_frame_allocator_free(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    dakos_frame_allocator next;
    uint64_t bytes;
    uint64_t end;

    if (allocator == NULL || page_count == 0u ||
        (physical_address % (uint64_t)DAK_FRAME_PAGE_SIZE) != 0u ||
        !multiply_pages(page_count, &bytes) ||
        !add_u64(physical_address, bytes, &end)) {
        return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    }
    if (!dakos_frame_allocator_accounting_valid(allocator) ||
        page_count > allocator->allocated_pages) {
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    }

    copy_bytes(&next, allocator, sizeof(next));
    if (!remove_allocation(&next, physical_address, end)) {
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    }
    if (!insert_free_range(&next, physical_address, end)) {
        return DAK_FRAME_ALLOCATOR_CAPACITY_EXHAUSTED;
    }

    next.allocated_pages -= page_count;
    if (!add_u64(next.free_pages, page_count, &next.free_pages) ||
        !dakos_frame_allocator_accounting_valid(&next)) {
        return DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP;
    }

    copy_bytes(allocator, &next, sizeof(next));
    return DAK_FRAME_ALLOCATOR_OK;
}

dakos_frame_allocator_status dakos_frame_allocator_release(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_free(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_allocate_contiguous(
    duckos_frame_allocator *allocator,
    uint64_t page_count,
    uint64_t alignment_pages,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate_contiguous(
        allocator, page_count, alignment_pages, physical_address
    );
}

duckos_frame_allocator_status duckos_frame_allocator_free(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_free(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_release(
    duckos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
) {
    return dakos_frame_allocator_release(allocator, physical_address, page_count);
}

duckos_frame_allocator_status duckos_frame_allocator_allocate(
    duckos_frame_allocator *allocator,
    uint64_t *physical_address
) {
    return dakos_frame_allocator_allocate(allocator, physical_address);
}
