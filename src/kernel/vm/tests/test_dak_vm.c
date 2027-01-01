#include "dak_vm.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_FRAME_COUNT 16u
#define TEST_MAPPING_COUNT 32u
#define TEST_PHYSICAL_BASE UINT64_C(0x01000000)

typedef struct fake_memory {
    uint8_t pages[TEST_FRAME_COUNT][(size_t)DAK_VM_PAGE_SIZE];
    uint8_t used[TEST_FRAME_COUNT];
    uint8_t fail_allocations;
    uint8_t reserved[7];
    uint64_t allocations;
    uint64_t releases;
} fake_memory;

typedef struct fake_mapping {
    uint64_t virtual_address;
    uint64_t physical_address;
    uint32_t protection;
    uint8_t used;
    uint8_t reserved[3];
} fake_mapping;

typedef struct fake_page_tables {
    fake_mapping mappings[TEST_MAPPING_COUNT];
    uint32_t map_calls;
    uint32_t fail_on_map_call;
} fake_page_tables;

static int fake_frame_index(uint64_t physical_address)
{
    if (physical_address < TEST_PHYSICAL_BASE) return -1;
    const uint64_t offset = physical_address - TEST_PHYSICAL_BASE;
    if ((offset & (DAK_VM_PAGE_SIZE - UINT64_C(1))) != 0u)
        return -1;
    const uint64_t index = offset / DAK_VM_PAGE_SIZE;
    return index < TEST_FRAME_COUNT ? (int)index : -1;
}

static int fake_allocate_zeroed_page(void *opaque, uint64_t *physical_address)
{
    fake_memory *memory = (fake_memory *)opaque;
    if (memory == NULL || physical_address == NULL ||
        memory->fail_allocations != 0u) {
        return 0;
    }
    for (uint32_t i = 0u; i < TEST_FRAME_COUNT; ++i) {
        if (memory->used[i] != 0u) continue;
        memory->used[i] = 1u;
        for (uint32_t byte = 0u; byte < (uint32_t)DAK_VM_PAGE_SIZE; ++byte)
            memory->pages[i][byte] = 0u;
        *physical_address = TEST_PHYSICAL_BASE +
            (uint64_t)i * DAK_VM_PAGE_SIZE;
        ++memory->allocations;
        return 1;
    }
    return 0;
}

static void fake_release_page(void *opaque, uint64_t physical_address)
{
    fake_memory *memory = (fake_memory *)opaque;
    const int index = fake_frame_index(physical_address);
    assert(memory != NULL);
    assert(index >= 0);
    assert(memory->used[(uint32_t)index] != 0u);
    memory->used[(uint32_t)index] = 0u;
    ++memory->releases;
}

static int fake_copy_page(
    void *opaque,
    uint64_t destination,
    uint64_t source
)
{
    fake_memory *memory = (fake_memory *)opaque;
    const int destination_index = fake_frame_index(destination);
    const int source_index = fake_frame_index(source);
    if (memory == NULL || destination_index < 0 || source_index < 0 ||
        memory->used[(uint32_t)destination_index] == 0u ||
        memory->used[(uint32_t)source_index] == 0u) {
        return 0;
    }
    for (uint32_t byte = 0u; byte < (uint32_t)DAK_VM_PAGE_SIZE; ++byte) {
        memory->pages[(uint32_t)destination_index][byte] =
            memory->pages[(uint32_t)source_index][byte];
    }
    return 1;
}

static fake_mapping *fake_find_mapping(
    fake_page_tables *tables,
    uint64_t virtual_address
)
{
    for (uint32_t i = 0u; i < TEST_MAPPING_COUNT; ++i) {
        if (tables->mappings[i].used != 0u &&
            tables->mappings[i].virtual_address == virtual_address) {
            return &tables->mappings[i];
        }
    }
    return NULL;
}

static int fake_map_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint32_t protection
)
{
    fake_page_tables *tables = (fake_page_tables *)opaque;
    if (tables == NULL) return 0;
    ++tables->map_calls;
    if (tables->fail_on_map_call != 0u &&
        tables->map_calls == tables->fail_on_map_call) {
        return 0;
    }
    if (fake_find_mapping(tables, virtual_address) != NULL) return 0;
    for (uint32_t i = 0u; i < TEST_MAPPING_COUNT; ++i) {
        fake_mapping *mapping = &tables->mappings[i];
        if (mapping->used != 0u) continue;
        mapping->virtual_address = virtual_address;
        mapping->physical_address = physical_address;
        mapping->protection = protection;
        mapping->used = 1u;
        return 1;
    }
    return 0;
}

static int fake_unmap_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t *physical_address
)
{
    fake_page_tables *tables = (fake_page_tables *)opaque;
    fake_mapping *mapping;
    if (tables == NULL || physical_address == NULL) return 0;
    mapping = fake_find_mapping(tables, virtual_address);
    if (mapping == NULL) return 0;
    *physical_address = mapping->physical_address;
    mapping->used = 0u;
    return 1;
}

static int fake_protect_page(
    void *opaque,
    uint64_t virtual_address,
    uint32_t protection
)
{
    fake_page_tables *tables = (fake_page_tables *)opaque;
    fake_mapping *mapping;
    if (tables == NULL) return 0;
    mapping = fake_find_mapping(tables, virtual_address);
    if (mapping == NULL) return 0;
    mapping->protection = protection;
    return 1;
}

static int fake_replace_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t old_physical,
    uint64_t new_physical,
    uint32_t protection
)
{
    fake_page_tables *tables = (fake_page_tables *)opaque;
    fake_mapping *mapping;
    if (tables == NULL) return 0;
    mapping = fake_find_mapping(tables, virtual_address);
    if (mapping == NULL || mapping->physical_address != old_physical)
        return 0;
    mapping->physical_address = new_physical;
    mapping->protection = protection;
    return 1;
}

static void initialize_test_space(
    dak_vm_space *space,
    dak_vm_manager *manager,
    fake_page_tables *tables,
    uint64_t generation
)
{
    const dak_vm_space_ops ops = {
        .context = tables,
        .map_page = fake_map_page,
        .unmap_page = fake_unmap_page,
        .protect_page = fake_protect_page,
        .replace_page = fake_replace_page
    };
    assert(dak_vm_space_init(space, manager, &ops, generation) == DAK_VM_OK);
}

static void test_region_validation(
    dak_vm_space *space,
    uint32_t *private_region
)
{
    assert(dak_vm_space_add_region(
        space, UINT64_C(0x40000000), UINT64_C(0x40002000),
        DAK_VM_PROT_READ | DAK_VM_PROT_WRITE | DAK_VM_PROT_USER,
        DAK_VM_REGION_PRIVATE, private_region
    ) == DAK_VM_OK);
    assert(dak_vm_space_add_region(
        space, UINT64_C(0x40001000), UINT64_C(0x40003000),
        DAK_VM_PROT_READ | DAK_VM_PROT_USER,
        DAK_VM_REGION_PRIVATE, &(uint32_t){0u}
    ) == DAK_VM_INVALID_RANGE);
    assert(dak_vm_space_add_region(
        space, UINT64_C(0x41000000), UINT64_C(0x41001000),
        DAK_VM_PROT_READ | DAK_VM_PROT_WRITE | DAK_VM_PROT_EXEC |
            DAK_VM_PROT_USER,
        DAK_VM_REGION_PRIVATE, &(uint32_t){0u}
    ) == DAK_VM_PERMISSION_DENIED);
    assert(dak_vm_space_add_region(
        space, UINT64_C(0x42000000), UINT64_C(0x42001001),
        DAK_VM_PROT_READ | DAK_VM_PROT_USER,
        DAK_VM_REGION_PRIVATE, &(uint32_t){0u}
    ) == DAK_VM_INVALID_RANGE);
}

static void test_demand_cow_oom_and_release(void)
{
    fake_memory memory = {0};
    fake_page_tables parent_tables = {0};
    fake_page_tables child_tables = {0};
    dak_vm_manager manager;
    dak_vm_space parent;
    dak_vm_space child;
    dak_vm_stats stats;
    dak_vm_memory_ops memory_ops = {
        .context = &memory,
        .allocate_zeroed_page = fake_allocate_zeroed_page,
        .release_page = fake_release_page,
        .copy_page = fake_copy_page
    };
    uint32_t private_region = 0u;
    uint32_t shared_region = 0u;
    uint32_t readonly_region = 0u;
    uint32_t guard_region = 0u;

    assert(dak_vm_manager_init(&manager, &memory_ops) == DAK_VM_OK);
    initialize_test_space(&parent, &manager, &parent_tables, 1u);
    initialize_test_space(&child, &manager, &child_tables, 1u);
    test_region_validation(&parent, &private_region);

    assert(dak_vm_space_add_region(
        &parent, UINT64_C(0x50000000), UINT64_C(0x50001000),
        DAK_VM_PROT_READ | DAK_VM_PROT_WRITE | DAK_VM_PROT_USER,
        DAK_VM_REGION_SHARED, &shared_region
    ) == DAK_VM_OK);
    assert(dak_vm_space_add_region(
        &parent, UINT64_C(0x60000000), UINT64_C(0x60001000),
        DAK_VM_PROT_READ | DAK_VM_PROT_USER,
        DAK_VM_REGION_PRIVATE, &readonly_region
    ) == DAK_VM_OK);
    assert(dak_vm_space_add_region(
        &parent, UINT64_C(0x70000000), UINT64_C(0x70001000),
        0u, DAK_VM_REGION_GUARD, &guard_region
    ) == DAK_VM_OK);

    /* Demand read maps a zero-filled page only on first access. */
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x40000025), DAK_VM_PF_USER
    ) == DAK_VM_OK);
    fake_mapping *parent_private =
        fake_find_mapping(&parent_tables, UINT64_C(0x40000000));
    assert(parent_private != NULL);
    assert((parent_private->protection & DAK_VM_PROT_WRITE) != 0u);
    int private_index = fake_frame_index(parent_private->physical_address);
    assert(private_index >= 0);
    assert(memory.pages[(uint32_t)private_index][37u] == 0u);
    memory.pages[(uint32_t)private_index][37u] = UINT8_C(0x5a);

    /* Shared and read-only VMAs also fault pages in lazily. */
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x50000000),
        DAK_VM_PF_USER | DAK_VM_PF_WRITE
    ) == DAK_VM_OK);
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x60000000), DAK_VM_PF_USER
    ) == DAK_VM_OK);

    /* OOM is explicit and never converted into a successful mapping. */
    memory.fail_allocations = 1u;
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x40001000), DAK_VM_PF_USER
    ) == DAK_VM_OUT_OF_MEMORY);
    memory.fail_allocations = 0u;
    assert(fake_find_mapping(&parent_tables, UINT64_C(0x40001000)) == NULL);

    /* A failed child map rolls back earlier mappings and parent COW protection. */
    child_tables.fail_on_map_call = 2u;
    assert(dak_vm_space_clone_cow(&parent, &child) == DAK_VM_PROVIDER_ERROR);
    assert(child.mapping_count == 0u && child.region_count == 0u);
    parent_private = fake_find_mapping(&parent_tables, UINT64_C(0x40000000));
    assert(parent_private != NULL);
    assert((parent_private->protection & DAK_VM_PROT_WRITE) != 0u);
    assert(dak_vm_manager_get_stats(&manager, &stats) == DAK_VM_OK);
    assert(stats.shared_references == 0u);
    child_tables.fail_on_map_call = 0u;
    child_tables.map_calls = 0u;

    /* Clone maps the same physical pages read-only for private writable VMAs. */
    assert(dak_vm_space_clone_cow(&parent, &child) == DAK_VM_OK);
    parent_private = fake_find_mapping(&parent_tables, UINT64_C(0x40000000));
    fake_mapping *child_private =
        fake_find_mapping(&child_tables, UINT64_C(0x40000000));
    assert(parent_private != NULL && child_private != NULL);
    assert(parent_private->physical_address == child_private->physical_address);
    assert((parent_private->protection & DAK_VM_PROT_WRITE) == 0u);
    assert((child_private->protection & DAK_VM_PROT_WRITE) == 0u);
    assert(fake_find_mapping(&parent_tables, UINT64_C(0x50000000))->protection ==
           fake_find_mapping(&child_tables, UINT64_C(0x50000000))->protection);

    /* Child write copies the shared COW page and preserves the parent's bytes. */
    assert(dak_vm_resolve_page_fault(
        &child, UINT64_C(0x40000025),
        DAK_VM_PF_PRESENT | DAK_VM_PF_WRITE | DAK_VM_PF_USER
    ) == DAK_VM_OK);
    parent_private = fake_find_mapping(&parent_tables, UINT64_C(0x40000000));
    child_private = fake_find_mapping(&child_tables, UINT64_C(0x40000000));
    assert(parent_private != NULL && child_private != NULL);
    assert(parent_private->physical_address != child_private->physical_address);
    private_index = fake_frame_index(parent_private->physical_address);
    int child_index = fake_frame_index(child_private->physical_address);
    assert(private_index >= 0 && child_index >= 0);
    assert(memory.pages[(uint32_t)private_index][37u] == UINT8_C(0x5a));
    assert(memory.pages[(uint32_t)child_index][37u] == UINT8_C(0x5a));
    assert((child_private->protection & DAK_VM_PROT_WRITE) != 0u);

    /* The last owner promotes its COW page without allocating another frame. */
    const uint64_t allocations_before_parent_write = memory.allocations;
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x40000025),
        DAK_VM_PF_PRESENT | DAK_VM_PF_WRITE | DAK_VM_PF_USER
    ) == DAK_VM_OK);
    assert(memory.allocations == allocations_before_parent_write);
    parent_private = fake_find_mapping(&parent_tables, UINT64_C(0x40000000));
    assert(parent_private != NULL);
    assert((parent_private->protection & DAK_VM_PROT_WRITE) != 0u);

    /* Shared writable pages remain shared; read-only and guard VMAs reject writes. */
    fake_mapping *parent_shared =
        fake_find_mapping(&parent_tables, UINT64_C(0x50000000));
    fake_mapping *child_shared =
        fake_find_mapping(&child_tables, UINT64_C(0x50000000));
    assert(parent_shared != NULL && child_shared != NULL);
    assert(parent_shared->physical_address == child_shared->physical_address);
    assert((parent_shared->protection & DAK_VM_PROT_WRITE) != 0u);
    assert((child_shared->protection & DAK_VM_PROT_WRITE) != 0u);
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x60000000),
        DAK_VM_PF_PRESENT | DAK_VM_PF_WRITE | DAK_VM_PF_USER
    ) == DAK_VM_PERMISSION_DENIED);
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x70000000), DAK_VM_PF_USER
    ) == DAK_VM_PERMISSION_DENIED);
    assert(dak_vm_resolve_page_fault(
        &parent, UINT64_C(0x40000000),
        DAK_VM_PF_RESERVED | DAK_VM_PF_USER
    ) == DAK_VM_UNSUPPORTED_FAULT);

    assert(dak_vm_space_remove_region(&parent, private_region) == DAK_VM_BUSY);
    assert(dak_vm_manager_get_stats(&manager, &stats) == DAK_VM_OK);
    assert(stats.frames_allocated == 4u);
    assert(stats.resident_frames == 4u);
    assert(stats.oom_events == 1u);
    assert(stats.cow_faults == 2u);
    assert(stats.cow_copy_faults == 1u);
    assert(stats.rejected_faults >= 3u);
    assert(stats.shared_references == 2u);

    assert(dak_vm_space_destroy(&child) == DAK_VM_OK);
    assert(dak_vm_space_destroy(&parent) == DAK_VM_OK);
    assert(dak_vm_manager_get_stats(&manager, &stats) == DAK_VM_OK);
    assert(stats.resident_frames == 0u);
    assert(stats.shared_references == 0u);
    assert(memory.allocations == memory.releases);
    (void)shared_region;
    (void)readonly_region;
    (void)guard_region;
}

int main(void)
{
    test_demand_cow_oom_and_release();
    (void)puts("DAK VM demand/COW/OOM tests passed");
    return 0;
}
