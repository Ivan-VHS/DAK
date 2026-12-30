#include "address_space.h"

#include "paging.h"

#include <stddef.h>
#include <stdint.h>

#define DAK_ADDRESS_NODE_SLOT_SIZE 320u
#define DAK_ADDRESS_NODE_SLOT_ALIGNMENT 16u
#define DAK_ADDRESS_SLAB_PAGE_SIZE DAK_ADDRESS_FABRIC_PAGE_SIZE
#define DAK_ADDRESS_SLAB_HEADER_ALIGNMENT 16u
#define DAK_ADDRESS_SLAB_MAX_MAPPINGS 4096u

struct dak_x86_address_space_slab {
    struct dak_x86_address_space_slab *next;
    void *free_head;
    uint64_t physical_address;
    uint32_t used_slots;
    uint32_t slot_count;
    uint32_t first_slot_offset;
    uint32_t reserved;
};

static uint64_t align_up_size(uint64_t value, uint64_t alignment)
{
    return (value + alignment - 1u) & ~(alignment - 1u);
}

static uint64_t *map_physical_page(
    const dak_x86_address_space *space,
    uint64_t physical_address
)
{
    if (space == NULL || physical_address > (uint64_t)UINTPTR_MAX ||
        space->hhdm_offset > (uint64_t)UINTPTR_MAX - physical_address) {
        return NULL;
    }
    return (uint64_t *)(uintptr_t)(space->hhdm_offset + physical_address);
}

static uint64_t allocate_table_page(void *context)
{
    dak_x86_address_space *space = context;
    uint64_t physical_address = 0u;
    if (space == NULL || space->frames == NULL ||
        dakos_frame_allocator_allocate(space->frames, &physical_address) !=
            DAK_FRAME_ALLOCATOR_OK) {
        return 0u;
    }
    return physical_address;
}

static void release_table_page(void *context, uint64_t physical_address)
{
    dak_x86_address_space *space = context;
    if (space == NULL || space->frames == NULL) return;
    (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
}

static uint64_t *map_table_page(void *context, uint64_t physical_address)
{
    return map_physical_page((const dak_x86_address_space *)context, physical_address);
}

static void invalidate_page(void *context, uint64_t virtual_address)
{
    (void)context;
#if defined(DAK_X86_ADDRESS_SPACE_HOST_TEST)
    /* Host tests use fake page tables; privileged TLB operations are forbidden. */
    (void)virtual_address;
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    __asm__ volatile ("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
#else
    (void)virtual_address;
#endif
}

static int zero_physical_page(
    const dak_x86_address_space *space,
    uint64_t physical_address
)
{
    uint64_t *words = map_physical_page(space, physical_address);
    if (words == NULL) return 0;
    for (uint32_t i = 0u; i < DAK_ADDRESS_SLAB_PAGE_SIZE / sizeof(uint64_t); ++i)
        words[i] = 0u;
    return 1;
}

static dak_x86_address_space_slab *allocate_slab(dak_x86_address_space *space)
{
    uint64_t physical_address = 0u;
    dak_x86_address_space_slab *slab;
    uint8_t *page;

    if (space->slab_count >= space->slab_limit ||
        dakos_frame_allocator_allocate(space->frames, &physical_address) !=
            DAK_FRAME_ALLOCATOR_OK) {
        return NULL;
    }
    if (physical_address > (uint64_t)UINTPTR_MAX ||
        space->hhdm_offset > (uint64_t)UINTPTR_MAX - physical_address) {
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        return NULL;
    }
    page = (uint8_t *)(uintptr_t)(space->hhdm_offset + physical_address);
    if (!zero_physical_page(space, physical_address)) {
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        return NULL;
    }

    slab = (dak_x86_address_space_slab *)(void *)page;
    slab->next = space->slabs;
    slab->physical_address = physical_address;
    slab->used_slots = 0u;
    slab->first_slot_offset = (uint32_t)align_up_size(
        sizeof(*slab), DAK_ADDRESS_SLAB_HEADER_ALIGNMENT
    );
    slab->slot_count = (uint32_t)(
        (DAK_ADDRESS_SLAB_PAGE_SIZE - slab->first_slot_offset) /
        DAK_ADDRESS_NODE_SLOT_SIZE
    );
    slab->reserved = 0u;
    if (slab->slot_count == 0u) {
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        return NULL;
    }

    slab->free_head = NULL;
    for (uint32_t i = 0u; i < slab->slot_count; ++i) {
        void *slot = page + slab->first_slot_offset +
            (size_t)i * DAK_ADDRESS_NODE_SLOT_SIZE;
        *(void **)slot = slab->free_head;
        slab->free_head = slot;
    }
    space->slabs = slab;
    ++space->slab_count;
    return slab;
}

static void *allocate_node(void *context, size_t size, size_t alignment)
{
    dak_x86_address_space *space = context;
    dak_x86_address_space_slab *slab;
    void *node;

    if (space == NULL || size == 0u || size > DAK_ADDRESS_NODE_SLOT_SIZE ||
        alignment == 0u || alignment > DAK_ADDRESS_NODE_SLOT_ALIGNMENT ||
        (alignment & (alignment - 1u)) != 0u) {
        return NULL;
    }
    for (slab = space->slabs; slab != NULL; slab = slab->next) {
        if (slab->free_head != NULL) break;
    }
    if (slab == NULL) slab = allocate_slab(space);
    if (slab == NULL || slab->free_head == NULL) return NULL;

    node = slab->free_head;
    slab->free_head = *(void **)node;
    ++slab->used_slots;
    return node;
}

static void release_node(void *context, void *node)
{
    dak_x86_address_space *space = context;
    dak_x86_address_space_slab **link;
    uintptr_t address = (uintptr_t)node;

    if (space == NULL || node == NULL) return;
    link = &space->slabs;
    while (*link != NULL) {
        dak_x86_address_space_slab *slab = *link;
        const uintptr_t begin = (uintptr_t)slab + slab->first_slot_offset;
        const uintptr_t end = (uintptr_t)slab + DAK_ADDRESS_SLAB_PAGE_SIZE;
        if (address >= begin && address < end &&
            ((address - begin) % DAK_ADDRESS_NODE_SLOT_SIZE) == 0u) {
            *(void **)node = slab->free_head;
            slab->free_head = node;
            if (slab->used_slots != 0u) --slab->used_slots;
            if (slab->used_slots == 0u) {
                const uint64_t physical_address = slab->physical_address;
                *link = slab->next;
                if (space->slab_count != 0u) --space->slab_count;
                (void)dakos_frame_allocator_release(
                    space->frames, physical_address, 1u
                );
            }
            return;
        }
        link = &slab->next;
    }
}

static dak_address_fabric_ops fabric_ops(dak_x86_address_space *space)
{
    dak_address_fabric_ops ops = {
        .context = space,
        .allocate_node = allocate_node,
        .release_node = release_node
    };
    return ops;
}

static duckos_page_table_ops page_table_ops(dak_x86_address_space *space)
{
    duckos_page_table_ops ops = {
        .context = space,
        .allocate_page = allocate_table_page,
        .release_page = release_table_page,
        .map_page = map_table_page,
        .invalidate_page = invalidate_page
    };
    return ops;
}

static uint64_t mmu_mapping_flags(uint64_t flags)
{
    uint64_t result = PL_X86_64_MAP_READ | PL_X86_64_MAP_USER;
    if ((flags & DAK_ADDRESS_WRITE) != 0u) result |= PL_X86_64_MAP_WRITE;
    if ((flags & DAK_ADDRESS_EXEC) != 0u) result |= PL_X86_64_MAP_EXECUTE;
    return result;
}

static pl_x86_64_status validate_user_mapping(
    const dak_x86_address_space *space,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t flags
)
{
    if (space == NULL) return PL_X86_64_INVALID_ARGUMENT;
    return pl_x86_64_mapping_validate(
        &space->mmu_target,
        virtual_address,
        physical_address,
        DAK_ADDRESS_FABRIC_PAGE_SIZE,
        mmu_mapping_flags(flags)
    );
}

static int valid_user_flags(const dak_x86_address_space *space, uint64_t flags)
{
    if (space == NULL || (flags & ~DAK_ADDRESS_FLAGS_MASK) != 0u ||
        (flags & (DAK_ADDRESS_READ | DAK_ADDRESS_USER)) !=
            (DAK_ADDRESS_READ | DAK_ADDRESS_USER)) return 0;
    if ((flags & (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) ==
        (DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)) return 0;
    if (pl_x86_64_mmu_target_validate(&space->mmu_target) != PL_X86_64_OK)
        return 0;
    /* Without NX, only executable read-only mappings are admissible. */
    if (space->supports_nx == 0u &&
        ((flags & DAK_ADDRESS_EXEC) == 0u ||
         (flags & DAK_ADDRESS_WRITE) != 0u)) return 0;
    return 1;
}

static uint64_t hardware_flags(
    const dak_x86_address_space *space,
    uint64_t flags
)
{
    uint64_t result = DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_USER;
    if ((flags & DAK_ADDRESS_WRITE) != 0u) result |= DUCKOS_PAGE_WRITABLE;
    if (space->supports_nx != 0u && (flags & DAK_ADDRESS_EXEC) == 0u)
        result |= DUCKOS_PAGE_NX;
    return result;
}

static int reserve_slot(dak_x86_address_space *space, uint32_t *slot_out)
{
    for (uint32_t scanned = 0u; scanned < space->mapping_limit; ++scanned) {
        const uint32_t slot = (space->next_hint + scanned) % space->mapping_limit;
        const uint64_t bit = UINT64_C(1) << (slot & 63u);
        if ((space->occupied[slot >> 6u] & bit) == 0u) {
            space->occupied[slot >> 6u] |= bit;
            space->next_hint = (slot + 1u) % space->mapping_limit;
            *slot_out = slot;
            return 1;
        }
    }
    return 0;
}

static void release_slot(dak_x86_address_space *space, uint32_t slot)
{
    space->occupied[slot >> 6u] &= ~(UINT64_C(1) << (slot & 63u));
    if (slot < space->next_hint) space->next_hint = slot;
}

static int slot_is_used(const dak_x86_address_space *space, uint32_t slot)
{
    return (space->occupied[slot >> 6u] & (UINT64_C(1) << (slot & 63u))) != 0u;
}

static uint64_t slot_address(const dak_x86_address_space *space, uint32_t slot)
{
    return space->virtual_base + (uint64_t)slot * DAK_ADDRESS_FABRIC_PAGE_SIZE;
}

dak_x86_address_space_status dak_x86_address_space_init(
    dak_x86_address_space *space,
    const duckos_page_table_space *kernel_template,
    dakos_frame_allocator *frames,
    uint64_t hhdm_offset,
    uint32_t mapping_limit
)
{
    dak_address_fabric_ops logical_ops;
    duckos_page_table_ops hardware_ops;
    uint64_t node_limit;

    if (space == NULL || kernel_template == NULL || frames == NULL ||
        space->initialized != 0u || kernel_template->root_physical == 0u ||
        mapping_limit == 0u || mapping_limit > DAK_X86_ADDRESS_SPACE_MAX_MAPPINGS ||
        hhdm_offset > (uint64_t)UINTPTR_MAX) {
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    }
    {
        const pl_x86_64_mmu_target target = {
            .abi_version = PL_X86_64_MMU_ABI_VERSION,
            .struct_size = (uint32_t)sizeof(pl_x86_64_mmu_target),
            .paging_levels = kernel_template->paging_levels,
            .physical_address_bits = kernel_template->physical_address_bits,
            .nx_enabled = kernel_template->supports_nx,
            .reserved = {0u, 0u, 0u, 0u, 0u}
        };
        if (pl_x86_64_mmu_target_validate(&target) != PL_X86_64_OK ||
            !duckos_page_table_is_canonical_for_levels(
                DAK_X86_ADDRESS_SPACE_BASE, kernel_template->paging_levels)) {
            return DAK_X86_ADDRESS_SPACE_UNSUPPORTED;
        }
        space->mmu_target = target;
    }
    if (!duckos_page_table_root_slot_available(
            kernel_template, DAK_X86_ADDRESS_SPACE_BASE
        )) return DAK_X86_ADDRESS_SPACE_UNSUPPORTED;

    space->frames = frames;
    space->hhdm_offset = hhdm_offset;
    space->virtual_base = DAK_X86_ADDRESS_SPACE_BASE;
    space->mapping_limit = mapping_limit;
    space->next_hint = 0u;
    space->mapped_pages = 0u;
    space->slabs = NULL;
    space->slab_count = 0u;
    space->slab_limit = (mapping_limit * 2u + 11u) / 12u;
    space->supports_nx = kernel_template->supports_nx != 0u ? 1u : 0u;
    space->initialized = 0u;
    for (uint32_t i = 0u; i < 64u; ++i) space->occupied[i] = 0u;
    for (uint32_t i = 0u; i < sizeof(space->reserved); ++i) space->reserved[i] = 0u;

    hardware_ops = page_table_ops(space);
    const duckos_page_table_status clone_status = duckos_page_table_clone_kernel_shared(
        &space->hardware,
        kernel_template->root_physical,
        kernel_template->physical_address_bits,
        kernel_template->paging_levels,
        kernel_template->supports_nx,
        &hardware_ops
    );
    if (clone_status != DUCKOS_PAGE_TABLE_OK) {
        if (clone_status == DUCKOS_PAGE_TABLE_OUT_OF_MEMORY)
            return DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY;
        if (clone_status == DUCKOS_PAGE_TABLE_UNSUPPORTED)
            return DAK_X86_ADDRESS_SPACE_UNSUPPORTED;
        if (clone_status == DUCKOS_PAGE_TABLE_INVALID_ARGUMENT ||
            clone_status == DUCKOS_PAGE_TABLE_INVALID_ADDRESS)
            return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    logical_ops = fabric_ops(space);
    node_limit = (uint64_t)mapping_limit * 2u - 1u;
    const dak_address_fabric_status fabric_status = dak_address_fabric_init(
        &space->logical,
        kernel_template->physical_address_bits,
        node_limit,
        &logical_ops
    );
    if (fabric_status != DAK_ADDRESS_FABRIC_OK) {
        duckos_page_table_destroy(&space->hardware);
        return fabric_status == DAK_ADDRESS_FABRIC_OUT_OF_MEMORY ?
            DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY : DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    space->initialized = 1u;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_map(
    dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t flags,
    uint64_t *linear_address
)
{
    uint32_t slot = 0u;
    uint64_t physical_address = 0u;
    uint64_t virtual_address;
    dak_address_fabric_status fabric_status;
    duckos_page_table_status page_status;

    if (space == NULL || space->initialized == 0u || path == NULL ||
        linear_address == NULL) return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (path->offset != 0u || !valid_user_flags(space, flags))
        return DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED;
    {
        uint64_t existing_physical = 0u;
        const dak_address_fabric_status lookup = dak_address_fabric_lookup(
            &space->logical, path, &existing_physical, NULL, NULL
        );
        if (lookup == DAK_ADDRESS_FABRIC_OK)
            return DAK_X86_ADDRESS_SPACE_ALREADY_MAPPED;
        if (lookup == DAK_ADDRESS_FABRIC_INVALID_PATH)
            return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
        if (lookup != DAK_ADDRESS_FABRIC_NOT_MAPPED)
            return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }
    if (space->mapped_pages >= space->mapping_limit || !reserve_slot(space, &slot))
        return DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY;

    virtual_address = slot_address(space, slot);
    if (dakos_frame_allocator_allocate(space->frames, &physical_address) !=
        DAK_FRAME_ALLOCATOR_OK) {
        release_slot(space, slot);
        return DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY;
    }
    {
        const pl_x86_64_status mmu_status = validate_user_mapping(
            space, virtual_address, physical_address, flags
        );
        if (mmu_status != PL_X86_64_OK) {
            (void)dakos_frame_allocator_release(
                space->frames, physical_address, 1u
            );
            release_slot(space, slot);
            if (mmu_status == PL_X86_64_PERMISSION_DENIED)
                return DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED;
            if (mmu_status == PL_X86_64_UNSUPPORTED)
                return DAK_X86_ADDRESS_SPACE_UNSUPPORTED;
            return DAK_X86_ADDRESS_SPACE_CORRUPT;
        }
    }
    if (!zero_physical_page(space, physical_address)) {
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        release_slot(space, slot);
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    page_status = duckos_page_table_map(
        &space->hardware, virtual_address, physical_address, hardware_flags(space, flags)
    );
    if (page_status != DUCKOS_PAGE_TABLE_OK) {
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        release_slot(space, slot);
        return page_status == DUCKOS_PAGE_TABLE_ALREADY_MAPPED ?
            DAK_X86_ADDRESS_SPACE_ALREADY_MAPPED :
            (page_status == DUCKOS_PAGE_TABLE_OUT_OF_MEMORY ?
                DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY : DAK_X86_ADDRESS_SPACE_CORRUPT);
    }

    fabric_status = dak_address_fabric_map_bound(
        &space->logical, path, physical_address, flags, virtual_address
    );
    if (fabric_status != DAK_ADDRESS_FABRIC_OK) {
        (void)duckos_page_table_unmap(&space->hardware, virtual_address);
        (void)dakos_frame_allocator_release(space->frames, physical_address, 1u);
        release_slot(space, slot);
        if (fabric_status == DAK_ADDRESS_FABRIC_ALREADY_MAPPED)
            return DAK_X86_ADDRESS_SPACE_ALREADY_MAPPED;
        return fabric_status == DAK_ADDRESS_FABRIC_OUT_OF_MEMORY ?
            DAK_X86_ADDRESS_SPACE_OUT_OF_MEMORY : DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    ++space->mapped_pages;
    *linear_address = virtual_address;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_resolve(
    const dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t *linear_address,
    uint64_t *physical_address,
    uint64_t *effective_flags
)
{
    uint64_t logical_physical = 0u;
    uint64_t binding = 0u;
    uint64_t flags = 0u;
    uint64_t hardware_physical = 0u;
    uint64_t hardware_access = 0u;

    if (space == NULL || space->initialized == 0u || path == NULL ||
        linear_address == NULL || physical_address == NULL)
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    const dak_address_fabric_status lookup = dak_address_fabric_lookup(
        &space->logical, path, &logical_physical, &flags, &binding
    );
    if (lookup == DAK_ADDRESS_FABRIC_INVALID_PATH)
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (lookup == DAK_ADDRESS_FABRIC_NOT_MAPPED)
        return DAK_X86_ADDRESS_SPACE_NOT_MAPPED;
    if (lookup != DAK_ADDRESS_FABRIC_OK)
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    if (binding == 0u || (binding & DAK_ADDRESS_FABRIC_OFFSET_MASK) != 0u ||
        binding > UINT64_MAX - path->offset) return DAK_X86_ADDRESS_SPACE_CORRUPT;
    if (validate_user_mapping(
            space,
            binding,
            logical_physical & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
            flags
        ) != PL_X86_64_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;

    if (binding < space->virtual_base ||
        binding - space->virtual_base >=
            (uint64_t)space->mapping_limit * DAK_ADDRESS_FABRIC_PAGE_SIZE ||
        ((binding - space->virtual_base) & DAK_ADDRESS_FABRIC_OFFSET_MASK) != 0u ||
        !slot_is_used(space, (uint32_t)((binding - space->virtual_base) /
            DAK_ADDRESS_FABRIC_PAGE_SIZE)) ||
        duckos_page_table_translate(
            &space->hardware, binding + path->offset,
            &hardware_physical, &hardware_access
        ) != DUCKOS_PAGE_TABLE_OK || hardware_physical != logical_physical ||
        (hardware_access & DUCKOS_PAGE_USER) == 0u ||
        (((flags & DAK_ADDRESS_WRITE) != 0u) !=
         ((hardware_access & DUCKOS_PAGE_WRITABLE) != 0u)) ||
        (space->supports_nx != 0u &&
         (((flags & DAK_ADDRESS_EXEC) == 0u) !=
          ((hardware_access & DUCKOS_PAGE_NX) != 0u))) ||
        (space->supports_nx == 0u && (flags & DAK_ADDRESS_EXEC) == 0u)) {
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    *linear_address = binding + path->offset;
    *physical_address = logical_physical;
    if (effective_flags != NULL) *effective_flags = flags;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_protect(
    dak_x86_address_space *space,
    const dak_address_path *path,
    uint64_t flags
)
{
    uint64_t linear_address = 0u;
    uint64_t physical_address = 0u;
    uint64_t old_flags = 0u;

    if (space == NULL || space->initialized == 0u || path == NULL)
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (path->offset != 0u || !valid_user_flags(space, flags))
        return DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED;
    if (dak_x86_address_space_resolve(
            space, path, &linear_address, &physical_address, &old_flags
        ) != DAK_X86_ADDRESS_SPACE_OK) return DAK_X86_ADDRESS_SPACE_NOT_MAPPED;
    {
        const pl_x86_64_status mmu_status = validate_user_mapping(
            space,
            linear_address & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
            physical_address & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
            flags
        );
        if (mmu_status != PL_X86_64_OK)
            return mmu_status == PL_X86_64_PERMISSION_DENIED
                ? DAK_X86_ADDRESS_SPACE_PERMISSION_DENIED
                : DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    if (duckos_page_table_protect(
            &space->hardware, linear_address, hardware_flags(space, flags)
        ) != DUCKOS_PAGE_TABLE_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
    if (dak_address_fabric_protect(&space->logical, path, flags) !=
        DAK_ADDRESS_FABRIC_OK) {
        (void)duckos_page_table_protect(
            &space->hardware, linear_address, hardware_flags(space, old_flags)
        );
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }
    (void)physical_address;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_unmap(
    dak_x86_address_space *space,
    const dak_address_path *path
)
{
    uint64_t linear_address = 0u;
    uint64_t physical_address = 0u;
    uint64_t flags = 0u;
    uint64_t pte_flags = 0u;
    uint32_t slot;

    if (space == NULL || space->initialized == 0u || path == NULL)
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (path->offset != 0u) return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (dak_x86_address_space_resolve(
            space, path, &linear_address, &physical_address, &flags
        ) != DAK_X86_ADDRESS_SPACE_OK) return DAK_X86_ADDRESS_SPACE_NOT_MAPPED;
    if (linear_address < space->virtual_base ||
        ((linear_address - space->virtual_base) & DAK_ADDRESS_FABRIC_OFFSET_MASK) != 0u)
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    slot = (uint32_t)((linear_address - space->virtual_base) /
        DAK_ADDRESS_FABRIC_PAGE_SIZE);
    if (slot >= space->mapping_limit || !slot_is_used(space, slot))
        return DAK_X86_ADDRESS_SPACE_CORRUPT;

    if (duckos_page_table_translate(
            &space->hardware, linear_address, &physical_address, &pte_flags
        ) != DUCKOS_PAGE_TABLE_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
    if (duckos_page_table_unmap(&space->hardware, linear_address) !=
        DUCKOS_PAGE_TABLE_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
    if (dak_address_fabric_unmap(&space->logical, path) != DAK_ADDRESS_FABRIC_OK) {
        (void)duckos_page_table_map(
            &space->hardware, linear_address,
            physical_address & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
            pte_flags & (DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
                         DUCKOS_PAGE_USER | DUCKOS_PAGE_NX)
        );
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    }

    if (dakos_frame_allocator_release(
            space->frames,
            physical_address & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
            1u
        ) != DAK_FRAME_ALLOCATOR_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
    release_slot(space, slot);
    if (space->mapped_pages != 0u) --space->mapped_pages;
    (void)flags;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_activate(
    dak_x86_address_space *space
)
{
    if (space == NULL || space->initialized == 0u)
        return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (!duckos_x86_paging_activate_space(&space->hardware))
        return DAK_X86_ADDRESS_SPACE_CORRUPT;
    return DAK_X86_ADDRESS_SPACE_OK;
}

dak_x86_address_space_status dak_x86_address_space_destroy(
    dak_x86_address_space *space
)
{
    if (space == NULL) return DAK_X86_ADDRESS_SPACE_INVALID_ARGUMENT;
    if (space->initialized == 0u) return DAK_X86_ADDRESS_SPACE_OK;
    if (space->hardware.active != 0u) return DAK_X86_ADDRESS_SPACE_ACTIVE;

    for (uint32_t slot = 0u; slot < space->mapping_limit; ++slot) {
        uint64_t physical_address = 0u;
        if (!slot_is_used(space, slot)) continue;
        if (duckos_page_table_translate(
                &space->hardware, slot_address(space, slot),
                &physical_address, NULL
            ) != DUCKOS_PAGE_TABLE_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
        if (duckos_page_table_unmap(
                &space->hardware, slot_address(space, slot)
            ) != DUCKOS_PAGE_TABLE_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
        if (dakos_frame_allocator_release(
                space->frames,
                physical_address & ~(uint64_t)DAK_ADDRESS_FABRIC_OFFSET_MASK,
                1u
            ) != DAK_FRAME_ALLOCATOR_OK) return DAK_X86_ADDRESS_SPACE_CORRUPT;
        release_slot(space, slot);
    }

    dak_address_fabric_destroy(&space->logical);
    duckos_page_table_destroy(&space->hardware);
    if (space->hardware.root_physical != 0u)
        return DAK_X86_ADDRESS_SPACE_CORRUPT;

    space->frames = NULL;
    space->slabs = NULL;
    space->mmu_target = (pl_x86_64_mmu_target){0};
    space->hhdm_offset = 0u;
    space->virtual_base = 0u;
    space->mapped_pages = 0u;
    space->mapping_limit = 0u;
    space->next_hint = 0u;
    space->slab_count = 0u;
    space->slab_limit = 0u;
    space->supports_nx = 0u;
    space->initialized = 0u;
    return DAK_X86_ADDRESS_SPACE_OK;
}
