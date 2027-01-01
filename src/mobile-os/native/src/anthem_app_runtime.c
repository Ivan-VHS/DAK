#include <dak/anthem_app_runtime.h>

#include <string.h>

static bool app_id_is_valid(const char *id)
{
    size_t index;

    if (id == NULL) {
        return false;
    }

    for (index = 0u; index < ANTHEM_APP_ID_CAPACITY; ++index) {
        const unsigned char value = (unsigned char)id[index];
        const bool lower = value >= (unsigned char)'a' && value <= (unsigned char)'z';
        const bool digit = value >= (unsigned char)'0' && value <= (unsigned char)'9';

        if (value == (unsigned char)'\0') {
            return index > 0u;
        }
        if (!lower && !digit && value != (unsigned char)'-' &&
            value != (unsigned char)'_' && value != (unsigned char)'.') {
            return false;
        }
    }

    return false;
}

static bool manifest_is_valid(const anthem_app_manifest_v1 *manifest)
{
    const uint32_t requested =
        manifest->required_capabilities | manifest->optional_capabilities;

    if (!app_id_is_valid(manifest->id)) {
        return false;
    }
    if ((manifest->required_capabilities &
         manifest->optional_capabilities) != 0u) {
        return false;
    }
    if ((requested & ~ANTHEM_APP_CAPABILITY_MASK) != 0u) {
        return false;
    }

    return true;
}

static anthem_app_slot_v1 *slot_at(
    anthem_app_runtime_v1 *runtime,
    uint32_t slot)
{
    if (runtime == NULL || slot >= ANTHEM_APP_RUNTIME_MAX_APPS) {
        return NULL;
    }
    if (!runtime->slots[slot].occupied) {
        return NULL;
    }

    return &runtime->slots[slot];
}

static const anthem_app_slot_v1 *const_slot_at(
    const anthem_app_runtime_v1 *runtime,
    uint32_t slot)
{
    if (runtime == NULL || slot >= ANTHEM_APP_RUNTIME_MAX_APPS) {
        return NULL;
    }
    if (!runtime->slots[slot].occupied) {
        return NULL;
    }

    return &runtime->slots[slot];
}

static anthem_app_result_t ticket_slot(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket,
    anthem_app_slot_v1 **out_slot)
{
    anthem_app_slot_v1 *slot;

    if (out_slot == NULL) {
        return ANTHEM_APP_ERR_NULL;
    }

    slot = slot_at(runtime, ticket.slot);
    if (slot == NULL) {
        return ANTHEM_APP_ERR_NOT_FOUND;
    }
    if (slot->generation != ticket.generation ||
        slot->session_epoch != ticket.session_epoch ||
        ticket.generation == 0u || ticket.session_epoch == 0u) {
        return ANTHEM_APP_ERR_STALE_TICKET;
    }

    *out_slot = slot;
    return ANTHEM_APP_OK;
}

void anthem_app_runtime_init(anthem_app_runtime_v1 *runtime)
{
    if (runtime != NULL) {
        memset(runtime, 0, sizeof(*runtime));
    }
}

anthem_app_result_t anthem_app_runtime_register(
    anthem_app_runtime_v1 *runtime,
    const anthem_app_manifest_v1 *manifest,
    uint32_t *out_slot)
{
    uint32_t index;
    uint32_t free_slot = ANTHEM_APP_RUNTIME_MAX_APPS;

    if (runtime == NULL || manifest == NULL || out_slot == NULL) {
        return ANTHEM_APP_ERR_NULL;
    }
    if (!manifest_is_valid(manifest)) {
        return ANTHEM_APP_ERR_INVALID_ID;
    }

    for (index = 0u; index < ANTHEM_APP_RUNTIME_MAX_APPS; ++index) {
        const anthem_app_slot_v1 *slot = &runtime->slots[index];

        if (slot->occupied) {
            if (strcmp(slot->id, manifest->id) == 0) {
                return ANTHEM_APP_ERR_DUPLICATE;
            }
        } else if (free_slot == ANTHEM_APP_RUNTIME_MAX_APPS) {
            free_slot = index;
        }
    }

    if (free_slot == ANTHEM_APP_RUNTIME_MAX_APPS) {
        return ANTHEM_APP_ERR_CAPACITY;
    }

    {
        anthem_app_slot_v1 *slot = &runtime->slots[free_slot];
        memset(slot, 0, sizeof(*slot));
        {
            size_t id_length = 0u;
            while (manifest->id[id_length] != '\0') {
                ++id_length;
            }
            memcpy(slot->id, manifest->id, id_length + 1u);
        }
        slot->state = (uint32_t)ANTHEM_APP_STATE_STOPPED;
        slot->required_capabilities = manifest->required_capabilities;
        slot->optional_capabilities = manifest->optional_capabilities;
        slot->occupied = true;
    }

    *out_slot = free_slot;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_request_launch(
    anthem_app_runtime_v1 *runtime,
    uint32_t slot_index,
    uint32_t granted_capabilities,
    bool user_confirmed,
    uint64_t session_epoch,
    anthem_app_ticket_v1 *out_ticket)
{
    anthem_app_slot_v1 *slot;
    const uint32_t requested_mask =
        granted_capabilities & ANTHEM_APP_CAPABILITY_MASK;

    if (runtime == NULL || out_ticket == NULL) {
        return ANTHEM_APP_ERR_NULL;
    }
    if (slot_index >= ANTHEM_APP_RUNTIME_MAX_APPS ||
        session_epoch == 0u ||
        granted_capabilities != requested_mask) {
        return ANTHEM_APP_ERR_INVALID_ARGUMENT;
    }

    slot = slot_at(runtime, slot_index);
    if (slot == NULL) {
        return ANTHEM_APP_ERR_NOT_FOUND;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_STOPPED) {
        return ANTHEM_APP_ERR_STATE;
    }
    if (!user_confirmed) {
        return ANTHEM_APP_ERR_DENIED;
    }

    {
        const uint32_t requested =
            slot->required_capabilities | slot->optional_capabilities;
        if ((granted_capabilities & ~requested) != 0u) {
            return ANTHEM_APP_ERR_INVALID_ARGUMENT;
        }
        if ((slot->required_capabilities & ~granted_capabilities) != 0u) {
            return ANTHEM_APP_ERR_DENIED;
        }
    }

    slot->generation += 1u;
    if (slot->generation == 0u) {
        slot->generation = 1u;
    }
    slot->granted_capabilities = granted_capabilities;
    slot->session_epoch = session_epoch;
    slot->state = (uint32_t)ANTHEM_APP_STATE_STARTING;

    out_ticket->slot = slot_index;
    out_ticket->generation = slot->generation;
    out_ticket->session_epoch = session_epoch;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_mark_running(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_STARTING) {
        return ANTHEM_APP_ERR_STATE;
    }

    slot->state = (uint32_t)ANTHEM_APP_STATE_RUNNING;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_suspend(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_RUNNING) {
        return ANTHEM_APP_ERR_STATE;
    }

    slot->state = (uint32_t)ANTHEM_APP_STATE_SUSPENDED;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_resume(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket,
    uint32_t granted_capabilities,
    uint64_t session_epoch)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_SUSPENDED) {
        return ANTHEM_APP_ERR_STATE;
    }
    if (session_epoch == 0u || session_epoch != ticket.session_epoch) {
        return ANTHEM_APP_ERR_STALE_TICKET;
    }
    if ((granted_capabilities & ~ANTHEM_APP_CAPABILITY_MASK) != 0u ||
        (granted_capabilities & ~slot->granted_capabilities) != 0u) {
        return ANTHEM_APP_ERR_DENIED;
    }
    if ((slot->required_capabilities & ~granted_capabilities) != 0u) {
        return ANTHEM_APP_ERR_DENIED;
    }

    slot->granted_capabilities = granted_capabilities;
    slot->state = (uint32_t)ANTHEM_APP_STATE_RUNNING;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_revoke(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket,
    uint32_t remaining_capabilities)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_STARTING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_RUNNING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_SUSPENDED) {
        return ANTHEM_APP_ERR_STATE;
    }
    if ((remaining_capabilities & ~ANTHEM_APP_CAPABILITY_MASK) != 0u ||
        (remaining_capabilities & ~slot->granted_capabilities) != 0u) {
        return ANTHEM_APP_ERR_INVALID_ARGUMENT;
    }

    slot->granted_capabilities = remaining_capabilities;
    if ((slot->required_capabilities & ~remaining_capabilities) != 0u) {
        slot->state = (uint32_t)ANTHEM_APP_STATE_SUSPENDED;
    }

    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_mark_crashed(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_STARTING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_RUNNING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_SUSPENDED) {
        return ANTHEM_APP_ERR_STATE;
    }

    slot->granted_capabilities = 0u;
    slot->state = (uint32_t)ANTHEM_APP_STATE_CRASHED;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_mark_stopped(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket)
{
    anthem_app_slot_v1 *slot;
    anthem_app_result_t result = ticket_slot(runtime, ticket, &slot);

    if (result != ANTHEM_APP_OK) {
        return result;
    }
    if (slot->state != (uint32_t)ANTHEM_APP_STATE_STARTING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_RUNNING &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_SUSPENDED &&
        slot->state != (uint32_t)ANTHEM_APP_STATE_CRASHED) {
        return ANTHEM_APP_ERR_STATE;
    }

    slot->granted_capabilities = 0u;
    slot->session_epoch = 0u;
    slot->state = (uint32_t)ANTHEM_APP_STATE_STOPPED;
    return ANTHEM_APP_OK;
}

anthem_app_result_t anthem_app_runtime_snapshot(
    const anthem_app_runtime_v1 *runtime,
    uint32_t slot_index,
    anthem_app_snapshot_v1 *out_snapshot)
{
    const anthem_app_slot_v1 *slot;

    if (runtime == NULL || out_snapshot == NULL) {
        return ANTHEM_APP_ERR_NULL;
    }

    slot = const_slot_at(runtime, slot_index);
    if (slot == NULL) {
        return ANTHEM_APP_ERR_NOT_FOUND;
    }

    memset(out_snapshot, 0, sizeof(*out_snapshot));
    memcpy(out_snapshot->id, slot->id, sizeof(out_snapshot->id));
    out_snapshot->state = slot->state;
    out_snapshot->generation = slot->generation;
    out_snapshot->required_capabilities = slot->required_capabilities;
    out_snapshot->optional_capabilities = slot->optional_capabilities;
    out_snapshot->granted_capabilities = slot->granted_capabilities;
    out_snapshot->session_epoch = slot->session_epoch;
    return ANTHEM_APP_OK;
}
