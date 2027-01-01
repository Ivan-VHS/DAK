#include "linear_resource.h"

#include <string.h>

#define PL_LINEAR_RIGHTS_KNOWN ((uint32_t)(PL_LINEAR_RIGHT_READ | PL_LINEAR_RIGHT_WRITE | PL_LINEAR_RIGHT_EXECUTE | PL_LINEAR_RIGHT_RELEASE | PL_LINEAR_RIGHT_MOVE))

static void lock_registry(pl_linear_registry_t *registry) {
    while (atomic_flag_test_and_set_explicit(&registry->lock, memory_order_acquire)) {
        /* Bounded critical section; callers must not invoke this from an NMI. */
    }
}

static void unlock_registry(pl_linear_registry_t *registry) {
    atomic_flag_clear_explicit(&registry->lock, memory_order_release);
}

static pl_linear_status_t handle_slot(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_slot_t **out_slot
) {
    pl_linear_slot_t *slot;
    if (registry == NULL || registry->initialized != 1u ||
        out_slot == NULL || handle.slot >= registry->capacity ||
        handle.generation == 0u || handle.owner_id == 0u) {
        return PL_LINEAR_INVALID_ARGUMENT;
    }
    slot = &registry->slots[handle.slot];
    if (slot->retired != 0u || slot->active == 0u ||
        slot->generation != handle.generation ||
        slot->owner_id != handle.owner_id) {
        return PL_LINEAR_STALE_HANDLE;
    }
    if (slot->kind != handle.kind) return PL_LINEAR_WRONG_KIND;
    if (slot->rights != handle.rights) return PL_LINEAR_PERMISSION;
    *out_slot = slot;
    return PL_LINEAR_OK;
}

static int any_borrow(const pl_linear_slot_t *slot) {
    return slot->exclusive_lease_id != 0u || slot->shared_count != 0u;
}

pl_linear_status_t pl_linear_registry_init(
    pl_linear_registry_t *registry, uint32_t capacity
) {
    uint32_t index;
    if (registry == NULL || capacity == 0u ||
        capacity > PL_LINEAR_RESOURCE_MAX_SLOTS) return PL_LINEAR_INVALID_ARGUMENT;
    memset(registry, 0, sizeof(*registry));
    atomic_flag_clear_explicit(&registry->lock, memory_order_release);
    registry->capacity = capacity;
    registry->next_owner_id = 1u;
    registry->next_lease_id = 1u;
    registry->initialized = 1u;
    for (index = 0u; index < capacity; ++index)
        registry->slots[index].generation = 1u;
    return PL_LINEAR_OK;
}

pl_linear_status_t pl_linear_acquire(
    pl_linear_registry_t *registry,
    uint64_t owner_id,
    pl_linear_kind_t kind,
    uint32_t rights,
    pl_linear_handle_t *out_handle
) {
    uint32_t index;
    if (registry == NULL || registry->initialized != 1u || out_handle == NULL ||
        owner_id == 0u || (uint32_t)kind < (uint32_t)PL_LINEAR_KIND_FILE ||
        (uint32_t)kind > (uint32_t)PL_LINEAR_KIND_PROCESS ||
        rights == 0u || (rights & ~PL_LINEAR_RIGHTS_KNOWN) != 0u) {
        return PL_LINEAR_INVALID_ARGUMENT;
    }
    lock_registry(registry);
    for (index = 0u; index < registry->capacity; ++index) {
        pl_linear_slot_t *slot = &registry->slots[index];
        if (slot->active != 0u || slot->retired != 0u) continue;
        if (slot->generation == 0u) slot->generation = 1u;
        if (registry->next_owner_id == UINT64_MAX) {
            unlock_registry(registry);
            return PL_LINEAR_OWNER_EXHAUSTED;
        }
        slot->owner_id = registry->next_owner_id++;
        slot->kind = (uint32_t)kind;
        slot->rights = rights;
        slot->shared_count = 0u;
        slot->exclusive_lease_id = 0u;
        memset(slot->shared_lease_ids, 0, sizeof(slot->shared_lease_ids));
        slot->active = 1u;
        out_handle->slot = index;
        out_handle->generation = slot->generation;
        out_handle->owner_id = slot->owner_id;
        out_handle->kind = slot->kind;
        out_handle->rights = slot->rights;
        unlock_registry(registry);
        return PL_LINEAR_OK;
    }
    unlock_registry(registry);
    return PL_LINEAR_TABLE_FULL;
}

pl_linear_status_t pl_linear_validate(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_kind_t expected_kind,
    uint32_t required_rights
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u ||
        required_rights == 0u || (required_rights & ~PL_LINEAR_RIGHTS_KNOWN) != 0u)
        return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK &&
        ((uint32_t)expected_kind != 0u && slot->kind != (uint32_t)expected_kind))
        status = PL_LINEAR_WRONG_KIND;
    if (status == PL_LINEAR_OK && (required_rights & ~slot->rights) != 0u)
        status = PL_LINEAR_PERMISSION;
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_can_move(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK && any_borrow(slot)) status = PL_LINEAR_BORROW_CONFLICT;
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_move(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_handle_t *out_handle
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u || out_handle == NULL)
        return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK && (slot->rights & PL_LINEAR_RIGHT_MOVE) == 0u)
        status = PL_LINEAR_PERMISSION;
    if (status == PL_LINEAR_OK && any_borrow(slot)) status = PL_LINEAR_BORROW_CONFLICT;
    if (status == PL_LINEAR_OK && registry->next_owner_id == UINT64_MAX)
        status = PL_LINEAR_OWNER_EXHAUSTED;
    if (status == PL_LINEAR_OK) {
        slot->owner_id = registry->next_owner_id++;
        out_handle->slot = handle.slot;
        out_handle->generation = slot->generation;
        out_handle->owner_id = slot->owner_id;
        out_handle->kind = slot->kind;
        out_handle->rights = slot->rights;
    }
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_release(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK && (slot->rights & PL_LINEAR_RIGHT_RELEASE) == 0u)
        status = PL_LINEAR_PERMISSION;
    if (status == PL_LINEAR_OK && any_borrow(slot)) status = PL_LINEAR_BORROW_CONFLICT;
    if (status == PL_LINEAR_OK) {
        slot->active = 0u;
        slot->owner_id = 0u;
        slot->kind = 0u;
        slot->rights = 0u;
        if (slot->generation == UINT32_MAX) slot->retired = 1u;
        else slot->generation++;
    }
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_borrow_begin(
    pl_linear_registry_t *registry,
    pl_linear_handle_t handle,
    pl_linear_borrow_mode_t mode,
    pl_linear_lease_t *out_lease
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    uint32_t index;
    if (registry == NULL || registry->initialized != 1u || out_lease == NULL ||
        (mode != PL_LINEAR_BORROW_SHARED && mode != PL_LINEAR_BORROW_EXCLUSIVE))
        return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status != PL_LINEAR_OK) {
        unlock_registry(registry);
        return status;
    }
    if (mode == PL_LINEAR_BORROW_SHARED &&
        (slot->rights & PL_LINEAR_RIGHT_READ) == 0u) status = PL_LINEAR_PERMISSION;
    if (mode == PL_LINEAR_BORROW_EXCLUSIVE &&
        (slot->rights & PL_LINEAR_RIGHT_WRITE) == 0u) status = PL_LINEAR_PERMISSION;
    if (status == PL_LINEAR_OK && mode == PL_LINEAR_BORROW_EXCLUSIVE) {
        if (any_borrow(slot)) status = PL_LINEAR_BORROW_CONFLICT;
    } else if (status == PL_LINEAR_OK && slot->exclusive_lease_id != 0u) {
        status = PL_LINEAR_BORROW_CONFLICT;
    } else if (status == PL_LINEAR_OK && slot->shared_count >= PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS) {
        status = PL_LINEAR_BORROW_LIMIT;
    }
    if (status == PL_LINEAR_OK && registry->next_lease_id == UINT64_MAX)
        status = PL_LINEAR_OWNER_EXHAUSTED;
    if (status == PL_LINEAR_OK) {
        const uint64_t lease_id = registry->next_lease_id++;
        if (mode == PL_LINEAR_BORROW_EXCLUSIVE) {
            slot->exclusive_lease_id = lease_id;
        } else {
            for (index = 0u; index < PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS; ++index)
                if (slot->shared_lease_ids[index] == 0u) break;
            if (index == PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS) {
                unlock_registry(registry);
                return PL_LINEAR_BORROW_LIMIT;
            }
            slot->shared_lease_ids[index] = lease_id;
            slot->shared_count++;
        }
        out_lease->slot = handle.slot;
        out_lease->generation = handle.generation;
        out_lease->lease_id = lease_id;
        out_lease->mode = mode;
    }
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_borrow_validate(
    pl_linear_registry_t *registry, pl_linear_lease_t lease
) {
    pl_linear_slot_t *slot;
    uint32_t index;
    pl_linear_status_t status = PL_LINEAR_STALE_LEASE;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    if (lease.slot >= registry->capacity || lease.generation == 0u ||
        lease.lease_id == 0u) {
        unlock_registry(registry);
        return PL_LINEAR_INVALID_ARGUMENT;
    }
    slot = &registry->slots[lease.slot];
    if (slot->active != 0u && slot->generation == lease.generation) {
        if (lease.mode == PL_LINEAR_BORROW_EXCLUSIVE &&
            slot->exclusive_lease_id == lease.lease_id) status = PL_LINEAR_OK;
        if (lease.mode == PL_LINEAR_BORROW_SHARED) {
            for (index = 0u; index < PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS; ++index)
                if (slot->shared_lease_ids[index] == lease.lease_id) status = PL_LINEAR_OK;
        }
    }
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_borrow_end(
    pl_linear_registry_t *registry, pl_linear_lease_t lease
) {
    pl_linear_slot_t *slot;
    uint32_t index;
    pl_linear_status_t status = PL_LINEAR_STALE_LEASE;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    if (lease.slot >= registry->capacity || lease.generation == 0u ||
        lease.lease_id == 0u) {
        unlock_registry(registry);
        return PL_LINEAR_INVALID_ARGUMENT;
    }
    slot = &registry->slots[lease.slot];
    if (slot->active != 0u && slot->generation == lease.generation) {
        if (lease.mode == PL_LINEAR_BORROW_EXCLUSIVE &&
            slot->exclusive_lease_id == lease.lease_id) {
            slot->exclusive_lease_id = 0u;
            status = PL_LINEAR_OK;
        } else if (lease.mode == PL_LINEAR_BORROW_SHARED) {
            for (index = 0u; index < PL_LINEAR_RESOURCE_MAX_SHARED_BORROWS; ++index) {
                if (slot->shared_lease_ids[index] == lease.lease_id) {
                    slot->shared_lease_ids[index] = 0u;
                    if (slot->shared_count != 0u) slot->shared_count--;
                    status = PL_LINEAR_OK;
                    break;
                }
            }
        }
    }
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_owner_read_check(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK && (slot->rights & PL_LINEAR_RIGHT_READ) == 0u)
        status = PL_LINEAR_PERMISSION;
    if (status == PL_LINEAR_OK && slot->exclusive_lease_id != 0u)
        status = PL_LINEAR_BORROW_CONFLICT;
    unlock_registry(registry);
    return status;
}

pl_linear_status_t pl_linear_owner_write_check(
    pl_linear_registry_t *registry, pl_linear_handle_t handle
) {
    pl_linear_slot_t *slot = NULL;
    pl_linear_status_t status;
    if (registry == NULL || registry->initialized != 1u) return PL_LINEAR_INVALID_ARGUMENT;
    lock_registry(registry);
    status = handle_slot(registry, handle, &slot);
    if (status == PL_LINEAR_OK && (slot->rights & PL_LINEAR_RIGHT_WRITE) == 0u)
        status = PL_LINEAR_PERMISSION;
    if (status == PL_LINEAR_OK && any_borrow(slot))
        status = PL_LINEAR_BORROW_CONFLICT;
    unlock_registry(registry);
    return status;
}

const char *pl_linear_status_name(pl_linear_status_t status) {
    switch (status) {
    case PL_LINEAR_OK: return "ok";
    case PL_LINEAR_INVALID_ARGUMENT: return "invalid-argument";
    case PL_LINEAR_TABLE_FULL: return "table-full";
    case PL_LINEAR_STALE_HANDLE: return "stale-handle";
    case PL_LINEAR_WRONG_KIND: return "wrong-kind";
    case PL_LINEAR_PERMISSION: return "permission";
    case PL_LINEAR_BORROW_CONFLICT: return "borrow-conflict";
    case PL_LINEAR_BORROW_LIMIT: return "borrow-limit";
    case PL_LINEAR_STALE_LEASE: return "stale-lease";
    case PL_LINEAR_ALREADY_RELEASED: return "already-released";
    case PL_LINEAR_GENERATION_EXHAUSTED: return "generation-exhausted";
    case PL_LINEAR_OWNER_EXHAUSTED: return "owner-exhausted";
    }
    return "unknown";
}
