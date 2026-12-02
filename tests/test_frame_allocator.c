#include "frame_allocator.h"
#include "invariants.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_allocates_only_usable_aligned_pages(void) {
    const dak_memory_region regions[] = {
        {0x00000000u, 0x00100000u, DAK_MEMORY_RESERVED, 0u},
        {0x00100000u, 0x00003000u, DAK_MEMORY_USABLE, 0u},
        {0x00103000u, 0x00001000u, DAK_MEMORY_RESERVED, 0u},
        {0x00104000u, 0x00002000u, DAK_MEMORY_USABLE, 0u}
    };
    dak_frame_allocator allocator;
    uint64_t page = 0u;

    CHECK(dak_frame_allocator_init(&allocator, regions, 4u, 0x00100000u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 5u);
    CHECK(allocator.reserved_pages == 257u);
    CHECK(allocator.managed_pages == 262u);
    CHECK(duckos_frame_allocator_accounting_valid(&allocator));

    const uint64_t expected[] = {
        0x00100000u, 0x00101000u, 0x00102000u, 0x00104000u, 0x00105000u
    };
    for (size_t index = 0u; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        CHECK(dak_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_OK);
        CHECK(page == expected[index]);
        CHECK((page % DAK_FRAME_PAGE_SIZE) == 0u);
    }
    CHECK(allocator.allocated_pages == 5u);
    CHECK(dak_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_EXHAUSTED);
    return 1;
}

static int test_minimum_address_and_partial_pages(void) {
    const dak_memory_region regions[] = {
        {0x00000000u, 0x00003001u, DAK_MEMORY_USABLE, 0u}
    };
    dak_frame_allocator allocator;
    uint64_t page = 0u;

    CHECK(dak_frame_allocator_init(&allocator, regions, 1u, 0x00001001u) ==
        DAK_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 1u);
    CHECK(dak_frame_allocator_allocate(&allocator, &page) == DAK_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00002000u);
    CHECK(allocator.allocated_pages == 1u);
    CHECK(duckos_frame_allocator_accounting_valid(&allocator));
    return 1;
}

static int test_rejects_bad_maps(void) {
    dak_frame_allocator allocator;
    const dak_memory_region overflow[] = {
        {UINT64_MAX - 0x0fffu, 0x2000u, DAK_MEMORY_USABLE, 0u}
    };
    const dak_memory_region overlap[] = {
        {0x1000u, 0x3000u, DAK_MEMORY_USABLE, 0u},
        {0x2000u, 0x1000u, DAK_MEMORY_USABLE, 0u}
    };
    const dak_memory_region reserved[] = {
        {0x100000u, 0x4000u, DAK_MEMORY_RESERVED, 0u}
    };

    CHECK(dak_frame_allocator_init(&allocator, overflow, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(dak_frame_allocator_init(&allocator, overlap, 2u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(dak_frame_allocator_init(&allocator, reserved, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_NO_USABLE_MEMORY);
    CHECK(dak_frame_allocator_init(NULL, reserved, 1u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    CHECK(dak_frame_allocator_init(&allocator, reserved, 0u, 0u) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    return 1;
}


static int test_contiguous_allocation_and_alignment(void) {
    const duckos_memory_region regions[] = {
        {0x00100000u, 0x00010000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t base = 0u;

    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x00100000u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate_contiguous(&allocator, 3u, 4u, &base) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(base == 0x00100000u);
    CHECK((base % (4u * DUCKOS_FRAME_PAGE_SIZE)) == 0u);
    CHECK(allocator.allocated_pages == 3u);
    CHECK(allocator.free_pages == 13u);
    CHECK(duckos_frame_allocator_allocate_contiguous(&allocator, 2u, 8u, &base) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(base == 0x00108000u);
    CHECK(allocator.allocated_pages == 5u);
    return 1;
}

static int test_release_reuse_and_double_free(void) {
    const duckos_memory_region regions[] = {
        {0x00100000u, 0x00008000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t first = 0u, second = 0u, third = 0u, reused = 0u;

    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x00100000u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &first) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &second) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &third) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(second == first + DUCKOS_FRAME_PAGE_SIZE);
    CHECK(third == second + DUCKOS_FRAME_PAGE_SIZE);
    CHECK(duckos_frame_allocator_release(&allocator, second, 1u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 2u);
    CHECK(allocator.free_pages == 6u);
    CHECK(duckos_frame_allocator_release(&allocator, second, 1u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_RELEASE);
    CHECK(duckos_frame_allocator_allocate(&allocator, &reused) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(reused == second);
    CHECK(allocator.allocated_pages == 3u);
    CHECK(allocator.free_pages == 5u);
    return 1;
}

static int test_release_coalesces_ranges_and_splits_allocations(void) {
    const duckos_memory_region regions[] = {
        {0x00200000u, 0x00010000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t base = 0u, reused = 0u;

    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x00200000u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate_contiguous(&allocator, 8u, 1u, &base) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(&allocator, base + 3u * DUCKOS_FRAME_PAGE_SIZE, 2u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_range_count == 2u);
    CHECK(allocator.allocated_pages == 6u);
    CHECK(allocator.free_pages == 10u);
    CHECK(duckos_frame_allocator_allocate_contiguous(&allocator, 2u, 1u, &reused) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(reused == base + 3u * DUCKOS_FRAME_PAGE_SIZE);

    CHECK(duckos_frame_allocator_release(&allocator, base, 3u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(&allocator, base + 5u * DUCKOS_FRAME_PAGE_SIZE, 3u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(&allocator, base + 3u * DUCKOS_FRAME_PAGE_SIZE, 2u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_range_count == 0u);
    CHECK(allocator.free_range_count == 1u);
    CHECK(allocator.free_ranges[0].base == 0x00200000u);
    CHECK(allocator.free_ranges[0].end == 0x00210000u);
    CHECK(allocator.free_pages == allocator.total_pages);
    return 1;
}

static int test_rejects_foreign_and_unaligned_releases(void) {
    const duckos_memory_region regions[] = {
        {0x00300000u, 0x00004000u, DUCKOS_MEMORY_USABLE, 0u},
        {0x00304000u, 0x00001000u, DUCKOS_MEMORY_RESERVED, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t page = 0u;
    CHECK(dak_frame_allocator_allocate(NULL, &page) ==
        DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    return 1;
}


static int test_release_reuses_frames_and_rejects_double_free(void) {
    const duckos_memory_region regions[] = {
        {0x00100000u, 0x00004000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t first = 0u;
    uint64_t second = 0u;
    uint64_t third = 0u;
    uint64_t reused = 0u;

    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x00100000u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &first) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &second) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &third) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(first == 0x00100000u && second == 0x00101000u && third == 0x00102000u);
    CHECK(allocator.allocated_pages == 3u);

    CHECK(duckos_frame_allocator_release(&allocator, second) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocated_pages == 2u);
    CHECK(duckos_frame_allocator_release(&allocator, second) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_FREE);
    CHECK(duckos_frame_allocator_release(&allocator, 0x00200000u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_FREE);
    CHECK(duckos_frame_allocator_release(&allocator, 0x00100001u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT);

    CHECK(duckos_frame_allocator_allocate(&allocator, &reused) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(reused == second);
    CHECK(allocator.allocated_pages == 3u);
    CHECK(duckos_frame_allocator_release(&allocator, reused) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(NULL, reused) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    return 1;
}


static int same_allocator(
    const duckos_frame_allocator *left,
    const duckos_frame_allocator *right
) {
    if (left->range_count != right->range_count ||
        left->active_range != right->active_range ||
        left->total_pages != right->total_pages ||
        left->allocated_pages != right->allocated_pages ||
        left->reserved_pages != right->reserved_pages ||
        left->managed_pages != right->managed_pages) {
        return 0;
    }
    for (uint32_t index = 0u; index < DUCKOS_FRAME_ALLOCATOR_MAX_RANGES; ++index) {
        if (left->ranges[index].next != right->ranges[index].next ||
            left->ranges[index].end != right->ranges[index].end) {
            return 0;
        }
    }
    return 1;
}

static int test_failed_reinitialization_preserves_existing_allocator(void) {
    const duckos_memory_region valid[] = {
        {0x00100000u, 0x00003000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    const duckos_memory_region invalid_after_usable[] = {
        {0x00200000u, 0x00004000u, DUCKOS_MEMORY_USABLE, 0u},
        {0x00202000u, 0x00001000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    const duckos_memory_region no_usable[] = {
        {0x00100000u, 0x00004000u, DUCKOS_MEMORY_RESERVED, 0u}
    };
    duckos_frame_allocator allocator;
    duckos_frame_allocator before;
    uint64_t page = 0u;

    CHECK(duckos_frame_allocator_init(&allocator, valid, 1u, 0u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &page) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00100000u);

    before = allocator;
    CHECK(duckos_frame_allocator_init(&allocator, invalid_after_usable, 2u, 0u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(same_allocator(&allocator, &before));

    CHECK(duckos_frame_allocator_allocate(&allocator, &page) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(page == 0x00101000u);

    before = allocator;
    CHECK(duckos_frame_allocator_init(&allocator, no_usable, 1u, 0u) ==
        DUCKOS_FRAME_ALLOCATOR_NO_USABLE_MEMORY);
    CHECK(same_allocator(&allocator, &before));
    return 1;
}

int main(void) {
    if (!test_failed_reinitialization_preserves_existing_allocator() ||
        !test_allocates_only_usable_aligned_pages() ||
        !test_minimum_address_and_partial_pages() ||
        !test_rejects_bad_maps() ||
        !test_rejects_invalid_allocate_arguments() ||
        !test_release_reuses_frames_and_rejects_double_free()) {
        return 1;
    }
    puts("DAK frame allocator tests passed");
    return 0;
}
