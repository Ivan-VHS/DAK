#include "address_space.h"
#include "paging.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_PHYSICAL_PAGES 512u
#define TEST_KERNEL_DATA_FRAME (UINT64_C(0x1ff) * DAK_FRAME_PAGE_SIZE)

_Alignas(DAK_FRAME_PAGE_SIZE) static uint8_t physical_memory
    [TEST_PHYSICAL_PAGES - 1u][DAK_FRAME_PAGE_SIZE];
static uint8_t physical_used[TEST_PHYSICAL_PAGES];
static duckos_page_table_space *active_space;

static uint64_t test_hhdm_offset(void)
{
    return (uint64_t)(uintptr_t)&physical_memory[0][0] - DAK_FRAME_PAGE_SIZE;
}

dakos_frame_allocator_status dakos_frame_allocator_allocate(
    dakos_frame_allocator *allocator,
    uint64_t *physical_address
)
{
    (void)allocator;
    if (physical_address == NULL) return DAK_FRAME_ALLOCATOR_INVALID_ARGUMENT;
    for (uint32_t frame = 1u; frame < TEST_PHYSICAL_PAGES; ++frame) {
        if (physical_used[frame] == 0u) {
            physical_used[frame] = 1u;
            *physical_address = (uint64_t)frame * DAK_FRAME_PAGE_SIZE;
            return DAK_FRAME_ALLOCATOR_OK;
        }
    }
    return DAK_FRAME_ALLOCATOR_EXHAUSTED;
}

dakos_frame_allocator_status dakos_frame_allocator_release(
    dakos_frame_allocator *allocator,
    uint64_t physical_address,
    uint64_t page_count
)
{
    (void)allocator;
    if (page_count != 1u || physical_address == 0u ||
        (physical_address & (DAK_FRAME_PAGE_SIZE - 1u)) != 0u) {
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    }
    const uint64_t frame = physical_address / DAK_FRAME_PAGE_SIZE;
    if (frame >= TEST_PHYSICAL_PAGES || physical_used[frame] == 0u)
        return DAK_FRAME_ALLOCATOR_INVALID_FREE;
    physical_used[frame] = 0u;
    return DAK_FRAME_ALLOCATOR_OK;
}

int duckos_x86_paging_activate_space(duckos_page_table_space *space)
{
    if (space == NULL || space->root_physical == 0u) return 0;
    if (active_space != NULL) active_space->active = 0u;
    active_space = space;
    space->active = 1u;
    return 1;
}

static uint64_t test_allocate_table(void *context)
{
    uint64_t physical = 0u;
    if (dakos_frame_allocator_allocate(
            (dakos_frame_allocator *)context, &physical
        ) != DAK_FRAME_ALLOCATOR_OK) return 0u;
    return physical;
}

static void test_release_table(void *context, uint64_t physical)
{
    (void)dakos_frame_allocator_release(
        (dakos_frame_allocator *)context, physical, 1u
    );
}

static uint64_t *test_map_table(void *context, uint64_t physical)
{
    const uint64_t offset = test_hhdm_offset();
    (void)context;
    if (physical == 0u || physical >=
        (uint64_t)(TEST_PHYSICAL_PAGES * DAK_FRAME_PAGE_SIZE)) return NULL;
    return (uint64_t *)(uintptr_t)(offset + physical);
}

static void test_invalidate(void *context, uint64_t virtual_address)
{
    (void)context;
    (void)virtual_address;
}

static duckos_page_table_ops make_test_page_ops(dakos_frame_allocator *frames)
{
    duckos_page_table_ops ops = {
        .context = frames,
        .allocate_page = test_allocate_table,
        .release_page = test_release_table,
        .map_page = test_map_table,
        .invalidate_page = test_invalidate
    };
    return ops;
}

static dak_address_path make_key(uint16_t terminal)
{
    dak_address_path path = {{0u}, 0u};
    for (uint32_t i = 0u; i < DAK_ADDRESS_FABRIC_LEVELS; ++i)
        path.index[i] = (uint16_t)((i * 29u + 11u) % DAK_ADDRESS_FABRIC_FANOUT);
    path.index[127] = terminal;
    return path;
}

static uint32_t count_allocated_frames(void)
{
    uint32_t count = 0u;
    for (uint32_t i = 1u; i < TEST_PHYSICAL_PAGES; ++i)
        if (physical_used[i] != 0u) ++count;
    return count;
}

static void test_private_user_windows_over_shared_kernel_map(uint8_t paging_levels)
{
    static dakos_frame_allocator frames;
    duckos_page_table_space kernel = {0};
    duckos_page_table_ops kernel_ops = make_test_page_ops(&frames);
    dak_x86_address_space process_a = {0};
    dak_x86_address_space process_b = {0};
    dak_address_path key_a = make_key(71u);
    dak_address_path key_b = make_key(72u);
    dak_address_path byte_key = key_a;
    uint64_t address_a = 0u;
    uint64_t address_b = 0u;
    uint64_t address_second = 0u;
    uint64_t physical_a = 0u;
    uint64_t physical_b = 0u;
    uint64_t resolved_address = 0u;
    uint64_t resolved_physical = 0u;
    uint64_t flags = 0u;
    uint64_t pte_flags = 0u;
    uint32_t baseline_frames;

    for (uint32_t i = 0u; i < TEST_PHYSICAL_PAGES; ++i) physical_used[i] = 0u;
    physical_used[TEST_KERNEL_DATA_FRAME / DAK_FRAME_PAGE_SIZE] = 1u;
    assert(duckos_page_table_create_with_levels(
        &kernel, 48u, paging_levels, 1, &kernel_ops
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(kernel.paging_levels == paging_levels);
    assert(duckos_page_table_map(
        &kernel, 0xffff800000001000ULL, TEST_KERNEL_DATA_FRAME,
        DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(duckos_page_table_root_slot_available(
        &kernel, DAK_X86_ADDRESS_SPACE_BASE
    ));
    baseline_frames = count_allocated_frames();

    assert(dak_x86_address_space_init(
        &process_a, &kernel, &frames, test_hhdm_offset(), 16u
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(dak_x86_address_space_init(
        &process_b, &kernel, &frames, test_hhdm_offset(), 16u
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(process_a.hardware.root_physical != process_b.hardware.root_physical);
    assert(process_a.hardware.root_physical != kernel.root_physical);
    assert(process_b.hardware.root_physical != kernel.root_physical);
    assert(process_a.hardware.paging_levels == paging_levels);
    assert(process_b.hardware.paging_levels == paging_levels);
    assert(process_a.mmu_target.paging_levels == paging_levels);
    assert(process_b.mmu_target.paging_levels == paging_levels);

    assert(dak_x86_address_space_map(
        &process_a, &key_a,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER,
        &address_a
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(dak_x86_address_space_map(
        &process_b, &key_a,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER,
        &address_b
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(address_a == address_b);
    const uint32_t frames_after_first_pair = count_allocated_frames();
    assert(dak_x86_address_space_map(
        &process_a, &key_a,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER,
        &address_second
    ) == DAK_X86_ADDRESS_SPACE_ALREADY_MAPPED);
    assert(count_allocated_frames() == frames_after_first_pair);

    byte_key.offset = 0x345u;
    assert(dak_x86_address_space_resolve(
        &process_a, &byte_key, &resolved_address, &physical_a, &flags
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(resolved_address == address_a + 0x345u);
    assert((flags & (DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER)) ==
        (DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER));
    assert(dak_x86_address_space_resolve(
        &process_b, &byte_key, &resolved_address, &physical_b, NULL
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(physical_a != physical_b);

    assert(duckos_page_table_translate(
        &process_a.hardware, address_a, &resolved_physical, &pte_flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert(resolved_physical ==
        (physical_a & ~(uint64_t)(DAK_FRAME_PAGE_SIZE - 1u)));
    assert((pte_flags & (DUCKOS_PAGE_USER | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX)) ==
        (DUCKOS_PAGE_USER | DUCKOS_PAGE_WRITABLE | DUCKOS_PAGE_NX));
    assert(duckos_page_table_translate(
        &kernel, address_a, &resolved_physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);

    assert(dak_x86_address_space_map(
        &process_a, &key_b, DAK_ADDRESS_READ | DAK_ADDRESS_USER,
        &address_second
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(address_second == address_a + DAK_ADDRESS_FABRIC_PAGE_SIZE);
    assert(dak_x86_address_space_resolve(
        &process_b, &key_b, &resolved_address, &resolved_physical, NULL
    ) == DAK_X86_ADDRESS_SPACE_NOT_MAPPED);
    assert(duckos_page_table_translate(
        &process_b.hardware, address_second, &resolved_physical, NULL
    ) == DUCKOS_PAGE_TABLE_NOT_MAPPED);

    assert(dak_x86_address_space_protect(
        &process_a, &key_a, DAK_ADDRESS_READ | DAK_ADDRESS_EXEC | DAK_ADDRESS_USER
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert(dak_x86_address_space_protect(
        &process_a, &key_a,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC | DAK_ADDRESS_USER
    ) == DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED);
    byte_key.offset = 0u;
    assert(dak_x86_address_space_resolve(
        &process_a, &byte_key, &resolved_address, &resolved_physical, &flags
    ) == DAK_X86_ADDRESS_SPACE_OK);
    assert((flags & DAK_ADDRESS_EXEC) != 0u &&
        (flags & DAK_ADDRESS_WRITE) == 0u);
    assert(duckos_page_table_translate(
        &process_a.hardware, address_a, &resolved_physical, &pte_flags
    ) == DUCKOS_PAGE_TABLE_OK);
    assert((pte_flags & DUCKOS_PAGE_NX) == 0u &&
        (pte_flags & DUCKOS_PAGE_WRITABLE) == 0u);

    assert(dak_x86_address_space_unmap(&process_a, &key_b) ==
        DAK_X86_ADDRESS_SPACE_OK);
    assert(dak_x86_address_space_resolve(
        &process_b, &key_a, &resolved_address, &resolved_physical, NULL
    ) == DAK_X86_ADDRESS_SPACE_OK);

    assert(dak_x86_address_space_activate(&process_a) == DAK_X86_ADDRESS_SPACE_OK);
    assert(process_a.hardware.active != 0u && kernel.active == 0u);
    assert(dak_x86_address_space_destroy(&process_a) == DAK_X86_ADDRESS_SPACE_ACTIVE);
    assert(dak_x86_address_space_activate(&process_b) == DAK_X86_ADDRESS_SPACE_OK);
    assert(process_a.hardware.active == 0u && process_b.hardware.active != 0u);
    assert(duckos_x86_paging_activate_space(&kernel));
    assert(process_b.hardware.active == 0u && kernel.active != 0u);

    assert(dak_x86_address_space_destroy(&process_a) == DAK_X86_ADDRESS_SPACE_OK);
    assert(dak_x86_address_space_destroy(&process_b) == DAK_X86_ADDRESS_SPACE_OK);
    assert(count_allocated_frames() == baseline_frames);
    kernel.active = 0u; /* The host harness has no live CR3 to protect. */
    duckos_page_table_destroy(&kernel);
    assert(count_allocated_frames() == 1u);
    active_space = NULL;
    physical_used[TEST_KERNEL_DATA_FRAME / DAK_FRAME_PAGE_SIZE] = 0u;
    assert(count_allocated_frames() == 0u);
}

int main(void)
{
    test_private_user_windows_over_shared_kernel_map(4u);
    test_private_user_windows_over_shared_kernel_map(5u);
    puts("DAK x86_64 128-level address-space integration tests passed");
    return 0;
}
