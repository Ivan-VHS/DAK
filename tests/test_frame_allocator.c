#include "frame_allocator.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static _Alignas(4096) uint8_t memory[128u * 1024u];

static int test_allocate_free_and_reuse(void) {
    const duckos_memory_region regions[] = {
        {0u, 0x1000u, DUCKOS_MEMORY_RESERVED, 0u},
        {0x1000u, 0x7000u, DUCKOS_MEMORY_USABLE, 0u},
        {0x8000u, 0x1000u, DUCKOS_MEMORY_RESERVED, 0u},
        {0x9000u, 0x7000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t pages[14];
    CHECK(duckos_frame_allocator_init(&allocator, regions, 4u, 0u,
        (uint64_t)(uintptr_t)memory) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.total_pages == 14u && allocator.free_pages == 14u);
    for (unsigned i = 0u; i < 14u; ++i) {
        CHECK(duckos_frame_allocator_allocate(&allocator, &pages[i]) == DUCKOS_FRAME_ALLOCATOR_OK);
        CHECK((pages[i] & 0xfffu) == 0u);
    }
    CHECK(allocator.free_pages == 0u && allocator.allocated_pages == 14u);
    uint64_t ignored = 0u;
    CHECK(duckos_frame_allocator_allocate(&allocator, &ignored) == DUCKOS_FRAME_ALLOCATOR_EXHAUSTED);
    CHECK(duckos_frame_allocator_free(&allocator, pages[4], 1u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_free(&allocator, pages[3], 1u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_free(&allocator, pages[5], 1u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.free_pages == 3u && allocator.allocated_pages == 11u);
    uint64_t run = 0u;
    CHECK(duckos_frame_allocator_allocate_pages(&allocator, 3u, 1u, &run) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(run == pages[3]);
    CHECK(allocator.free_pages == 0u && allocator.allocated_pages == 14u);
    return 1;
}

static int test_alignment_and_extent_coalescing(void) {
    const duckos_memory_region regions[] = {
        {0x1000u, 0x1f000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t run = 0u;
    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x1000u,
        (uint64_t)(uintptr_t)memory - 0x1000u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate_pages(&allocator, 3u, 4u, &run) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK((run & 0x3fffu) == 0u);
    CHECK(duckos_frame_allocator_free(&allocator, run, 3u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(duckos_frame_allocator_allocate_pages(&allocator, 31u, 1u, &run) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_free(&allocator, run, 31u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.free_pages == allocator.total_pages);
    return 1;
}

static int test_rejects_double_free_and_invalid_ranges(void) {
    const duckos_memory_region regions[] = {
        {0x1000u, 0x7000u, DUCKOS_MEMORY_USABLE, 0u},
        {0x8000u, 0x1000u, DUCKOS_MEMORY_RESERVED, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t page = 0u;
    CHECK(duckos_frame_allocator_init(&allocator, regions, 2u, 0x1000u,
        (uint64_t)(uintptr_t)memory - 0x1000u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate(&allocator, &page) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_free(&allocator, page, 1u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_free(&allocator, page, 1u) == DUCKOS_FRAME_ALLOCATOR_ALREADY_FREE);
    CHECK(duckos_frame_allocator_free(&allocator, 0x8000u, 1u) == DUCKOS_FRAME_ALLOCATOR_OUT_OF_RANGE);
    CHECK(duckos_frame_allocator_free(&allocator, 0x1001u, 1u) == DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT);
    CHECK(duckos_frame_allocator_allocate_pages(&allocator, 1u, 3u, &page) == DUCKOS_FRAME_ALLOCATOR_INVALID_ALIGNMENT);
    return 1;
}

static int test_rejects_untracked_and_partial_release(void) {
    const duckos_memory_region regions[] = {
        {0x1000u, 0x10000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    duckos_frame_allocator allocator;
    uint64_t run = 0u;
    CHECK(duckos_frame_allocator_init(&allocator, regions, 1u, 0x1000u,
        (uint64_t)(uintptr_t)memory - 0x1000u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_allocate_pages(
        &allocator, 3u, 1u, &run) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocation_count == 1u);
    CHECK(allocator.allocated_pages == 3u);

    CHECK(duckos_frame_allocator_free(
        &allocator, run + DUCKOS_FRAME_PAGE_SIZE, 1u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_RELEASE);
    CHECK(allocator.allocation_count == 1u);
    CHECK(allocator.allocated_pages == 3u);
    CHECK(allocator.free_pages == allocator.total_pages - 3u);

    CHECK(duckos_frame_allocator_free(
        &allocator, run, 3u) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(allocator.allocation_count == 0u);
    CHECK(allocator.allocated_pages == 0u);
    CHECK(allocator.free_pages == allocator.total_pages);
    CHECK(duckos_frame_allocator_free(
        &allocator, run, 3u) == DUCKOS_FRAME_ALLOCATOR_ALREADY_FREE);
    return 1;
}

static int test_rejects_bad_maps(void) {
    duckos_frame_allocator allocator;
    const duckos_memory_region overflow[] = {
        {UINT64_MAX - 0xfffu, 0x2000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    const duckos_memory_region overlap[] = {
        {0x1000u, 0x3000u, DUCKOS_MEMORY_USABLE, 0u},
        {0x2000u, 0x1000u, DUCKOS_MEMORY_USABLE, 0u}
    };
    const duckos_memory_region reserved[] = {
        {0x1000u, 0x4000u, DUCKOS_MEMORY_RESERVED, 0u}
    };
    CHECK(duckos_frame_allocator_init(&allocator, overflow, 1u, 0u,
        (uint64_t)(uintptr_t)memory) == DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(duckos_frame_allocator_init(&allocator, overlap, 2u, 0u,
        (uint64_t)(uintptr_t)memory - 0x1000u) == DUCKOS_FRAME_ALLOCATOR_INVALID_MEMORY_MAP);
    CHECK(duckos_frame_allocator_init(&allocator, reserved, 1u, 0u,
        (uint64_t)(uintptr_t)memory - 0x1000u) == DUCKOS_FRAME_ALLOCATOR_NO_USABLE_MEMORY);
    CHECK(duckos_frame_allocator_init(NULL, reserved, 1u, 0u, 0u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT);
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

    CHECK(duckos_frame_allocator_init(&allocator, regions, 2u, 0x00300000u) ==
        DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(&allocator, 0x00300000u, 1u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_RELEASE);
    CHECK(duckos_frame_allocator_allocate(&allocator, &page) == DUCKOS_FRAME_ALLOCATOR_OK);
    CHECK(duckos_frame_allocator_release(&allocator, 0x00304000u, 1u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_RELEASE);
    CHECK(duckos_frame_allocator_release(&allocator, page + 1u, 1u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_RELEASE);
    CHECK(duckos_frame_allocator_release(&allocator, page, 0u) ==
        DUCKOS_FRAME_ALLOCATOR_INVALID_ARGUMENT);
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
        left->allocated_pages != right->allocated_pages) {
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
    puts("DuckOS frame allocator tests passed");
    return 0;
}
