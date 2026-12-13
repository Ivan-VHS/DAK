#include "capability_ledger.h"

#include <limits.h>

static void zero_bytes(void *memory, size_t length) {
    unsigned char *bytes = (unsigned char *)memory;
    for (size_t index = 0u; index < length; ++index) bytes[index] = 0u;
}

static int principal_valid(dak_capability_principal principal) {
    return principal.id != 0u && principal.generation != 0u;
}

static int principal_equal(
    dak_capability_principal left,
    dak_capability_principal right
) {
    return left.id == right.id && left.generation == right.generation;
}

static uint64_t lock_ledger(dak_capability_ledger *ledger) {
    uint64_t irq_state = 0u;
    if (ledger->platform.irq_save != NULL)
        irq_state = ledger->platform.irq_save(ledger->platform.context);
    while (atomic_flag_test_and_set_explicit(&ledger->lock, memory_order_acquire)) {
        /* Bounded tables keep critical sections short; NMI callers are forbidden. */
    }
    return irq_state;
}

static void unlock_ledger(dak_capability_ledger *ledger, uint64_t irq_state) {
    atomic_flag_clear_explicit(&ledger->lock, memory_order_release);
    if (ledger->platform.irq_restore != NULL)
        ledger->platform.irq_restore(ledger->platform.context, irq_state);
}

static int grant_valid(const dak_capability_grant *grant, uint64_t now) {
    return grant != NULL &&
        grant->reserved == 0u &&
        grant->resource_type >= (uint32_t)DAK_RESOURCE_MEMORY &&
        grant->resource_type <= (uint32_t)DAK_RESOURCE_EVENT_STREAM &&
        grant->object_id != 0u &&
        grant->object_generation != 0u &&
        grant->rights != 0u &&
        (grant->rights & ~DAK_CAP_RIGHTS_KNOWN) == 0u &&
        grant->range_begin < grant->range_end &&
        grant->operation_quota != 0u &&
        grant->expires_at > now;
}

static int add_u64(uint64_t left, uint64_t right, uint64_t *out) {
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static int rights_subset(uint64_t requested, uint64_t available) {
    return requested != 0u && (requested & ~available) == 0u;
}

static int range_subset(
    uint64_t child_begin,
    uint64_t child_end,
    uint64_t parent_begin,
    uint64_t parent_end
) {
    return child_begin < child_end &&
        child_begin >= parent_begin &&
        child_end <= parent_end;
}

static int request_range_fits(
    uint64_t scope_begin,
    uint64_t scope_end,
    uint64_t request_begin,
    uint64_t request_bytes
) {
    uint64_t request_end = request_begin;
    if (request_bytes != 0u) {
        if (!add_u64(request_begin, request_bytes, &request_end)) return 0;
        return request_begin >= scope_begin && request_end <= scope_end;
    }
    return request_begin >= scope_begin && request_begin < scope_end;
}

static dak_capability_slot *slot_from_handle(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_status *status
) {
    if (handle.reserved != 0u || handle.slot >= DAK_CAPABILITY_MAX_SLOTS ||
        handle.generation == 0u || handle.epoch == 0u) {
        *status = DAK_CAPABILITY_INVALID_ARGUMENT;
        return NULL;
    }
    if (handle.epoch != ledger->epoch) {
        *status = DAK_CAPABILITY_EPOCH_MISMATCH;
        return NULL;
    }

    dak_capability_slot *slot = &ledger->slots[handle.slot];
    if (slot->state != DAK_CAPABILITY_SLOT_ACTIVE ||
        slot->generation != handle.generation ||
        slot->epoch != handle.epoch) {
        *status = DAK_CAPABILITY_STALE_HANDLE;
        return NULL;
    }
    *status = DAK_CAPABILITY_OK;
    return slot;
}

static int parent_is_live(
    const dak_capability_ledger *ledger,
    const dak_capability_slot *child,
    uint64_t now
) {
    if (child->parent_slot == DAK_CAPABILITY_INVALID_SLOT ||
        child->parent_slot >= DAK_CAPABILITY_MAX_SLOTS) return 0;
    const dak_capability_slot *parent = &ledger->slots[child->parent_slot];
    return parent->state == DAK_CAPABILITY_SLOT_ACTIVE &&
        parent->generation == child->parent_generation &&
        parent->epoch == ledger->epoch &&
        now < parent->grant.expires_at;
}

static dak_capability_status allocate_slot(
    dak_capability_ledger *ledger,
    dak_capability_principal owner,
    const dak_capability_grant *grant,
    uint32_t parent_slot,
    uint64_t parent_generation,
    dak_capability_handle *out_handle
) {
    int retired_generation = 0;
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
        dak_capability_slot *slot = &ledger->slots[index];
        if (slot->state == DAK_CAPABILITY_SLOT_ACTIVE ||
            slot->state == DAK_CAPABILITY_SLOT_RETIRED) continue;
        if (slot->generation == UINT64_MAX) {
            slot->state = DAK_CAPABILITY_SLOT_RETIRED;
            retired_generation = 1;
            continue;
        }

        const uint64_t generation = slot->generation + 1u;
        zero_bytes(slot, sizeof(*slot));
        slot->owner = owner;
        slot->grant = *grant;
        slot->generation = generation;
        slot->epoch = ledger->epoch;
        slot->bytes_remaining = grant->byte_quota;
        slot->operations_remaining = grant->operation_quota;
        slot->next_sequence = 1u;
        slot->parent_slot = parent_slot;
        slot->parent_generation = parent_generation;
        slot->state = DAK_CAPABILITY_SLOT_ACTIVE;

        out_handle->slot = index;
        out_handle->reserved = 0u;
        out_handle->generation = generation;
        out_handle->epoch = ledger->epoch;
        return DAK_CAPABILITY_OK;
    }
    return retired_generation != 0
        ? DAK_CAPABILITY_GENERATION_EXHAUSTED
        : DAK_CAPABILITY_TABLE_FULL;
}

dak_capability_status dak_capability_ledger_init(
    dak_capability_ledger *ledger,
    uint64_t initial_epoch,
    dak_capability_principal kernel_authority,
    const dak_capability_platform *platform
) {
    if (ledger == NULL || initial_epoch == 0u ||
        !principal_valid(kernel_authority)) {
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    }
    if (platform != NULL &&
        ((platform->irq_save == NULL) != (platform->irq_restore == NULL))) {
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    }

    zero_bytes(ledger, sizeof(*ledger));
    atomic_flag_clear_explicit(&ledger->lock, memory_order_release);
    if (platform != NULL) ledger->platform = *platform;
    ledger->authority = kernel_authority;
    ledger->epoch = initial_epoch;
    ledger->next_ticket_id = 1u;
    ledger->initialized = 1u;
    return DAK_CAPABILITY_OK;
}

dak_capability_status dak_capability_issue_root(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    dak_capability_principal owner,
    const dak_capability_grant *grant,
    uint64_t now,
    dak_capability_handle *out_handle
) {
    dak_capability_status status;
    uint64_t irq_state;

    if (out_handle == NULL || !principal_valid(caller) ||
        !principal_valid(owner) || !grant_valid(grant, now)) {
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    }
    out_handle->slot = DAK_CAPABILITY_INVALID_SLOT;
    out_handle->reserved = 0u;
    out_handle->generation = 0u;
    out_handle->epoch = 0u;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    if (!principal_equal(caller, ledger->authority)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
    } else {
        status = allocate_slot(
            ledger, owner, grant, DAK_CAPABILITY_INVALID_SLOT, 0u, out_handle
        );
    }
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_delegate(
    dak_capability_ledger *ledger,
    dak_capability_handle parent_handle,
    dak_capability_principal delegator,
    dak_capability_principal child_owner,
    const dak_capability_grant *child_grant,
    uint64_t now,
    dak_capability_handle *out_handle
) {
    dak_capability_status status;
    uint64_t irq_state;

    if (out_handle == NULL || !principal_valid(delegator) ||
        !principal_valid(child_owner) || !grant_valid(child_grant, now)) {
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    }
    out_handle->slot = DAK_CAPABILITY_INVALID_SLOT;
    out_handle->reserved = 0u;
    out_handle->generation = 0u;
    out_handle->epoch = 0u;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    dak_capability_slot *parent = slot_from_handle(ledger, parent_handle, &status);
    if (parent == NULL) goto done;
    if (!principal_equal(delegator, parent->owner) ||
        (parent->grant.rights & DAK_CAP_DELEGATE) == 0u) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }
    if (now >= parent->grant.expires_at) {
        status = DAK_CAPABILITY_EXPIRED;
        goto done;
    }
    if (child_grant->resource_type != parent->grant.resource_type ||
        child_grant->object_id != parent->grant.object_id ||
        child_grant->object_generation != parent->grant.object_generation) {
        status = DAK_CAPABILITY_RESOURCE_MISMATCH;
        goto done;
    }
    if (!rights_subset(child_grant->rights, parent->grant.rights) ||
        !range_subset(child_grant->range_begin, child_grant->range_end,
                      parent->grant.range_begin, parent->grant.range_end) ||
        child_grant->expires_at > parent->grant.expires_at) {
        status = DAK_CAPABILITY_SCOPE_MISMATCH;
        goto done;
    }
    /* One parent operation is consumed for delegation; the child quota is escrowed. */
    if (parent->operations_remaining == 0u ||
        child_grant->operation_quota >= parent->operations_remaining ||
        child_grant->byte_quota > parent->bytes_remaining) {
        status = DAK_CAPABILITY_QUOTA_EXCEEDED;
        goto done;
    }

    status = allocate_slot(
        ledger, child_owner, child_grant, parent_handle.slot,
        parent->generation, out_handle
    );
    if (status == DAK_CAPABILITY_OK) {
        parent->bytes_remaining -= child_grant->byte_quota;
        parent->operations_remaining -= child_grant->operation_quota + 1u;
    }

done:
    unlock_ledger(ledger, irq_state);
    return status;
}

static dak_capability_reservation *find_reservation(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket
) {
    if (ticket.id == 0u || ticket.epoch != ledger->epoch ||
        ticket.slot >= DAK_CAPABILITY_MAX_SLOTS ||
        ticket.generation == 0u || ticket.reserved != 0u) return NULL;

    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        dak_capability_reservation *reservation = &ledger->reservations[index];
        if (reservation->active != 0u &&
            reservation->id == ticket.id &&
            reservation->epoch == ticket.epoch &&
            reservation->slot == ticket.slot &&
            reservation->generation == ticket.generation) {
            return reservation;
        }
    }
    return NULL;
}

dak_capability_status dak_capability_reserve(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t required_rights,
    uint32_t resource_type,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t range_bytes,
    uint64_t sequence,
    uint64_t now,
    dak_capability_ticket *out_ticket
) {
    dak_capability_status status;
    uint64_t irq_state;
    dak_capability_reservation *reservation = NULL;

    if (out_ticket == NULL || !principal_valid(caller) ||
        required_rights == 0u ||
        (required_rights & ~DAK_CAP_RIGHTS_KNOWN) != 0u ||
        resource_type == 0u || resource_type > (uint32_t)DAK_RESOURCE_EVENT_STREAM ||
        object_id == 0u || object_generation == 0u || sequence == 0u) {
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    }
    zero_bytes(out_ticket, sizeof(*out_ticket));
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    dak_capability_slot *slot = slot_from_handle(ledger, handle, &status);
    if (slot == NULL) goto done;
    if (!principal_equal(caller, slot->owner)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }
    if (now >= slot->grant.expires_at) {
        status = DAK_CAPABILITY_EXPIRED;
        goto done;
    }
    if (slot->grant.resource_type != resource_type ||
        slot->grant.object_id != object_id ||
        slot->grant.object_generation != object_generation) {
        status = DAK_CAPABILITY_RESOURCE_MISMATCH;
        goto done;
    }
    if (!rights_subset(required_rights, slot->grant.rights)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }
    if (!request_range_fits(slot->grant.range_begin, slot->grant.range_end,
                            range_begin, range_bytes)) {
        status = DAK_CAPABILITY_SCOPE_MISMATCH;
        goto done;
    }
    if (sequence != slot->next_sequence) {
        status = DAK_CAPABILITY_SEQUENCE_MISMATCH;
        goto done;
    }
    if (slot->next_sequence == UINT64_MAX) {
        status = DAK_CAPABILITY_SEQUENCE_EXHAUSTED;
        goto done;
    }
    if (slot->operations_remaining == 0u ||
        range_bytes > slot->bytes_remaining) {
        status = DAK_CAPABILITY_QUOTA_EXCEEDED;
        goto done;
    }
    if (slot->bytes_reserved > UINT64_MAX - range_bytes ||
        slot->operations_reserved == UINT64_MAX) {
        status = DAK_CAPABILITY_OVERFLOW;
        goto done;
    }

    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        if (ledger->reservations[index].active == 0u) {
            reservation = &ledger->reservations[index];
            break;
        }
    }
    if (reservation == NULL) {
        status = DAK_CAPABILITY_TABLE_FULL;
        goto done;
    }
    if (ledger->next_ticket_id == 0u || ledger->next_ticket_id == UINT64_MAX) {
        status = DAK_CAPABILITY_OVERFLOW;
        goto done;
    }

    reservation->id = ledger->next_ticket_id++;
    reservation->epoch = ledger->epoch;
    reservation->generation = slot->generation;
    reservation->bytes = range_bytes;
    reservation->slot = handle.slot;
    reservation->active = 1u;

    slot->bytes_remaining -= range_bytes;
    slot->bytes_reserved += range_bytes;
    slot->operations_remaining--;
    slot->operations_reserved++;
    slot->next_sequence++;

    out_ticket->slot = handle.slot;
    out_ticket->reserved = 0u;
    out_ticket->generation = slot->generation;
    out_ticket->epoch = ledger->epoch;
    out_ticket->id = reservation->id;
    status = DAK_CAPABILITY_OK;

done:
    unlock_ledger(ledger, irq_state);
    return status;
}

static dak_capability_status finish_reservation(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes,
    int commit
) {
    dak_capability_status status = DAK_CAPABILITY_TICKET_INVALID;
    uint64_t irq_state;

    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;
    if (!principal_valid(caller)) return DAK_CAPABILITY_INVALID_ARGUMENT;

    irq_state = lock_ledger(ledger);
    dak_capability_reservation *reservation = find_reservation(ledger, ticket);
    if (reservation == NULL) goto done;

    dak_capability_slot *slot = &ledger->slots[reservation->slot];
    if (slot->state != DAK_CAPABILITY_SLOT_ACTIVE ||
        slot->generation != reservation->generation ||
        slot->epoch != reservation->epoch) {
        status = DAK_CAPABILITY_STALE_HANDLE;
        goto done;
    }
    if (!principal_equal(caller, slot->owner)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }
    if (commit != 0 && actual_bytes > reservation->bytes) {
        status = DAK_CAPABILITY_QUOTA_EXCEEDED;
        goto done;
    }
    if (slot->bytes_reserved < reservation->bytes ||
        slot->operations_reserved == 0u) {
        status = DAK_CAPABILITY_OVERFLOW;
        goto done;
    }

    const uint64_t refund = commit != 0
        ? reservation->bytes - actual_bytes
        : reservation->bytes;
    if (slot->bytes_remaining > UINT64_MAX - refund ||
        (commit == 0 && slot->operations_remaining == UINT64_MAX)) {
        status = DAK_CAPABILITY_OVERFLOW;
        goto done;
    }

    slot->bytes_reserved -= reservation->bytes;
    slot->operations_reserved--;
    slot->bytes_remaining += refund;
    if (commit == 0) slot->operations_remaining++;
    reservation->active = 0u;
    status = DAK_CAPABILITY_OK;

done:
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_commit(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes
) {
    return finish_reservation(ledger, ticket, caller, actual_bytes, 1);
}

dak_capability_status dak_capability_abort(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller
) {
    return finish_reservation(ledger, ticket, caller, 0u, 0);
}


dak_capability_status dak_capability_consume(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t required_rights,
    uint32_t resource_type,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t reserved_bytes,
    uint64_t actual_bytes,
    uint64_t sequence,
    uint64_t now
) {
    dak_capability_ticket ticket;
    dak_capability_status status;

    if (actual_bytes > reserved_bytes)
        return DAK_CAPABILITY_QUOTA_EXCEEDED;

    status = dak_capability_reserve(
        ledger, handle, caller, required_rights, resource_type,
        object_id, object_generation, range_begin, reserved_bytes,
        sequence, now, &ticket
    );
    if (status != DAK_CAPABILITY_OK) return status;

    /* A successful reserve consumes the sequence even if a later state
     * transition invalidates the ticket; this prevents replay after abort. */
    return dak_capability_commit(ledger, ticket, caller, actual_bytes);
}

static uint32_t revoke_slot_tree(
    dak_capability_ledger *ledger,
    uint32_t slot_index,
    uint64_t now,
    int refund_to_parent
) {
    dak_capability_slot *slot = &ledger->slots[slot_index];
    uint32_t revoked = 0u;

    if (slot->state != DAK_CAPABILITY_SLOT_ACTIVE) return 0u;

    /* Revoke children first so their unspent escrow is returned to this parent. */
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
        dak_capability_slot *child = &ledger->slots[index];
        if (child->state == DAK_CAPABILITY_SLOT_ACTIVE &&
            child->parent_slot == slot_index &&
            child->parent_generation == slot->generation) {
            revoked += revoke_slot_tree(ledger, index, now, 1);
        }
    }

    /* Cancel in-flight operations before calculating the unused quota refund. */
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        dak_capability_reservation *reservation = &ledger->reservations[index];
        if (reservation->active == 0u ||
            reservation->slot != slot_index ||
            reservation->generation != slot->generation ||
            reservation->epoch != slot->epoch) continue;

        if (slot->bytes_remaining <= UINT64_MAX - reservation->bytes)
            slot->bytes_remaining += reservation->bytes;
        if (slot->operations_remaining != UINT64_MAX)
            slot->operations_remaining++;
        reservation->active = 0u;
    }

    if (refund_to_parent != 0 && parent_is_live(ledger, slot, now)) {
        dak_capability_slot *parent = &ledger->slots[slot->parent_slot];
        if (parent->bytes_remaining <= UINT64_MAX - slot->bytes_remaining &&
            parent->operations_remaining <= UINT64_MAX - slot->operations_remaining) {
            parent->bytes_remaining += slot->bytes_remaining;
            parent->operations_remaining += slot->operations_remaining;
        }
    }

    slot->state = DAK_CAPABILITY_SLOT_REVOKED;
    slot->bytes_remaining = 0u;
    slot->bytes_reserved = 0u;
    slot->operations_remaining = 0u;
    slot->operations_reserved = 0u;
    slot->grant.rights = 0u;
    ++revoked;
    return revoked;
}

dak_capability_status dak_capability_revoke(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t now,
    uint32_t *revoked_count
) {
    dak_capability_status status;
    uint64_t irq_state;
    uint32_t count = 0u;

    if (revoked_count != NULL) *revoked_count = 0u;
    if (!principal_valid(caller)) return DAK_CAPABILITY_INVALID_ARGUMENT;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    dak_capability_slot *slot = slot_from_handle(ledger, handle, &status);
    if (slot == NULL) goto done;
    if (!principal_equal(caller, slot->owner)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }
    count = revoke_slot_tree(ledger, handle.slot, now, 1);
    if (revoked_count != NULL) *revoked_count = count;
    status = DAK_CAPABILITY_OK;

done:
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_revoke_as_authority(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    dak_capability_handle handle,
    uint64_t now,
    uint32_t *revoked_count
) {
    dak_capability_status status;
    uint64_t irq_state;
    uint32_t count = 0u;

    if (revoked_count != NULL) *revoked_count = 0u;
    if (!principal_valid(caller)) return DAK_CAPABILITY_INVALID_ARGUMENT;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    if (!principal_equal(caller, ledger->authority)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
    } else {
        dak_capability_slot *slot = slot_from_handle(ledger, handle, &status);
        if (slot != NULL) {
            count = revoke_slot_tree(ledger, handle.slot, now, 1);
            if (revoked_count != NULL) *revoked_count = count;
            status = DAK_CAPABILITY_OK;
        }
    }
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_reap_expired(
    dak_capability_ledger *ledger,
    uint64_t now,
    uint32_t *reaped_count
) {
    uint64_t irq_state;
    uint32_t count = 0u;

    if (reaped_count != NULL) *reaped_count = 0u;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
        dak_capability_slot *slot = &ledger->slots[index];
        if (slot->state == DAK_CAPABILITY_SLOT_ACTIVE &&
            now >= slot->grant.expires_at) {
            count += revoke_slot_tree(ledger, index, now, 1);
        }
    }
    if (reaped_count != NULL) *reaped_count = count;
    unlock_ledger(ledger, irq_state);
    return DAK_CAPABILITY_OK;
}

dak_capability_status dak_capability_advance_epoch(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    uint64_t expected_epoch,
    uint64_t next_epoch
) {
    uint64_t irq_state;
    dak_capability_status status = DAK_CAPABILITY_OK;

    if (!principal_valid(caller) || expected_epoch == 0u ||
        next_epoch <= expected_epoch) return DAK_CAPABILITY_INVALID_ARGUMENT;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    irq_state = lock_ledger(ledger);
    if (!principal_equal(caller, ledger->authority)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
    } else if (ledger->epoch != expected_epoch) {
        status = DAK_CAPABILITY_EPOCH_MISMATCH;
    } else {
        for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index)
            ledger->reservations[index].active = 0u;
        for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
            dak_capability_slot *slot = &ledger->slots[index];
            if (slot->state == DAK_CAPABILITY_SLOT_ACTIVE) {
                slot->state = DAK_CAPABILITY_SLOT_REVOKED;
                slot->bytes_remaining = 0u;
                slot->bytes_reserved = 0u;
                slot->operations_remaining = 0u;
                slot->operations_reserved = 0u;
                slot->grant.rights = 0u;
            }
        }
        ledger->epoch = next_epoch;
    }
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_query(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    dak_capability_view *out_view
) {
    dak_capability_status status;
    uint64_t irq_state;

    if (out_view == NULL || !principal_valid(caller))
        return DAK_CAPABILITY_INVALID_ARGUMENT;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    zero_bytes(out_view, sizeof(*out_view));
    irq_state = lock_ledger(ledger);
    dak_capability_slot *slot = slot_from_handle(ledger, handle, &status);
    if (slot == NULL) goto done;
    if (!principal_equal(caller, slot->owner)) {
        status = DAK_CAPABILITY_ACCESS_DENIED;
        goto done;
    }

    out_view->owner = slot->owner;
    out_view->grant = slot->grant;
    out_view->generation = slot->generation;
    out_view->epoch = slot->epoch;
    out_view->bytes_remaining = slot->bytes_remaining;
    out_view->bytes_reserved = slot->bytes_reserved;
    out_view->operations_remaining = slot->operations_remaining;
    out_view->operations_reserved = slot->operations_reserved;
    out_view->next_sequence = slot->next_sequence;
    out_view->parent_slot = slot->parent_slot;
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
        const dak_capability_slot *child = &ledger->slots[index];
        if (child->state == DAK_CAPABILITY_SLOT_ACTIVE &&
            child->parent_slot == handle.slot &&
            child->parent_generation == slot->generation) {
            out_view->active_children++;
        }
    }
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        const dak_capability_reservation *reservation = &ledger->reservations[index];
        if (reservation->active != 0u &&
            reservation->slot == handle.slot &&
            reservation->generation == slot->generation &&
            reservation->epoch == slot->epoch) {
            out_view->pending_reservations++;
        }
    }

done:
    unlock_ledger(ledger, irq_state);
    return status;
}

dak_capability_status dak_capability_ledger_get_stats(
    dak_capability_ledger *ledger,
    dak_capability_ledger_stats *out_stats
) {
    uint64_t irq_state;
    if (out_stats == NULL) return DAK_CAPABILITY_INVALID_ARGUMENT;
    if (ledger == NULL || ledger->initialized == 0u)
        return DAK_CAPABILITY_NOT_INITIALIZED;

    zero_bytes(out_stats, sizeof(*out_stats));
    irq_state = lock_ledger(ledger);
    out_stats->epoch = ledger->epoch;
    out_stats->next_ticket_id = ledger->next_ticket_id;
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_SLOTS; ++index) {
        if (ledger->slots[index].state == DAK_CAPABILITY_SLOT_ACTIVE)
            out_stats->active_slots++;
    }
    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        if (ledger->reservations[index].active != 0u)
            out_stats->active_reservations++;
    }
    unlock_ledger(ledger, irq_state);
    return DAK_CAPABILITY_OK;
}

const char *dak_capability_status_name(dak_capability_status status) {
    switch (status) {
    case DAK_CAPABILITY_OK: return "ok";
    case DAK_CAPABILITY_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_CAPABILITY_NOT_INITIALIZED: return "not-initialized";
    case DAK_CAPABILITY_ACCESS_DENIED: return "access-denied";
    case DAK_CAPABILITY_STALE_HANDLE: return "stale-handle";
    case DAK_CAPABILITY_EPOCH_MISMATCH: return "epoch-mismatch";
    case DAK_CAPABILITY_EXPIRED: return "expired";
    case DAK_CAPABILITY_RESOURCE_MISMATCH: return "resource-mismatch";
    case DAK_CAPABILITY_SCOPE_MISMATCH: return "scope-mismatch";
    case DAK_CAPABILITY_QUOTA_EXCEEDED: return "quota-exceeded";
    case DAK_CAPABILITY_SEQUENCE_MISMATCH: return "sequence-mismatch";
    case DAK_CAPABILITY_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
    case DAK_CAPABILITY_TABLE_FULL: return "table-full";
    case DAK_CAPABILITY_TICKET_INVALID: return "ticket-invalid";
    case DAK_CAPABILITY_OVERFLOW: return "overflow";
    case DAK_CAPABILITY_GENERATION_EXHAUSTED: return "generation-exhausted";
    }
    return "unknown";
}
