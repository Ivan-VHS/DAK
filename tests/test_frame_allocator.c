#include "frame_allocator.h"
#include "invariants.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_allocates_only_usable_aligned_pages(void) {
    const DAK_memory_region regions[] = {
        {0x00000000u, 0x00100000u, DAK_MEMORY_RESERVED, 0u},
        {0x00100000u, 0x00003000u, DAK_MEMORY_USABLE, 0u},
        {0x00103000u, 0x00001000u, DAK_MEMORY_RESERVED, 0u},
        {0x00104000u, 0x00002000u, DAK_MEMORY_USABLE, 0u}
    };
    DAK_frame_allocator allocator;
    uint64_t page = 0u;

    CHECK(DAK_frame_allocator_init(&allocator, regions, 4u, 0x00100000u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 5u);
    CHECK(allocator.reserved_pages == 257u);
    CHECK(allocator.managed_pages == 262u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));

    const uint64_t expected[] = {
        0x00100000u, 0x00101000u, 0x00102000u, 0x00104000u, 0x00105000u
    };
    for (size_t index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        CHECK(DAK_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_OK);
        CHECK(page == expected[index]);
        CHECK((page % DAK_FRAME_PAGE_SIZE) == 0u);
    }
    CHECK(allocator.allocated_pages == 5u);
    CHECK(allocator.reserved_pages == 257u);
    CHECK(allocator.managed_pages == 262u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    CHECK(DAK_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_EXHAUSTED);
    CHECK(allocator.reserved_pages == 257u);
    CHECK(allocator.managed_pages == 262u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    CHECK(DAK_kernel_memory_accounting_valid(262u, 0u, 5u, 257u) == 1);
    return 1;
}

static int test_minimum_address_and_partial_pages(void) {
    const DAK_memory_region regions[] = {
        {0x00000000u, 0x00003001u, DAK_MEMORY_USABLE, 0u}
    };
    DAK_frame_allocator allocator;
    uint64_t page = 0u;

    CHECK(DAK_frame_allocator_init(&allocator, regions, 1u, 0x00001001u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 1u);
    CHECK(allocator.reserved_pages == 2u);
    CHECK(allocator.managed_pages == 3u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    CHECK(DAK_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00002000u);
    CHECK(allocator.allocated_pages == 1u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    return 1;
}

static int test_mmio_and_bad_memory_are_excluded(void) {
    const DAK_memory_region regions[] = {
        {0x00100000u, 0x00002000u, DAK_MEMORY_USABLE, 0u},
        {0x00102000u, 0x00001000u, DAK_MEMORY_MMIO, 0u},
        {0x00103000u, 0x00001000u, DAK_MEMORY_BAD, 0u},
        {0x00104000u, 0x00001000u, DAK_MEMORY_RESERVED, 0u}
    };
    DAK_frame_allocator allocator;
    uint64_t page = 0u;

    CHECK(DAK_frame_allocator_init(&allocator, regions, 4u, 0u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 2u);
    CHECK(allocator.reserved_pages == 1u);
    CHECK(allocator.managed_pages == 3u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));

    CHECK(DAK_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00100000u);
    CHECK(DAK_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00101000u);
    CHECK(DAK_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_EXHAUSTED);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    return 1;
}

static int test_rejects_bad_maps(void) {
    DAK_frame_allocator allocator;
    const DAK_memory_region overflow[] = {
        {UINT64_MAX - 0x0fffu, 0x2000u, DAK_MEMORY_USABLE, 0u}
    };
    const DAK_memory_region overlap[] = {
        {0x1000u, 0x3000u, DAK_MEMORY_USABLE, 0u},
        {0x2000u, 0x1000u, DAK_MEMORY_USABLE, 0u}
    };
    const DAK_memory_region reserved[] = {
        {0x100000u, 0x4000u, DAK_MEMORY_RESERVED, 0u}
    };

    CHECK(DAK_frame_allocator_init(&allocator, overflow, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(DAK_frame_allocator_init(&allocator, overlap, 2u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(DAK_frame_allocator_init(&allocator, reserved, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY);
    CHECK(DAK_frame_allocator_init(NULL, reserved, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    CHECK(DAK_frame_allocator_init(&allocator, reserved, 0u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    return 1;
}

static int test_rejects_invalid_allocate_arguments(void) {
    uint64_t page = 0u;
    CHECK(DAK_frame_allocator_allocate(NULL, &page) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    return 1;
}


static int same_allocator(
    const DAK_frame_allocator *left,
    const DAK_frame_allocator *right
) {
    if (left->range_count != right->range_count ||
        left->active_range != right->active_range ||
        left->total_pages != right->total_pages ||
        left->allocated_pages != right->allocated_pages ||
        left->reserved_pages != right->reserved_pages ||
        left->managed_pages != right->managed_pages ||
        left->page_size != right->page_size) {
        return 0;
    }
    for (uint32_t index = 0u; index < DAK_FRAME_ALLOCATOR_MAX_RANGES; ++index) {
        if (left->ranges[index].next != right->ranges[index].next ||
            left->ranges[index].end != right->ranges[index].end) {
            return 0;
        }
    }
    return 1;
}

static int test_failed_reinitialization_preserves_existing_allocator(void) {
    const DAK_memory_region valid[] = {
        {0x00100000u, 0x00003000u, DAK_MEMORY_USABLE, 0u}
    };
    const DAK_memory_region invalid_after_usable[] = {
        {0x00200000u, 0x00004000u, DAK_MEMORY_USABLE, 0u},
        {0x00202000u, 0x00001000u, DAK_MEMORY_USABLE, 0u}
    };
    const DAK_memory_region no_usable[] = {
        {0x00100000u, 0x00004000u, DAK_MEMORY_RESERVED, 0u}
    };
    DAK_frame_allocator allocator;
    DAK_frame_allocator before;
    uint64_t page = 0u;

    CHECK(DAK_frame_allocator_init(&allocator, valid, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(DAK_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00100000u);

    before = allocator;
    CHECK(DAK_frame_allocator_init(&allocator, invalid_after_usable, 2u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(same_allocator(&allocator, &before));

    CHECK(DAK_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00101000u);

    before = allocator;
    CHECK(DAK_frame_allocator_init(&allocator, no_usable, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY);
    CHECK(same_allocator(&allocator, &before));
    return 1;
}

static int test_release_reuses_frames_and_rejects_double_free(void) {
    const dakos_memory_region regions[] = {
        {0x00100000u, 0x00008000u, DAK_MEMORY_USABLE, 0u}
    };
    dakos_frame_allocator allocator;
    uint64_t first = 0u;
    uint64_t second = 0u;

    CHECK(dakos_frame_allocator_init(&allocator, regions, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_allocate(&allocator, &first) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(first == 0x00100000u);
    CHECK(dakos_frame_allocator_release(&allocator, first, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(duckos_frame_allocator_accounting_valid(&allocator));

    CHECK(dakos_frame_allocator_allocate(&allocator, &second) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(second == first);
    CHECK(dakos_frame_allocator_free(&allocator, first, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_free(&allocator, first, 1u) ==
        DAK_FRAME_ALLOCATOR_INVALID_FREE);
    CHECK(dakos_frame_allocator_free(&allocator, 0x00fff000u, 1u) ==
        DAK_FRAME_ALLOCATOR_INVALID_FREE);
    CHECK(dakos_frame_allocator_accounting_valid(&allocator));
    return 1;
}

static int test_contiguous_alignment_and_partial_release(void) {
    const dakos_memory_region regions[] = {
        {0x00001000u, 0x00010000u, DAK_MEMORY_USABLE, 0u}
    };
    dakos_frame_allocator allocator;
    uint64_t base = 0u;
    uint64_t page = 0u;

    CHECK(dakos_frame_allocator_init(&allocator, regions, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_allocate_contiguous(
        &allocator, 3u, 4u, &base) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(base == 0x00004000u);
    CHECK((base % (4u * DAK_FRAME_PAGE_SIZE)) == 0u);
    CHECK(allocator.allocated_pages == 3u);
    CHECK(allocator.free_pages == allocator.total_pages - 3u);
    CHECK(dakos_frame_allocator_free(&allocator, base + DAK_FRAME_PAGE_SIZE, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 2u);
    CHECK(dakos_frame_allocator_allocate(&allocator, &page) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00001000u);
    CHECK(dakos_frame_allocator_free(&allocator, page, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_free(&allocator, base, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_free(&allocator, base + 2u * DAK_FRAME_PAGE_SIZE, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_accounting_valid(&allocator));
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(allocator.allocated_pages == 0u);
    return 1;
}

static int test_dma32_address_ceiling(void) {
    const dakos_memory_region regions[] = {
        {UINT64_C(0x00001000), UINT64_C(0x00002000), DAK_MEMORY_USABLE, 0u},
        {UINT64_C(0x100000000), UINT64_C(0x00008000), DAK_MEMORY_USABLE, 0u}
    };
    dakos_frame_allocator allocator;
    dakos_frame_allocator before;
    uint64_t physical = UINT64_C(0xfeedface);

    CHECK(dakos_frame_allocator_init(
        &allocator, regions, 2u, UINT64_C(0x1000)
    ) == DAK_FRAME_ALLOCATOR_OK);

    before = allocator;
    CHECK(dakos_frame_allocator_allocate_dma32(
        &allocator, 3u, 1u, &physical
    ) == DAK_FRAME_ALLOCATOR_EXHAUSTED);
    CHECK(same_allocator(&allocator, &before));
    CHECK(physical == UINT64_C(0xfeedface));

    /* Unconstrained allocation may use the high region above 4 GiB. */
    CHECK(dakos_frame_allocator_allocate_contiguous(
        &allocator, 3u, 1u, &physical
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(physical == UINT64_C(0x100000000));
    CHECK(dakos_frame_allocator_free(&allocator, physical, 3u) ==
        DAK_FRAME_ALLOCATOR_OK);

    /* A 32-bit DMA allocation must stay fully below 4 GiB. */
    CHECK(dakos_frame_allocator_allocate_dma32(
        &allocator, 2u, 1u, &physical
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(physical == UINT64_C(0x1000));
    CHECK(physical + 2u * DAK_FRAME_PAGE_SIZE <= UINT64_C(0x100000000));
    CHECK(dakos_frame_allocator_free(&allocator, physical, 2u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_accounting_valid(&allocator));
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(allocator.allocated_pages == 0u);
    return 1;
}

static int test_fragmented_allocator_hot_path(void) {
    enum { FRAGMENT_COUNT = 128u };
    const uint64_t base_address = UINT64_C(0x01000000);
    dakos_memory_region regions[FRAGMENT_COUNT * 2u - 1u];
    uint64_t allocations[FRAGMENT_COUNT];
    dakos_frame_allocator allocator;
    uint32_t region_index = 0u;

    /*
     * Create 128 three-page usable extents separated by one reserved page.
     * Allocate each extent, punch out its middle page, then release the
     * remaining pieces. This exercises large, simultaneously populated
     * free-range and allocation ledgers.
     */
    for (uint32_t index = 0u; index < FRAGMENT_COUNT; ++index) {
        const uint64_t start =
            base_address + (uint64_t)index * UINT64_C(0x4000);
        regions[region_index++] = (dakos_memory_region){
            start, UINT64_C(0x3000), DAK_MEMORY_USABLE, 0u
        };
        if (index + 1u < FRAGMENT_COUNT) {
            regions[region_index++] = (dakos_memory_region){
                start + UINT64_C(0x3000), UINT64_C(0x1000),
                DAK_MEMORY_RESERVED, 0u
            };
        }
    }
    CHECK(region_index == FRAGMENT_COUNT * 2u - 1u);
    CHECK(dakos_frame_allocator_init(
        &allocator, regions, region_index, base_address
    ) == DAK_FRAME_ALLOCATOR_OK);

    for (uint32_t index = 0u; index < FRAGMENT_COUNT; ++index) {
        const uint64_t expected =
            base_address + (uint64_t)index * UINT64_C(0x4000);
        CHECK(dakos_frame_allocator_allocate_contiguous(
            &allocator, 3u, 1u, &allocations[index]
        ) == DAK_FRAME_ALLOCATOR_OK);
        CHECK(allocations[index] == expected);
    }
    CHECK(allocator.range_count == 0u);
    CHECK(allocator.allocation_count == FRAGMENT_COUNT);

    for (uint32_t index = 0u; index < FRAGMENT_COUNT; ++index) {
        CHECK(dakos_frame_allocator_free(
            &allocator, allocations[index] + DAK_FRAME_PAGE_SIZE, 1u
        ) == DAK_FRAME_ALLOCATOR_OK);
    }
    CHECK(allocator.range_count == FRAGMENT_COUNT);
    CHECK(allocator.allocation_count == FRAGMENT_COUNT * 2u);
    CHECK(allocator.free_pages == FRAGMENT_COUNT);
    CHECK(allocator.allocated_pages == FRAGMENT_COUNT * 2u);
    CHECK(dakos_frame_allocator_accounting_valid(&allocator));

    for (uint32_t index = 0u; index < FRAGMENT_COUNT; ++index) {
        CHECK(dakos_frame_allocator_free(
            &allocator, allocations[index], 1u
        ) == DAK_FRAME_ALLOCATOR_OK);
        CHECK(dakos_frame_allocator_free(
            &allocator,
            allocations[index] + 2u * DAK_FRAME_PAGE_SIZE,
            1u
        ) == DAK_FRAME_ALLOCATOR_OK);
    }

    CHECK(dakos_frame_allocator_accounting_valid(&allocator));
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(allocator.range_count == FRAGMENT_COUNT);
    CHECK(allocator.allocation_count == 0u);
    return 1;
}


static int test_reserved_mapped_firmware_ranges_are_never_allocated(void) {
    const dakos_memory_region regions[] = {
        {UINT64_C(0x00001000), UINT64_C(0x00001000), DAK_MEMORY_RESERVED_MAPPED, 0u},
        {UINT64_C(0x00002000), UINT64_C(0x00002000), DAK_MEMORY_USABLE, 0u},
        {UINT64_C(0x00004000), UINT64_C(0x00001000), DAK_MEMORY_ACPI_NVS, 0u}
    };
    dakos_frame_allocator allocator;
    uint64_t first = 0u;
    uint64_t second = 0u;

    CHECK(dakos_frame_allocator_init(&allocator, regions, 3u, 0u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 2u);
    CHECK(allocator.reserved_pages == 2u);
    CHECK(allocator.managed_pages == 4u);
    CHECK(dakos_frame_allocator_allocate(&allocator, &first) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(dakos_frame_allocator_allocate(&allocator, &second) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(first == UINT64_C(0x00002000));
    CHECK(second == UINT64_C(0x00003000));
    CHECK(dakos_frame_allocator_allocate(&allocator, &first) ==
        DAK_FRAME_ALLOCATOR_EXHAUSTED);
    CHECK(dakos_frame_allocator_accounting_valid(&allocator));
    return 1;
}


static int test_custom_page_size_partial_release(void) {
    const DAK_memory_region regions[] = {
        {0x00001000u, 0x00006000u, DAK_MEMORY_USABLE, 0u}
    };
    DAK_frame_allocator allocator;
    uint64_t base = 0u;

    CHECK(DAK_frame_allocator_init_with_page_size(
        &allocator, regions, 1u, 0x00001000u, 0x00000800u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.page_size == 0x00000800u);
    CHECK(allocator.total_pages == 12u);

    CHECK(DAK_frame_allocator_allocate_contiguous(
        &allocator, 3u, 1u, &base
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(base == 0x00001000u);
    CHECK(DAK_frame_allocator_free(
        &allocator, base + 0x00000800u, 1u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 2u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));

    CHECK(DAK_frame_allocator_free(&allocator, base, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(DAK_frame_allocator_free(
        &allocator, base + 0x00001000u, 1u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    return 1;
}


static int test_custom_page_size_partial_release(void) {
    const DAK_memory_region regions[] = {
        {0x00001000u, 0x00006000u, DAK_MEMORY_USABLE, 0u}
    };
    DAK_frame_allocator allocator;
    uint64_t base = 0u;

    CHECK(DAK_frame_allocator_init_with_page_size(
        &allocator, regions, 1u, 0x00001000u, 0x00000800u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.page_size == 0x00000800u);
    CHECK(allocator.total_pages == 12u);

    CHECK(DAK_frame_allocator_allocate_contiguous(
        &allocator, 3u, 1u, &base
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(base == 0x00001000u);
    CHECK(DAK_frame_allocator_free(
        &allocator, base + 0x00000800u, 1u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 2u);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));

    CHECK(DAK_frame_allocator_free(&allocator, base, 1u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(DAK_frame_allocator_free(
        &allocator, base + 0x00001000u, 1u
    ) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(DAK_frame_allocator_accounting_valid(&allocator));
    return 1;
}

int main(void) {
    if (!test_failed_reinitialization_preserves_existing_allocator() ||
        !test_allocates_only_usable_aligned_pages() ||
        !test_minimum_address_and_partial_pages() ||
        !test_mmio_and_bad_memory_are_excluded() ||
        !test_rejects_bad_maps() ||
        !test_rejects_invalid_allocate_arguments() ||
        !test_release_reuses_frames_and_rejects_double_free() ||
        !test_contiguous_alignment_and_partial_release() ||
        !test_dma32_address_ceiling() ||
        !test_fragmented_allocator_hot_path() ||
        !test_reserved_mapped_firmware_ranges_are_never_allocated()) {
        return 1;
    }
    puts("DAK frame allocator tests passed");
    return 0;
}
