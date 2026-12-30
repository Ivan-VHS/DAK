#include "dak_vm.h"

#include <limits.h>
#include <stddef.h>

static void manager_lock(dak_vm_manager *manager)
{
    while (atomic_flag_test_and_set_explicit(
        &manager->lock, memory_order_acquire)) {
    }
}

static void manager_unlock(dak_vm_manager *manager)
{
    atomic_flag_clear_explicit(&manager->lock, memory_order_release);
}

static int page_aligned(uint64_t address)
{
    return (address & (DAK_VM_PAGE_SIZE - UINT64_C(1))) == 0u;
}

static dak_vm_region *find_region(dak_vm_space *space, uint64_t address)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i) {
        dak_vm_region *region = &space->regions[i];
        if (region->used != 0u &&
            address >= region->start && address < region->end) {
            return region;
        }
    }
    return NULL;
}

static dak_vm_region *find_region_by_id(dak_vm_space *space, uint32_t id)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i) {
        dak_vm_region *region = &space->regions[i];
        if (region->used != 0u && region->id == id) return region;
    }
    return NULL;
}

static dak_vm_mapping *find_mapping(dak_vm_space *space, uint64_t address)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        dak_vm_mapping *mapping = &space->mappings[i];
        if (mapping->used != 0u && mapping->virtual_address == address)
            return mapping;
    }
    return NULL;
}

static dak_vm_mapping *find_free_mapping(dak_vm_space *space)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        if (space->mappings[i].used == 0u) return &space->mappings[i];
    }
    return NULL;
}

static dak_vm_frame_record *find_frame(
    dak_vm_manager *manager,
    uint64_t physical_address
)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_FRAMES; ++i) {
        dak_vm_frame_record *frame = &manager->frames[i];
        if (frame->used != 0u &&
            frame->physical_address == physical_address) {
            return frame;
        }
    }
    return NULL;
}

static dak_vm_frame_record *find_free_frame_record(dak_vm_manager *manager)
{
    for (uint32_t i = 0u; i < DAK_VM_MAX_FRAMES; ++i) {
        if (manager->frames[i].used == 0u) return &manager->frames[i];
    }
    return NULL;
}

static dak_vm_status allocate_frame_locked(
    dak_vm_manager *manager,
    uint64_t *physical_address
)
{
    dak_vm_frame_record *record;
    uint64_t physical = 0u;

    if (physical_address == NULL) return DAK_VM_INVALID_ARGUMENT;
    record = find_free_frame_record(manager);
    if (record == NULL) return DAK_VM_CAPACITY_EXHAUSTED;

    if (!manager->memory.allocate_zeroed_page(
            manager->memory.context, &physical)) {
        ++manager->stats.oom_events;
        return DAK_VM_OUT_OF_MEMORY;
    }
    if (physical == 0u || !page_aligned(physical)) {
        if (physical != 0u)
            manager->memory.release_page(manager->memory.context, physical);
        return DAK_VM_PROVIDER_ERROR;
    }
    if (find_frame(manager, physical) != NULL)
        return DAK_VM_PROVIDER_ERROR;

    record->physical_address = physical;
    record->references = 1u;
    record->used = 1u;
    record->reserved[0] = 0u;
    record->reserved[1] = 0u;
    record->reserved[2] = 0u;
    ++manager->frame_slots_used;
    ++manager->stats.frames_allocated;
    ++manager->stats.resident_frames;
    *physical_address = physical;
    return DAK_VM_OK;
}

static dak_vm_status add_frame_reference_locked(
    dak_vm_manager *manager,
    uint64_t physical_address
)
{
    dak_vm_frame_record *record = find_frame(manager, physical_address);
    if (record == NULL || record->references == 0u)
        return DAK_VM_CORRUPT;
    if (record->references == UINT32_MAX)
        return DAK_VM_CAPACITY_EXHAUSTED;

    ++record->references;
    ++manager->stats.shared_references;
    return DAK_VM_OK;
}

static dak_vm_status drop_frame_reference_locked(
    dak_vm_manager *manager,
    uint64_t physical_address
)
{
    dak_vm_frame_record *record = find_frame(manager, physical_address);
    if (record == NULL || record->references == 0u)
        return DAK_VM_CORRUPT;

    if (record->references > 1u) {
        --record->references;
        if (manager->stats.shared_references != 0u)
            --manager->stats.shared_references;
        return DAK_VM_OK;
    }

    manager->memory.release_page(manager->memory.context, physical_address);
    record->used = 0u;
    record->physical_address = 0u;
    record->references = 0u;
    --manager->frame_slots_used;
    --manager->stats.resident_frames;
    ++manager->stats.frames_released;
    return DAK_VM_OK;
}

static void clear_mapping(dak_vm_mapping *mapping)
{
    mapping->used = 0u;
    mapping->virtual_address = 0u;
    mapping->physical_address = 0u;
    mapping->protection = 0u;
    mapping->region_id = 0u;
    mapping->state = 0u;
    mapping->rollback_protection = 0u;
    mapping->rollback_state = 0u;
    mapping->rollback_valid = 0u;
    mapping->reserved = 0u;
}

static dak_vm_status validate_region(
    uint64_t start,
    uint64_t end,
    uint32_t protection,
    uint32_t type
)
{
    if (!page_aligned(start) || !page_aligned(end) || start >= end)
        return DAK_VM_INVALID_RANGE;
    if ((protection & ~DAK_VM_PROT_MASK) != 0u)
        return DAK_VM_INVALID_ARGUMENT;
    if ((protection & (DAK_VM_PROT_WRITE | DAK_VM_PROT_EXEC)) ==
        (DAK_VM_PROT_WRITE | DAK_VM_PROT_EXEC)) {
        return DAK_VM_PERMISSION_DENIED;
    }
    if (type != DAK_VM_REGION_PRIVATE &&
        type != DAK_VM_REGION_SHARED &&
        type != DAK_VM_REGION_GUARD) {
        return DAK_VM_INVALID_ARGUMENT;
    }
    if (type == DAK_VM_REGION_GUARD && protection != 0u)
        return DAK_VM_INVALID_ARGUMENT;
    if (type != DAK_VM_REGION_GUARD &&
        (protection & (DAK_VM_PROT_READ | DAK_VM_PROT_WRITE |
                       DAK_VM_PROT_EXEC)) == 0u) {
        return DAK_VM_INVALID_ARGUMENT;
    }
    if ((protection & DAK_VM_PROT_USER) != 0u &&
        (start < DAK_VM_USER_MIN || end > DAK_VM_USER_MAX)) {
        return DAK_VM_INVALID_RANGE;
    }
    return DAK_VM_OK;
}

dak_vm_status dak_vm_manager_init(
    dak_vm_manager *manager,
    const dak_vm_memory_ops *memory_ops
)
{
    if (manager == NULL || memory_ops == NULL ||
        memory_ops->allocate_zeroed_page == NULL ||
        memory_ops->release_page == NULL ||
        memory_ops->copy_page == NULL) {
        return DAK_VM_INVALID_ARGUMENT;
    }

    atomic_flag_clear_explicit(&manager->lock, memory_order_release);
    manager->memory = *memory_ops;
    manager->frame_slots_used = 0u;
    manager->stats.frames_allocated = 0u;
    manager->stats.frames_released = 0u;
    manager->stats.resident_frames = 0u;
    manager->stats.shared_references = 0u;
    manager->stats.demand_faults = 0u;
    manager->stats.cow_faults = 0u;
    manager->stats.cow_copy_faults = 0u;
    manager->stats.oom_events = 0u;
    manager->stats.rejected_faults = 0u;
    for (uint32_t i = 0u; i < DAK_VM_MAX_FRAMES; ++i) {
        manager->frames[i].physical_address = 0u;
        manager->frames[i].references = 0u;
        manager->frames[i].used = 0u;
    }
    manager->initialized = 1u;
    manager->reserved[0] = 0u;
    manager->reserved[1] = 0u;
    manager->reserved[2] = 0u;
    return DAK_VM_OK;
}

dak_vm_status dak_vm_space_init(
    dak_vm_space *space,
    dak_vm_manager *manager,
    const dak_vm_space_ops *space_ops,
    uint64_t generation
)
{
    if (space == NULL || manager == NULL || manager->initialized == 0u ||
        space_ops == NULL || space_ops->map_page == NULL ||
        space_ops->unmap_page == NULL || space_ops->protect_page == NULL ||
        space_ops->replace_page == NULL || generation == 0u) {
        return DAK_VM_INVALID_ARGUMENT;
    }

    space->manager = manager;
    space->ops = *space_ops;
    space->generation = generation;
    space->region_count = 0u;
    space->mapping_count = 0u;
    space->next_region_id = 1u;
    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i)
        space->regions[i].used = 0u;
    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i)
        clear_mapping(&space->mappings[i]);
    space->initialized = 1u;
    space->reserved[0] = 0u;
    space->reserved[1] = 0u;
    space->reserved[2] = 0u;
    return DAK_VM_OK;
}

dak_vm_status dak_vm_space_add_region(
    dak_vm_space *space,
    uint64_t start,
    uint64_t end,
    uint32_t protection,
    uint32_t type,
    uint32_t *region_id
)
{
    dak_vm_region *free_region = NULL;
    dak_vm_status status;

    if (space == NULL || space->initialized == 0u || region_id == NULL)
        return DAK_VM_INVALID_ARGUMENT;
    status = validate_region(start, end, protection, type);
    if (status != DAK_VM_OK) return status;

    manager_lock(space->manager);
    if (space->next_region_id == 0u) {
        manager_unlock(space->manager);
        return DAK_VM_CAPACITY_EXHAUSTED;
    }
    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i) {
        dak_vm_region *region = &space->regions[i];
        if (region->used == 0u) {
            if (free_region == NULL) free_region = region;
            continue;
        }
        if (start < region->end && region->start < end) {
            manager_unlock(space->manager);
            return DAK_VM_INVALID_RANGE;
        }
    }
    if (free_region == NULL) {
        manager_unlock(space->manager);
        return DAK_VM_CAPACITY_EXHAUSTED;
    }

    free_region->start = start;
    free_region->end = end;
    free_region->protection = protection;
    free_region->type = type;
    free_region->id = space->next_region_id++;
    free_region->used = 1u;
    free_region->reserved[0] = 0u;
    free_region->reserved[1] = 0u;
    free_region->reserved[2] = 0u;
    ++space->region_count;
    *region_id = free_region->id;
    manager_unlock(space->manager);
    return DAK_VM_OK;
}

dak_vm_status dak_vm_space_remove_region(
    dak_vm_space *space,
    uint32_t region_id
)
{
    dak_vm_region *region;

    if (space == NULL || space->initialized == 0u || region_id == 0u)
        return DAK_VM_INVALID_ARGUMENT;

    manager_lock(space->manager);
    region = find_region_by_id(space, region_id);
    if (region == NULL) {
        manager_unlock(space->manager);
        return DAK_VM_NOT_MAPPED;
    }
    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        const dak_vm_mapping *mapping = &space->mappings[i];
        if (mapping->used != 0u && mapping->region_id == region_id) {
            manager_unlock(space->manager);
            return DAK_VM_BUSY;
        }
    }
    region->used = 0u;
    --space->region_count;
    manager_unlock(space->manager);
    return DAK_VM_OK;
}

static dak_vm_status resolve_cow_fault_locked(
    dak_vm_space *space,
    dak_vm_region *region,
    dak_vm_mapping *mapping
)
{
    dak_vm_manager *manager = space->manager;
    dak_vm_frame_record *frame;
    uint32_t writable_protection;
    uint64_t new_physical = 0u;
    dak_vm_status status;

    if (region == NULL || mapping == NULL ||
        mapping->region_id != region->id ||
        region->type != DAK_VM_REGION_PRIVATE ||
        (region->protection & DAK_VM_PROT_WRITE) == 0u ||
        (mapping->state & DAK_VM_MAPPING_COW) == 0u) {
        return DAK_VM_PERMISSION_DENIED;
    }
    frame = find_frame(manager, mapping->physical_address);
    if (frame == NULL || frame->references == 0u)
        return DAK_VM_CORRUPT;

    writable_protection = region->protection;
    if (frame->references == 1u) {
        if (!space->ops.protect_page(
                space->ops.context, mapping->virtual_address,
                writable_protection)) {
            return DAK_VM_PROVIDER_ERROR;
        }
        mapping->protection = writable_protection;
        mapping->state &= ~DAK_VM_MAPPING_COW;
        ++manager->stats.cow_faults;
        return DAK_VM_OK;
    }

    status = allocate_frame_locked(manager, &new_physical);
    if (status != DAK_VM_OK) return status;
    if (!manager->memory.copy_page(
            manager->memory.context, new_physical,
            mapping->physical_address)) {
        (void)drop_frame_reference_locked(manager, new_physical);
        return DAK_VM_PROVIDER_ERROR;
    }
    if (!space->ops.replace_page(
            space->ops.context, mapping->virtual_address,
            mapping->physical_address, new_physical,
            writable_protection)) {
        (void)drop_frame_reference_locked(manager, new_physical);
        return DAK_VM_PROVIDER_ERROR;
    }

    status = drop_frame_reference_locked(manager, mapping->physical_address);
    if (status != DAK_VM_OK) return status;
    mapping->physical_address = new_physical;
    mapping->protection = writable_protection;
    mapping->state &= ~DAK_VM_MAPPING_COW;
    ++manager->stats.cow_faults;
    ++manager->stats.cow_copy_faults;
    return DAK_VM_OK;
}

dak_vm_status dak_vm_resolve_page_fault(
    dak_vm_space *space,
    uint64_t fault_address,
    uint64_t error_code
)
{
    dak_vm_manager *manager;
    dak_vm_region *region;
    dak_vm_mapping *mapping;
    uint64_t page_address;
    uint32_t required_protection;
    dak_vm_status status;
    uint64_t physical = 0u;

    if (space == NULL || space->initialized == 0u ||
        (error_code & ~DAK_VM_PF_KNOWN_MASK) != 0u) {
        return DAK_VM_INVALID_ARGUMENT;
    }
    manager = space->manager;
    page_address = fault_address & ~(DAK_VM_PAGE_SIZE - UINT64_C(1));

    manager_lock(manager);
    if ((error_code & DAK_VM_PF_RESERVED) != 0u ||
        ((error_code & DAK_VM_PF_WRITE) != 0u &&
         (error_code & DAK_VM_PF_INSTRUCTION) != 0u)) {
        ++manager->stats.rejected_faults;
        manager_unlock(manager);
        return DAK_VM_UNSUPPORTED_FAULT;
    }

    region = find_region(space, fault_address);
    if (region == NULL || region->type == DAK_VM_REGION_GUARD) {
        ++manager->stats.rejected_faults;
        manager_unlock(manager);
        return DAK_VM_PERMISSION_DENIED;
    }

    required_protection = (error_code & DAK_VM_PF_INSTRUCTION) != 0u
        ? DAK_VM_PROT_EXEC
        : ((error_code & DAK_VM_PF_WRITE) != 0u
            ? DAK_VM_PROT_WRITE : DAK_VM_PROT_READ);
    if ((region->protection & required_protection) == 0u ||
        ((error_code & DAK_VM_PF_USER) != 0u &&
         (region->protection & DAK_VM_PROT_USER) == 0u)) {
        ++manager->stats.rejected_faults;
        manager_unlock(manager);
        return DAK_VM_PERMISSION_DENIED;
    }

    mapping = find_mapping(space, page_address);
    if ((error_code & DAK_VM_PF_PRESENT) != 0u) {
        if (mapping == NULL) {
            ++manager->stats.rejected_faults;
            manager_unlock(manager);
            return DAK_VM_CORRUPT;
        }
        if ((error_code & DAK_VM_PF_WRITE) == 0u) {
            ++manager->stats.rejected_faults;
            manager_unlock(manager);
            return DAK_VM_PERMISSION_DENIED;
        }
        status = resolve_cow_fault_locked(space, region, mapping);
        if (status == DAK_VM_PERMISSION_DENIED)
            ++manager->stats.rejected_faults;
        manager_unlock(manager);
        return status;
    }

    if (mapping != NULL) {
        ++manager->stats.rejected_faults;
        manager_unlock(manager);
        return DAK_VM_CORRUPT;
    }
    if (space->mapping_count >= DAK_VM_MAX_MAPPINGS ||
        find_free_mapping(space) == NULL) {
        manager_unlock(manager);
        return DAK_VM_CAPACITY_EXHAUSTED;
    }

    status = allocate_frame_locked(manager, &physical);
    if (status != DAK_VM_OK) {
        manager_unlock(manager);
        return status;
    }
    if (!space->ops.map_page(
            space->ops.context, page_address, physical,
            region->protection)) {
        (void)drop_frame_reference_locked(manager, physical);
        manager_unlock(manager);
        return DAK_VM_PROVIDER_ERROR;
    }

    mapping = find_free_mapping(space);
    if (mapping == NULL) {
        uint64_t ignored = 0u;
        (void)space->ops.unmap_page(
            space->ops.context, page_address, &ignored);
        (void)drop_frame_reference_locked(manager, physical);
        manager_unlock(manager);
        return DAK_VM_CAPACITY_EXHAUSTED;
    }
    mapping->virtual_address = page_address;
    mapping->physical_address = physical;
    mapping->protection = region->protection;
    mapping->region_id = region->id;
    mapping->state = 0u;
    mapping->rollback_protection = 0u;
    mapping->rollback_state = 0u;
    mapping->rollback_valid = 0u;
    mapping->used = 1u;
    mapping->reserved = 0u;
    ++space->mapping_count;
    ++manager->stats.demand_faults;
    manager_unlock(manager);
    return DAK_VM_OK;
}

static dak_vm_status rollback_clone_locked(
    dak_vm_space *parent,
    dak_vm_space *child
)
{
    dak_vm_status result = DAK_VM_OK;

    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        dak_vm_mapping *child_mapping = &child->mappings[i];
        if (child_mapping->used == 0u) continue;

        uint64_t unmapped_physical = 0u;
        if (!child->ops.unmap_page(
                child->ops.context, child_mapping->virtual_address,
                &unmapped_physical)) {
            /* Retain metadata so the caller can retry cleanup with destroy(). */
            child_mapping->rollback_valid = 0u;
            result = DAK_VM_CORRUPT;
            continue;
        }
        if (unmapped_physical != child_mapping->physical_address)
            result = DAK_VM_CORRUPT;
        if (drop_frame_reference_locked(
                child->manager, child_mapping->physical_address) != DAK_VM_OK) {
            result = DAK_VM_CORRUPT;
        }

        if (child_mapping->rollback_valid != 0u) {
            dak_vm_mapping *parent_mapping =
                find_mapping(parent, child_mapping->virtual_address);
            if (parent_mapping == NULL ||
                !parent->ops.protect_page(
                    parent->ops.context, child_mapping->virtual_address,
                    child_mapping->rollback_protection)) {
                result = DAK_VM_CORRUPT;
            } else {
                parent_mapping->protection =
                    child_mapping->rollback_protection;
                parent_mapping->state = child_mapping->rollback_state;
            }
        }
        clear_mapping(child_mapping);
        if (child->mapping_count != 0u) --child->mapping_count;
    }

    if (child->mapping_count == 0u) {
        for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i)
            child->regions[i].used = 0u;
        child->region_count = 0u;
    }
    return result;
}

dak_vm_status dak_vm_space_clone_cow(
    dak_vm_space *parent,
    dak_vm_space *child
)
{
    dak_vm_manager *manager;
    dak_vm_status status = DAK_VM_OK;

    if (parent == NULL || child == NULL ||
        parent->initialized == 0u || child->initialized == 0u ||
        parent == child || parent->manager == NULL ||
        parent->manager != child->manager ||
        child->region_count != 0u || child->mapping_count != 0u ||
        parent->generation == UINT64_MAX) {
        return DAK_VM_INVALID_ARGUMENT;
    }
    manager = parent->manager;

    manager_lock(manager);
    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i) {
        child->regions[i] = parent->regions[i];
    }
    child->region_count = parent->region_count;
    child->next_region_id = parent->next_region_id;
    child->generation = parent->generation + 1u;

    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        dak_vm_mapping *parent_mapping = &parent->mappings[i];
        dak_vm_mapping *child_mapping;
        dak_vm_region *region;
        dak_vm_frame_record *frame;
        uint32_t child_protection;
        uint32_t child_state;
        uint32_t rollback_protection = 0u;
        uint8_t rollback_state = 0u;
        uint8_t rollback_valid = 0u;

        if (parent_mapping->used == 0u) continue;
        child_mapping = find_free_mapping(child);
        if (child_mapping == NULL ||
            child->mapping_count >= DAK_VM_MAX_MAPPINGS) {
            status = DAK_VM_CAPACITY_EXHAUSTED;
            break;
        }
        region = find_region_by_id(parent, parent_mapping->region_id);
        frame = find_frame(manager, parent_mapping->physical_address);
        if (region == NULL || frame == NULL || frame->references == 0u) {
            status = DAK_VM_CORRUPT;
            break;
        }
        if (frame->references == UINT32_MAX) {
            status = DAK_VM_CAPACITY_EXHAUSTED;
            break;
        }

        child_protection = parent_mapping->protection;
        child_state = parent_mapping->state;
        if (region->type == DAK_VM_REGION_PRIVATE &&
            (region->protection & DAK_VM_PROT_WRITE) != 0u) {
            child_protection &= ~DAK_VM_PROT_WRITE;
            child_state |= DAK_VM_MAPPING_COW;
            if (parent_mapping->protection != child_protection ||
                (parent_mapping->state & DAK_VM_MAPPING_COW) == 0u) {
                rollback_protection = parent_mapping->protection;
                rollback_state = (uint8_t)parent_mapping->state;
                rollback_valid = 1u;
                if (!parent->ops.protect_page(
                        parent->ops.context, parent_mapping->virtual_address,
                        child_protection)) {
                    status = DAK_VM_PROVIDER_ERROR;
                    break;
                }
                parent_mapping->protection = child_protection;
                parent_mapping->state |= DAK_VM_MAPPING_COW;
            }
        }

        if (!child->ops.map_page(
                child->ops.context, parent_mapping->virtual_address,
                parent_mapping->physical_address, child_protection)) {
            if (rollback_valid != 0u) {
                if (!parent->ops.protect_page(
                        parent->ops.context, parent_mapping->virtual_address,
                        rollback_protection)) {
                    status = DAK_VM_CORRUPT;
                } else {
                    parent_mapping->protection = rollback_protection;
                    parent_mapping->state = rollback_state;
                }
            }
            if (status == DAK_VM_OK) status = DAK_VM_PROVIDER_ERROR;
            break;
        }
        status = add_frame_reference_locked(
            manager, parent_mapping->physical_address);
        if (status != DAK_VM_OK) {
            uint64_t ignored = 0u;
            (void)child->ops.unmap_page(
                child->ops.context, parent_mapping->virtual_address, &ignored);
            if (rollback_valid != 0u) {
                if (!parent->ops.protect_page(
                        parent->ops.context, parent_mapping->virtual_address,
                        rollback_protection)) {
                    status = DAK_VM_CORRUPT;
                } else {
                    parent_mapping->protection = rollback_protection;
                    parent_mapping->state = rollback_state;
                }
            }
            break;
        }

        child_mapping->virtual_address = parent_mapping->virtual_address;
        child_mapping->physical_address = parent_mapping->physical_address;
        child_mapping->protection = child_protection;
        child_mapping->region_id = parent_mapping->region_id;
        child_mapping->state = child_state;
        child_mapping->rollback_protection = rollback_protection;
        child_mapping->rollback_state = rollback_state;
        child_mapping->rollback_valid = rollback_valid;
        child_mapping->used = 1u;
        child_mapping->reserved = 0u;
        ++child->mapping_count;
    }

    if (status != DAK_VM_OK) {
        const dak_vm_status rollback_status =
            rollback_clone_locked(parent, child);
        if (rollback_status != DAK_VM_OK) status = rollback_status;
        manager_unlock(manager);
        return status;
    }

    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        if (child->mappings[i].used != 0u) {
            child->mappings[i].rollback_valid = 0u;
            child->mappings[i].rollback_protection = 0u;
            child->mappings[i].rollback_state = 0u;
        }
    }
    manager_unlock(manager);
    return DAK_VM_OK;
}

dak_vm_status dak_vm_space_destroy(dak_vm_space *space)
{
    dak_vm_manager *manager;

    if (space == NULL || space->initialized == 0u || space->manager == NULL)
        return DAK_VM_INVALID_ARGUMENT;
    manager = space->manager;
    manager_lock(manager);

    for (uint32_t i = 0u; i < DAK_VM_MAX_MAPPINGS; ++i) {
        dak_vm_mapping *mapping = &space->mappings[i];
        if (mapping->used == 0u) continue;

        uint64_t physical = 0u;
        if (!space->ops.unmap_page(
                space->ops.context, mapping->virtual_address, &physical) ||
            physical != mapping->physical_address) {
            manager_unlock(manager);
            return DAK_VM_CORRUPT;
        }
        if (drop_frame_reference_locked(
                manager, mapping->physical_address) != DAK_VM_OK) {
            manager_unlock(manager);
            return DAK_VM_CORRUPT;
        }
        clear_mapping(mapping);
        --space->mapping_count;
    }

    for (uint32_t i = 0u; i < DAK_VM_MAX_REGIONS; ++i)
        space->regions[i].used = 0u;
    space->region_count = 0u;
    space->initialized = 0u;
    manager_unlock(manager);
    return DAK_VM_OK;
}

dak_vm_status dak_vm_manager_get_stats(
    dak_vm_manager *manager,
    dak_vm_stats *stats
)
{
    if (manager == NULL || manager->initialized == 0u || stats == NULL)
        return DAK_VM_INVALID_ARGUMENT;
    manager_lock(manager);
    *stats = manager->stats;
    manager_unlock(manager);
    return DAK_VM_OK;
}

const char *dak_vm_status_name(dak_vm_status status)
{
    switch (status) {
        case DAK_VM_OK: return "ok";
        case DAK_VM_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_VM_INVALID_RANGE: return "invalid-range";
        case DAK_VM_PERMISSION_DENIED: return "permission-denied";
        case DAK_VM_NOT_MAPPED: return "not-mapped";
        case DAK_VM_ALREADY_MAPPED: return "already-mapped";
        case DAK_VM_OUT_OF_MEMORY: return "out-of-memory";
        case DAK_VM_CAPACITY_EXHAUSTED: return "capacity-exhausted";
        case DAK_VM_PROVIDER_ERROR: return "provider-error";
        case DAK_VM_BUSY: return "busy";
        case DAK_VM_CORRUPT: return "corrupt";
        case DAK_VM_UNSUPPORTED_FAULT: return "unsupported-fault";
        default: return "unknown";
    }
}
