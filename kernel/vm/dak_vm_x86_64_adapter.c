#include "dak_vm_x86_64_adapter.h"

#include "paging.h"

#include <stddef.h>
#include <stdint.h>

static volatile uint8_t *physical_page(
    const dak_vm_x86_64_memory_context *context,
    uint64_t physical_address
)
{
    if (context == NULL || physical_address > (uint64_t)UINTPTR_MAX ||
        context->hhdm_offset > (uint64_t)UINTPTR_MAX - physical_address) {
        return NULL;
    }
    return (volatile uint8_t *)(uintptr_t)(
        context->hhdm_offset + physical_address
    );
}

static int allocate_zeroed_page(void *opaque, uint64_t *physical_address)
{
    dak_vm_x86_64_memory_context *context =
        (dak_vm_x86_64_memory_context *)opaque;
    uint64_t physical = 0u;
    volatile uint8_t *destination;

    if (context == NULL || context->frames == NULL ||
        physical_address == NULL ||
        dakos_frame_allocator_allocate(context->frames, &physical) !=
            DAK_FRAME_ALLOCATOR_OK) {
        return 0;
    }
    destination = physical_page(context, physical);
    if (destination == NULL) {
        (void)dakos_frame_allocator_release(context->frames, physical, 1u);
        return 0;
    }
    for (uint32_t i = 0u; i < (uint32_t)DAK_VM_PAGE_SIZE; ++i)
        destination[i] = 0u;
    *physical_address = physical;
    return 1;
}

static void release_page(void *opaque, uint64_t physical_address)
{
    dak_vm_x86_64_memory_context *context =
        (dak_vm_x86_64_memory_context *)opaque;
    if (context == NULL || context->frames == NULL) return;
    (void)dakos_frame_allocator_release(
        context->frames, physical_address, 1u);
}

static int copy_page(
    void *opaque,
    uint64_t destination_physical,
    uint64_t source_physical
)
{
    dak_vm_x86_64_memory_context *context =
        (dak_vm_x86_64_memory_context *)opaque;
    volatile uint8_t *destination;
    volatile uint8_t *source;

    if (destination_physical == source_physical) return 0;
    destination = physical_page(context, destination_physical);
    source = physical_page(context, source_physical);
    if (destination == NULL || source == NULL) return 0;

    for (uint32_t i = 0u; i < (uint32_t)DAK_VM_PAGE_SIZE; ++i)
        destination[i] = source[i];
    return 1;
}

static int protection_to_page_flags(
    const dak_vm_x86_64_space_context *context,
    uint32_t protection,
    uint64_t *page_flags
)
{
    uint64_t flags = DUCKOS_PAGE_PRESENT;

    if (context == NULL || page_flags == NULL || context->nx_enabled == 0u ||
        (protection & ~DAK_VM_PROT_MASK) != 0u ||
        (protection & DAK_VM_PROT_USER) == 0u ||
        (protection & (DAK_VM_PROT_WRITE | DAK_VM_PROT_EXEC)) ==
            (DAK_VM_PROT_WRITE | DAK_VM_PROT_EXEC)) {
        return 0;
    }
    if ((protection & DAK_VM_PROT_WRITE) != 0u)
        flags |= DUCKOS_PAGE_WRITABLE;
    if ((protection & DAK_VM_PROT_USER) != 0u)
        flags |= DUCKOS_PAGE_USER;
    if ((protection & DAK_VM_PROT_EXEC) == 0u)
        flags |= DUCKOS_PAGE_NX;
    *page_flags = flags;
    return 1;
}

static int map_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint32_t protection
)
{
    dak_vm_x86_64_space_context *context =
        (dak_vm_x86_64_space_context *)opaque;
    uint64_t flags = 0u;

    if (context == NULL || context->page_tables == NULL ||
        (virtual_address & (DAK_VM_PAGE_SIZE - UINT64_C(1))) != 0u ||
        (physical_address & (DAK_VM_PAGE_SIZE - UINT64_C(1))) != 0u ||
        !duckos_page_table_is_canonical(virtual_address) ||
        !protection_to_page_flags(context, protection, &flags)) {
        return 0;
    }
    return duckos_page_table_map(
        context->page_tables, virtual_address, physical_address, flags
    ) == DUCKOS_PAGE_TABLE_OK;
}

static int unmap_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t *physical_address
)
{
    dak_vm_x86_64_space_context *context =
        (dak_vm_x86_64_space_context *)opaque;
    uint64_t physical = 0u;
    uint64_t flags = 0u;

    if (context == NULL || context->page_tables == NULL ||
        physical_address == NULL ||
        duckos_page_table_translate(
            context->page_tables, virtual_address, &physical, &flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        duckos_page_table_unmap(
            context->page_tables, virtual_address
        ) != DUCKOS_PAGE_TABLE_OK) {
        return 0;
    }
    *physical_address = physical & ~(DAK_VM_PAGE_SIZE - UINT64_C(1));
    return 1;
}

static int protect_page(
    void *opaque,
    uint64_t virtual_address,
    uint32_t protection
)
{
    dak_vm_x86_64_space_context *context =
        (dak_vm_x86_64_space_context *)opaque;
    uint64_t flags = 0u;

    if (context == NULL || context->page_tables == NULL ||
        !protection_to_page_flags(context, protection, &flags)) {
        return 0;
    }
    return duckos_page_table_protect(
        context->page_tables, virtual_address, flags
    ) == DUCKOS_PAGE_TABLE_OK;
}

static int replace_page(
    void *opaque,
    uint64_t virtual_address,
    uint64_t old_physical,
    uint64_t new_physical,
    uint32_t protection
)
{
    dak_vm_x86_64_space_context *context =
        (dak_vm_x86_64_space_context *)opaque;
    uint64_t current_physical = 0u;
    uint64_t old_flags = 0u;
    uint64_t new_flags = 0u;

    if (context == NULL || context->page_tables == NULL ||
        (old_physical & (DAK_VM_PAGE_SIZE - UINT64_C(1))) != 0u ||
        (new_physical & (DAK_VM_PAGE_SIZE - UINT64_C(1))) != 0u ||
        !protection_to_page_flags(context, protection, &new_flags) ||
        duckos_page_table_translate(
            context->page_tables, virtual_address,
            &current_physical, &old_flags
        ) != DUCKOS_PAGE_TABLE_OK ||
        (current_physical & ~(DAK_VM_PAGE_SIZE - UINT64_C(1))) !=
            old_physical) {
        return 0;
    }

    if (duckos_page_table_unmap(
            context->page_tables, virtual_address) != DUCKOS_PAGE_TABLE_OK) {
        return 0;
    }
    if (duckos_page_table_map(
            context->page_tables, virtual_address, new_physical,
            new_flags) == DUCKOS_PAGE_TABLE_OK) {
        return 1;
    }

    /* Restore the original mapping before reporting failure. */
    return duckos_page_table_map(
        context->page_tables, virtual_address, old_physical,
        old_flags & ~(DUCKOS_PAGE_LARGE | DUCKOS_PAGE_ACCESSED |
                      DUCKOS_PAGE_DIRTY)) == DUCKOS_PAGE_TABLE_OK ? 0 : 0;
}

dak_vm_status dak_vm_x86_64_memory_ops_init(
    dak_vm_x86_64_memory_context *context,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    dak_vm_memory_ops *ops
)
{
    if (context == NULL || frames == NULL || ops == NULL ||
        hhdm_offset > (uint64_t)UINTPTR_MAX) {
        return DAK_VM_INVALID_ARGUMENT;
    }
    context->frames = frames;
    context->hhdm_offset = hhdm_offset;
    ops->context = context;
    ops->allocate_zeroed_page = allocate_zeroed_page;
    ops->release_page = release_page;
    ops->copy_page = copy_page;
    return DAK_VM_OK;
}

dak_vm_status dak_vm_x86_64_space_ops_init(
    dak_vm_x86_64_space_context *context,
    duckos_page_table_space *page_tables,
    dak_vm_space_ops *ops
)
{
    if (context == NULL || page_tables == NULL || ops == NULL ||
        duckos_x86_paging_nx_enabled() == 0) {
        return DAK_VM_UNSUPPORTED_FAULT;
    }
    context->page_tables = page_tables;
    context->nx_enabled = 1u;
    for (uint32_t i = 0u; i < sizeof(context->reserved); ++i)
        context->reserved[i] = 0u;
    ops->context = context;
    ops->map_page = map_page;
    ops->unmap_page = unmap_page;
    ops->protect_page = protect_page;
    ops->replace_page = replace_page;
    return DAK_VM_OK;
}
