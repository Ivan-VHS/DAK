#include "page_table.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_PAGE_COUNT 256u
#define TEST_PAGE_BASE 0x1000u

typedef struct test_page_pool {
    uint64_t pages[TEST_PAGE_COUNT][DUCKOS_PAGE_TABLE_ENTRIES];
    uint8_t used[TEST_PAGE_COUNT];
    uint32_t next_page;
    uint32_t allocation_limit;
    uint32_t invalidations;
} test_page_pool;

static test_page_pool pool;

static uint32_t test_root_index(uint64_t address, uint8_t paging_levels)
{
    const uint8_t shift = (uint8_t)(12u + 9u * (uint32_t)(paging_levels - 1u));
    return (uint32_t)((address >> shift) & UINT64_C(0x1ff));
}

static void reset_pool(void) {
    for (uint32_t index = 0u; index < TEST_PAGE_COUNT; ++index) {
        pool.used[index] = 0u;
    }
    pool.next_page = 0u;
    pool.allocation_limit = TEST_PAGE_COUNT;
    pool.invalidations = 0u;
}

static uint64_t test_allocate(void *context) {
    test_page_pool *page_pool = (test_page_pool *)context;
    for (uint32_t index = page_pool->next_page; index < TEST_PAGE_COUNT; ++index) {
        if (page_pool->used[index] == 0u) {
            page_pool->used[index] = 1u;
            page_pool->next_page = index + 1u;
            for (uint32_t word = 0u; word < DUCKOS_PAGE_TABLE_ENTRIES; ++word) {
                page_pool->pages[index][word] = 0u;
            }
            return TEST_PAGE_BASE + (uint64_t)index * DUCKOS_PAGE_TABLE_PAGE_SIZE;
        }
    }
    return 0u;
}

static void test_release(void *context, uint64_t physical_address) {
    test_page_pool *page_pool = (test_page_pool *)context;
    if (physical_address < TEST_PAGE_BASE ||
        ((physical_address - TEST_PAGE_BASE) % DUCKOS_PAGE_TABLE_PAGE_SIZE) != 0u) {
        return;
    }
    const uint64_t index =
        (physical_address - TEST_PAGE_BASE) / DUCKOS_PAGE_TABLE_PAGE_SIZE;
    if (index < TEST_PAGE_COUNT) page_pool->used[index] = 0u;
}

static uint64_t *test_map_page(void *context, uint64_t physical_address) {
    test_page_pool *page_pool = (test_page_pool *)context;
    if (physical_address < TEST_PAGE_BASE ||
        ((physical_address - TEST_PAGE_BASE) % DUCKOS_PAGE_TABLE_PAGE_SIZE) != 0u) {
        return NULL;
    }
    const uint64_t index =
        (physical_address - TEST_PAGE_BASE) / DUCKOS_PAGE_TABLE_PAGE_SIZE;
    if (index >= TEST_PAGE_COUNT || page_pool->used[index] == 0u) return NULL;
    return page_pool->pages[index];
}

static void test_invalidate(void *context, uint64_t virtual_address) {
    test_page_pool *page_pool = (test_page_pool *)context;
    (void)virtual_address;
    ++page_pool->invalidations;
}

static duckos_page_table_ops test_ops(test_page_pool *page_pool) {
    duckos_page_table_ops ops = {
        .context = page_pool,
        .allocate_page = test_allocate,
        .release_page = test_release,
        .map_page = test_map_page,
        .invalidate_page = test_invalidate
    };
    return ops;
}

static uint32_t count_used(const test_page_pool *page_pool) {
    uint32_t count = 0u;
    for (uint32_t index = 0u; index < TEST_PAGE_COUNT; ++index) {
        if (page_pool->used[index] != 0u) ++count;
    }
    return count;
}

static void test_canonical_addresses(void) {
    assert(duckos_page_table_is_canonical(0x00007fffffffffffULL));
    assert(duckos_page_table_is_canonical(0xffff800000000000ULL));
    assert(!duckos_page_table_is_canonical(0x0000800000000000ULL));
    assert(!duckos_page_table_is_canonical(0xffff7fffffffffffULL));

    assert(duckos_page_table_is_canonical_for_levels(
        0x0001000000000000ULL, 5u
    ));
    assert(!duckos_page_table_is_canonical_for_levels(
        0x0001000000000000ULL, 4u
    ));
    assert(duckos_page_table_is_canonical_for_levels(
        0x00ffffffffffffffULL, 5u
    ));
    assert(duckos_page_table_is_canonical_for_levels(
        0xff00000000000000ULL, 5u
    ));
    assert(!duckos_page_table_is_canonical_for_levels(
        0x0100000000000000ULL, 5u
    ));
}

static void test_five_level_canonical_addresses(void) {
    assert(duckos_page_table_is_canonical_for_levels(
        0x00007fffffffffffULL, 4u));
    assert(!duckos_page_table_is_canonical_for_levels(
        0x0001000000000000ULL, 4u));
    assert(duckos_page_table_is_canonical_for_levels(
        0x00ffffffffffffffULL, 5u));
    assert(duckos_page_table_is_canonical_for_levels(
        0xff00000000000000ULL, 5u));
    assert(!duckos_page_table_is_canonical_for_levels(
        0x0100000000000000ULL, 5u));
    assert(!duckos_page_table_is_canonical_for_levels(
        0xfeffffffffffffffULL, 5u));
    assert(!duckos_page_table_is_canonical_for_levels(0u, 3u));
    assert(!duckos_page_table_is_canonical_for_levels(0u, 6u));
}

static void test_five_level_map_protect_unmap_and_clone(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space source = {0};
    duckos_page_table_space clone = {0};
    uint64_t physical = 0u;
    uint64_t flags = 0u;
    const uint64_t virtual_address = 0x0001000000001000ULL;
    const uint64_t upper_virtual_address = 0xff00000000001000ULL;

    assert(duckos_page_table_create_with_levels(
        &source, 48u, 5u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(source.paging_levels == 5u);
    assert(duckos_page_table_root_slot_available(&source, virtual_address));
    assert(duckos_page_table_map(
        &source, virtual_address, 0x300000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(!duckos_page_table_root_slot_available(&source, virtual_address));
    assert(duckos_page_table_translate(
        &source, virtual_address + 0x234u, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300234u);
    assert((flags & DUCKOS_PAGE_WRITABLE) != 0u);
    assert(duckos_page_table_map(
        &source, upper_virtual_address, 0x301000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &source, upper_virtual_address + 0x123u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x301123u);

    assert(duckos_page_table_protect(
        &source, virtual_address, DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &source, virtual_address, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert((flags & DUCKOS_PAGE_WRITABLE) == 0u);
    assert((flags & DUCKOS_PAGE_NX) != 0u);

    assert(duckos_page_table_clone_with_levels(
        &clone, source.root_physical, 48u, 5u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(clone.paging_levels == 5u);
    assert(duckos_page_table_translate(
        &clone, virtual_address + 0x234u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300234u);
    assert(duckos_page_table_translate(
        &clone, upper_virtual_address + 0x123u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x301123u);

    assert(duckos_page_table_unmap(
        &source, virtual_address) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &source, virtual_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);
    assert(duckos_page_table_translate(
        &clone, virtual_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300000u);

    duckos_page_table_destroy(&clone);
    duckos_page_table_destroy(&source);
    assert(count_used(&pool) == 0u);
}

static void test_map_translate_protect_and_unmap(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t physical = 0u;
    uint64_t flags = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &space, 0x4000u, 0x9000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &space, 0x4abcu, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x9abcu);
    assert((flags & (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX)) ==
        (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX));

    assert(duckos_page_table_map(
        &space, 0x4000u, 0xa000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_ALREADY_MAPPED);
    assert(duckos_page_table_map(
        &space, 0x8000u, 0xb000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE
    ) == DUCKOS_PAGE_TABLE_INVALID_FLAGS);
    assert(duckos_page_table_map(
        &space, 0x0000800000000000ULL, 0xb000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_INVALID_ADDRESS);

    assert(duckos_page_table_protect(
        &space, 0x4000u, DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &space, 0x4000u, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert((flags & DUCKOS_PAGE_WRITABLE) == 0u);
    assert((flags & DUCKOS_PAGE_NX) != 0u);

    space.active = 1u;
    assert(duckos_page_table_unmap(&space, 0x4000u) == DUCKOS_PAGE_TABLE_OK);
    assert(pool.invalidations == 1u);
    assert(duckos_page_table_translate(
        &space, 0x4000u, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);
    assert(count_used(&pool) == 1u);
    duckos_page_table_destroy(&space);
    assert(space.root_physical != 0u);
    assert(count_used(&pool) == 1u);

    space.active = 0u;
    duckos_page_table_destroy(&space);
    assert(space.root_physical == 0u);
    assert(count_used(&pool) == 0u);
}

static void test_maps_2m_pages_and_splits_only_on_subpage_change(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t physical = 0u;
    uint64_t flags = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) ==
        DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map_2m(
        &space, 0x400000u, 0x200000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);

    /* PML4 + PDPT + PD only; no 4 KiB PT is allocated for this 2 MiB span. */
    assert(count_used(&pool) == 3u);
    assert(duckos_page_table_translate(
        &space, 0x401234u, &physical, &flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x201234u);
    assert((flags & DUCKOS_PAGE_LARGE) != 0u);
    assert((flags & (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
                     DUCKOS_PAGE_NX)) ==
        (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX));

    assert(duckos_page_table_map_2m(
        &space, 0x400000u, 0x400000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_ALREADY_MAPPED);
    assert(duckos_page_table_map_2m(
        &space, 0x600000u, 0x201000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_INVALID_ADDRESS);

    /* Editing one 4 KiB page splits the large leaf and preserves its neighbors. */
    space.active = 1u;
    assert(duckos_page_table_unmap(&space, 0x401000u) ==
        DUCKOS_PAGE_TABLE_OK);
    assert(pool.invalidations == 1u);
    assert(count_used(&pool) == 4u);
    assert(duckos_page_table_translate(
        &space, 0x401000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);
    assert(duckos_page_table_translate(
        &space, 0x402000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x202000u);

    duckos_page_table_destroy(&space);
    assert(space.root_physical != 0u);
    space.active = 0u;
    duckos_page_table_destroy(&space);
    assert(space.root_physical == 0u);
    assert(count_used(&pool) == 0u);
}

static void test_splits_two_megabyte_mapping_before_modifying_one_page(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t *root;
    uint64_t *pdpt;
    uint64_t *pd;
    uint64_t pdpt_physical = 0u;
    uint64_t pd_physical = 0u;
    uint64_t physical = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(&space, 0x401234u, &physical, NULL) ==
        DUCKOS_PAGE_TABLE_NOT_MAPPED);

    root = test_map_page(&pool, space.root_physical);
    pdpt_physical = test_allocate(&pool);
    pd_physical = test_allocate(&pool);
    assert(pdpt_physical != 0u && pd_physical != 0u);
    pdpt = test_map_page(&pool, pdpt_physical);
    pd = test_map_page(&pool, pd_physical);
    assert(pdpt != NULL && pd != NULL);

    root[0] = pdpt_physical | DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE;
    pdpt[0] = pd_physical | DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE;
    pd[2] = 0x800000u | DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
        DUCKOS_PAGE_LARGE | DUCKOS_PAGE_NX;

    assert(duckos_page_table_translate(
        &space, 0x401234u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x801234u);

    assert(duckos_page_table_map(
        &space, 0x401000u, 0x900000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_ALREADY_MAPPED);
    assert(duckos_page_table_unmap(&space, 0x401000u) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &space, 0x401000u, 0x900000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &space, 0x401000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x900000u);
    assert(duckos_page_table_translate(
        &space, 0x402000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x802000u);

    assert(duckos_page_table_unmap(&space, 0x401000u) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &space, 0x402000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x802000u);
    duckos_page_table_destroy(&space);
    assert(count_used(&pool) == 0u);
}


static void test_splits_one_gigabyte_mapping_before_modifying_one_page(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t *root;
    uint64_t *pdpt;
    uint64_t pdpt_physical = 0u;
    uint64_t physical = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    root = test_map_page(&pool, space.root_physical);
    pdpt_physical = test_allocate(&pool);
    assert(pdpt_physical != 0u);
    pdpt = test_map_page(&pool, pdpt_physical);
    assert(pdpt != NULL);

    root[0] = pdpt_physical | DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE;
    pdpt[1] = 0x40000000u | DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
        DUCKOS_PAGE_LARGE | DUCKOS_PAGE_NX;

    assert(duckos_page_table_translate(
        &space, 0x40001234u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x40001234u);

    assert(duckos_page_table_map(
        &space, 0x40001000u, 0x900000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_ALREADY_MAPPED);
    assert(duckos_page_table_unmap(&space, 0x40001000u) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &space, 0x40001000u, 0x900000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &space, 0x40001000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x900000u);
    assert(duckos_page_table_translate(
        &space, 0x40002000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x40002000u);

    duckos_page_table_destroy(&space);
    assert(count_used(&pool) == 0u);
}

static void test_clones_existing_hierarchy_into_owned_pages(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space source = {0};
    duckos_page_table_space clone = {0};
    uint64_t physical = 0u;

    assert(duckos_page_table_create(&source, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &source, 0xffff800000001000ULL, 0x300000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_clone(
        &clone, source.root_physical, 48u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(clone.root_physical != source.root_physical);
    assert(duckos_page_table_translate(
        &clone, 0xffff800000001234ULL, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300234u);

    duckos_page_table_destroy(&clone);
    duckos_page_table_destroy(&source);
    assert(count_used(&pool) == 0u);
}

static void test_map_rolls_back_intermediate_tables_on_exhaustion(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t physical = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    pool.next_page = TEST_PAGE_COUNT - 1u;
    assert(duckos_page_table_map(
        &space, 0x0000400000000000ULL, 0x9000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_USER |
            DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OUT_OF_MEMORY);
    assert(count_used(&pool) == 1u);
    assert(duckos_page_table_translate(
        &space, 0x0000400000000000ULL, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);
    duckos_page_table_destroy(&space);
    assert(count_used(&pool) == 0u);
}

static void test_protect_prevalidates_all_ancestors(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space space = {0};
    uint64_t *root;
    uint64_t *pdpt;
    uint64_t pdpt_physical;
    uint64_t physical = 0u;

    assert(duckos_page_table_create(&space, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &space, 0x4000u, 0x9000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    root = test_map_page(&pool, space.root_physical);
    assert(root != NULL);
    pdpt_physical = root[0] & UINT64_C(0x000ffffffffff000);
    pdpt = test_map_page(&pool, pdpt_physical);
    assert(pdpt != NULL);
    pdpt[0] |= DUCKOS_PAGE_NX;

    assert(duckos_page_table_protect(
        &space, 0x4000u, DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_USER
    ) == DUCKOS_PAGE_TABLE_PERMISSION_CONFLICT);
    assert((root[0] & DUCKOS_PAGE_USER) == 0u);
    assert(duckos_page_table_translate(
        &space, 0x4000u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x9000u);
    duckos_page_table_destroy(&space);
    assert(count_used(&pool) == 0u);
}

static void test_kernel_shared_clone_keeps_supervisor_tree_borrowed(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space kernel = {0};
    duckos_page_table_space process = {0};
    const uint64_t kernel_address = 0xffff800000001000ULL;
    const uint64_t user_address = 0x0000400000000000ULL;
    uint64_t physical = 0u;
    const uint32_t kernel_root_index = test_root_index(kernel_address, 4u);
    const uint64_t kernel_bit =
        UINT64_C(1) << (kernel_root_index & 63u);

    assert(duckos_page_table_create(&kernel, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &kernel, kernel_address, 0x300000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    const uint32_t kernel_pages = count_used(&pool);

    assert(duckos_page_table_clone_kernel_shared(
        &process, kernel.root_physical, 48u, 4u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(process.root_physical != kernel.root_physical);
    assert((process.borrowed_root_entries[kernel_root_index >> 6u] & kernel_bit) != 0u);
    assert(duckos_page_table_root_slot_available(&process, user_address));

    assert(duckos_page_table_translate(
        &process, kernel_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300000u);
    assert(duckos_page_table_map(
        &process, kernel_address + 0x1000u, 0x301000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_UNSUPPORTED);
    assert(duckos_page_table_unmap(&process, kernel_address) ==
        DUCKOS_PAGE_TABLE_UNSUPPORTED);
    assert(duckos_page_table_protect(
        &process, kernel_address,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_UNSUPPORTED);

    assert(duckos_page_table_map(
        &process, user_address, 0x500000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_USER | DUCKOS_PAGE_WRITABLE |
            DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &kernel, user_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);
    assert(duckos_page_table_unmap(&process, user_address) == DUCKOS_PAGE_TABLE_OK);

    duckos_page_table_destroy(&process);
    assert(count_used(&pool) == kernel_pages);
    assert(duckos_page_table_translate(
        &kernel, kernel_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x300000u);
    duckos_page_table_destroy(&kernel);
    assert(count_used(&pool) == 0u);
}

static void test_kernel_clone_rejects_inherited_user_mappings(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space kernel = {0};
    duckos_page_table_space process = {0};
    uint64_t physical = 0u;
    const uint64_t user_address = 0x4000u;

    assert(duckos_page_table_create(&kernel, 48u, 1, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &kernel, user_address, 0x5000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_USER | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    const uint32_t kernel_pages = count_used(&pool);

    assert(duckos_page_table_clone_kernel_shared(
        &process, kernel.root_physical, 48u, 4u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_UNSUPPORTED);
    assert(process.root_physical == 0u);
    assert(count_used(&pool) == kernel_pages);
    assert(duckos_page_table_translate(
        &kernel, user_address, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x5000u);

    duckos_page_table_destroy(&kernel);
    assert(count_used(&pool) == 0u);
}

static void test_rejects_writable_executable_and_unsupported_nx(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space no_nx = {0};

    assert(duckos_page_table_create(&no_nx, 48u, 0, &ops) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &no_nx, 0x1000u, 0x5000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_INVALID_FLAGS);
    assert(duckos_page_table_map(
        &no_nx, 0x1000u, 0x5000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_map(
        &no_nx, 0x2000u, 0x6000u,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_INVALID_FLAGS);
    duckos_page_table_destroy(&no_nx);
    assert(count_used(&pool) == 0u);
}

static void test_five_level_address_space(void) {
    reset_pool();
    const duckos_page_table_ops ops = test_ops(&pool);
    duckos_page_table_space source = {0};
    duckos_page_table_space clone = {0};
    const uint64_t virtual_address = UINT64_C(0x0001000000000000);
    const uint64_t page_flags =
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX;
    uint64_t physical = 0u;

    assert(duckos_page_table_create_with_levels(
        &source, 48u, 5u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(source.paging_levels == 5u);
    assert(duckos_page_table_map(
        &source, virtual_address, 0x9000u, page_flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_translate(
        &source, virtual_address + 0x123u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x9123u);

    assert(duckos_page_table_clone_with_levels(
        &clone, source.root_physical, 48u, 5u, 1, &ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(clone.paging_levels == 5u);
    assert(duckos_page_table_translate(
        &clone, virtual_address + 0x321u, &physical, NULL
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(physical == 0x9321u);

    assert(duckos_page_table_map(
        &source, UINT64_C(0x0100000000000000), 0xa000u, page_flags
    ) == DUCKOS_PAGE_TABLE_INVALID_ADDRESS);

    duckos_page_table_destroy(&clone);
    duckos_page_table_destroy(&source);
    assert(count_used(&pool) == 0u);
}

int main(void) {
    test_canonical_addresses();
    test_five_level_canonical_addresses();
    test_five_level_map_protect_unmap_and_clone();
    test_map_translate_protect_and_unmap();
    test_five_level_address_space();
    test_maps_2m_pages_and_splits_only_on_subpage_change();
    test_splits_two_megabyte_mapping_before_modifying_one_page();
    test_splits_one_gigabyte_mapping_before_modifying_one_page();
    test_clones_existing_hierarchy_into_owned_pages();
    test_map_rolls_back_intermediate_tables_on_exhaustion();
    test_protect_prevalidates_all_ancestors();
    test_kernel_shared_clone_keeps_supervisor_tree_borrowed();
    test_kernel_clone_rejects_inherited_user_mappings();
    test_rejects_writable_executable_and_unsupported_nx();
    puts("DAK x86_64 page-table conformance passed");
    return 0;
}
