#ifdef NDEBUG
#undef NDEBUG
#endif

#include "buddy_allocator.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_PAGES 256u
#define TEST_BYTES ((size_t)TEST_PAGES * DAK_BUDDY_PAGE_SIZE)

static _Alignas(4096) uint8_t arena[TEST_BYTES + DAK_BUDDY_PAGE_SIZE];
static dakos_buddy_allocator allocator;

static void test_split_allocate_and_merge(void) {
    assert(dakos_buddy_init(
        &allocator, UINT64_C(0x04000000),
        (uintptr_t)arena, TEST_PAGES
    ) == DAK_BUDDY_OK);
    assert(dakos_buddy_accounting_valid(&allocator));

    uint64_t first_phys = 0u;
    uintptr_t first_virt = 0u;
    uint64_t run_phys = 0u;
    uintptr_t run_virt = 0u;
    assert(dakos_buddy_allocate(&allocator, 0u, &first_phys, &first_virt) == DAK_BUDDY_OK);
    assert(first_phys == UINT64_C(0x04000000));
    assert(first_virt == (uintptr_t)arena);
    assert(dakos_buddy_allocate(&allocator, 2u, &run_phys, &run_virt) == DAK_BUDDY_OK);
    assert((run_phys & ((UINT64_C(1) << 14u) - 1u)) == 0u);
    assert(run_virt == (uintptr_t)arena +
        (uintptr_t)(run_phys - UINT64_C(0x04000000)));

    *(volatile uint8_t *)first_virt = 0xa5u;
    *((volatile uint8_t *)run_virt + 4u * DAK_BUDDY_PAGE_SIZE - 1u) = 0x5au;
    assert(*(volatile uint8_t *)first_virt == 0xa5u);
    assert(*((volatile uint8_t *)run_virt + 4u * DAK_BUDDY_PAGE_SIZE - 1u) == 0x5au);
    assert(dakos_buddy_accounting_valid(&allocator));

    assert(dakos_buddy_free(&allocator, first_phys) == DAK_BUDDY_OK);
    assert(dakos_buddy_free(&allocator, run_phys) == DAK_BUDDY_OK);
    assert(dakos_buddy_free(&allocator, run_phys) == DAK_BUDDY_INVALID_FREE);
    assert(dakos_buddy_accounting_valid(&allocator));

    uint64_t whole_phys = 0u;
    uintptr_t whole_virt = 0u;
    assert(dakos_buddy_allocate(&allocator, 8u, &whole_phys, &whole_virt) == DAK_BUDDY_OK);
    assert(whole_phys == UINT64_C(0x04000000));
    assert(whole_virt == (uintptr_t)arena);
    assert(dakos_buddy_free(&allocator, whole_phys) == DAK_BUDDY_OK);
    assert(dakos_buddy_accounting_valid(&allocator));
}

static void test_exhaustion_and_invalid_ranges(void) {
    assert(dakos_buddy_init(
        &allocator, UINT64_C(0x08000000),
        (uintptr_t)arena, TEST_PAGES
    ) == DAK_BUDDY_OK);

    uint64_t frames[TEST_PAGES];
    uintptr_t mappings[TEST_PAGES];
    for (uint32_t index = 0u; index < TEST_PAGES; ++index) {
        assert(dakos_buddy_allocate(
            &allocator, 0u, &frames[index], &mappings[index]
        ) == DAK_BUDDY_OK);
        assert(mappings[index] == (uintptr_t)arena +
            (uintptr_t)(frames[index] - UINT64_C(0x08000000)));
    }

    uint64_t extra_phys = 0u;
    uintptr_t extra_virt = 0u;
    assert(dakos_buddy_allocate(&allocator, 0u, &extra_phys, &extra_virt) ==
        DAK_BUDDY_OUT_OF_MEMORY);
    assert(dakos_buddy_accounting_valid(&allocator));

    for (uint32_t index = TEST_PAGES; index > 0u; --index) {
        assert(dakos_buddy_free(&allocator, frames[index - 1u]) == DAK_BUDDY_OK);
    }
    assert(dakos_buddy_accounting_valid(&allocator));
    assert(dakos_buddy_free(&allocator, UINT64_C(0x100000000)) ==
        DAK_BUDDY_INVALID_RANGE);
}

static void test_virtual_base_only_needs_page_alignment(void) {
    const uintptr_t offset_virtual = (uintptr_t)(arena + DAK_BUDDY_PAGE_SIZE);
    assert(dakos_buddy_init(
        &allocator, UINT64_C(0x10000000),
        offset_virtual, TEST_PAGES
    ) == DAK_BUDDY_OK);
    uint64_t physical = 0u;
    uintptr_t virtual_address = 0u;
    assert(dakos_buddy_allocate(&allocator, 0u, &physical, &virtual_address) == DAK_BUDDY_OK);
    assert(virtual_address == offset_virtual);
    assert(dakos_buddy_free(&allocator, physical) == DAK_BUDDY_OK);
}

static void test_bad_initialization(void) {
    assert(dakos_buddy_init(&allocator, UINT64_C(0x04001000),
        (uintptr_t)arena, TEST_PAGES) == DAK_BUDDY_INVALID_RANGE);
    assert(dakos_buddy_init(&allocator, UINT64_C(0x04000000),
        (uintptr_t)arena, 1000u) == DAK_BUDDY_INVALID_ARGUMENT);
    assert(dakos_buddy_init(&allocator, UINT64_C(0x04000000),
        (uintptr_t)arena, 8192u) == DAK_BUDDY_INVALID_ARGUMENT);
}

int main(void) {
    test_split_allocate_and_merge();
    test_exhaustion_and_invalid_ranges();
    test_virtual_base_only_needs_page_alignment();
    test_bad_initialization();
    puts("DAK buddy allocator tests passed");
    return 0;
}
