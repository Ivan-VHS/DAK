#include "dak/game/assets.h"

#include <limits.h>
#include <string.h>

static int registry_valid(const DakGameAssetRegistry *registry) {
    return registry != NULL && registry->initialized == 1u &&
           registry->slots != NULL && registry->capacity > 0u;
}

static DakGameAssetSlot *resolve_slot(DakGameAssetRegistry *registry,
                                      DakGameAssetHandle handle) {
    DakGameAssetSlot *slot;
    if (!registry_valid(registry) || handle.index >= registry->capacity ||
        handle.generation == 0u) {
        return NULL;
    }
    slot = &registry->slots[handle.index];
    if (slot->active != 1u || slot->generation != handle.generation) {
        return NULL;
    }
    return slot;
}

static const DakGameAssetSlot *resolve_const_slot(
    const DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    const DakGameAssetSlot *slot;
    if (!registry_valid(registry) || handle.index >= registry->capacity ||
        handle.generation == 0u) {
        return NULL;
    }
    slot = &registry->slots[handle.index];
    if (slot->active != 1u || slot->generation != handle.generation) {
        return NULL;
    }
    return slot;
}

static DakGameAssetStatus reserve_sequence(DakGameAssetRegistry *registry,
                                           uint64_t *sequence_out) {
    if (registry->next_request_sequence == UINT64_MAX) {
        return DAK_GAME_ASSET_SEQUENCE_EXHAUSTED;
    }
    ++registry->next_request_sequence;
    *sequence_out = registry->next_request_sequence;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_registry_init(
    DakGameAssetRegistry *registry,
    DakGameAssetSlot *slots,
    uint32_t capacity
) {
    if (registry == NULL || slots == NULL || capacity == 0u || capacity > 65536u) {
        return DAK_GAME_ASSET_INVALID_ARGUMENT;
    }
    memset(slots, 0, (size_t)capacity * sizeof(*slots));
    memset(registry, 0, sizeof(*registry));
    registry->slots = slots;
    registry->capacity = capacity;
    registry->initialized = 1u;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_register(
    DakGameAssetRegistry *registry,
    const DakGameAssetDescriptor *descriptor,
    DakGameAssetHandle *handle_out
) {
    uint32_t index;
    if (!registry_valid(registry) || descriptor == NULL || handle_out == NULL ||
        descriptor->asset_id == 0u || descriptor->requested_version == 0u ||
        descriptor->kind == 0u || descriptor->reserved != 0u) {
        return DAK_GAME_ASSET_INVALID_ARGUMENT;
    }
    for (index = 0u; index < registry->capacity; ++index) {
        const DakGameAssetSlot *slot = &registry->slots[index];
        if (slot->active == 1u && slot->asset_id == descriptor->asset_id) {
            return DAK_GAME_ASSET_INVALID_ARGUMENT;
        }
    }
    for (index = 0u; index < registry->capacity; ++index) {
        DakGameAssetSlot *slot = &registry->slots[index];
        if (slot->active == 0u && slot->retired == 0u) {
            if (slot->generation == 0u) {
                slot->generation = 1u;
            }
            slot->active = 1u;
            slot->state = DAK_GAME_ASSET_REGISTERED;
            slot->reload_state = DAK_GAME_ASSET_RELOAD_NONE;
            slot->kind = descriptor->kind;
            slot->asset_id = descriptor->asset_id;
            slot->version = descriptor->requested_version;
            slot->reference_count = 0u;
            slot->byte_size = 0u;
            slot->content_hash = 0u;
            slot->request_sequence = 0u;
            slot->reload_sequence = 0u;
            slot->staged_version = 0u;
            slot->staged_byte_size = 0u;
            slot->staged_content_hash = 0u;
            ++registry->active_count;
            handle_out->index = index;
            handle_out->generation = slot->generation;
            return DAK_GAME_ASSET_OK;
        }
    }
    return DAK_GAME_ASSET_CAPACITY_EXCEEDED;
}

DakGameAssetStatus dak_game_asset_request(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t *request_sequence_out
) {
    DakGameAssetSlot *slot;
    DakGameAssetStatus status;
    if (request_sequence_out == NULL) return DAK_GAME_ASSET_INVALID_ARGUMENT;
    *request_sequence_out = 0u;
    slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if ((slot->state != DAK_GAME_ASSET_REGISTERED &&
         slot->state != DAK_GAME_ASSET_FAILED) ||
        slot->reload_state != DAK_GAME_ASSET_RELOAD_NONE) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    status = reserve_sequence(registry, request_sequence_out);
    if (status != DAK_GAME_ASSET_OK) return status;
    slot->state = DAK_GAME_ASSET_LOADING;
    slot->request_sequence = *request_sequence_out;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_complete(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence,
    uint64_t byte_size,
    uint64_t content_hash
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->state != DAK_GAME_ASSET_LOADING ||
        slot->request_sequence != request_sequence ||
        request_sequence == 0u || byte_size == 0u || content_hash == 0u) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    slot->byte_size = byte_size;
    slot->content_hash = content_hash;
    slot->state = DAK_GAME_ASSET_READY;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_fail(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->state != DAK_GAME_ASSET_LOADING ||
        slot->request_sequence != request_sequence || request_sequence == 0u) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    slot->state = DAK_GAME_ASSET_FAILED;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_acquire(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->state != DAK_GAME_ASSET_READY) return DAK_GAME_ASSET_INVALID_STATE;
    if (slot->reference_count == UINT32_MAX) return DAK_GAME_ASSET_BACKPRESSURE;
    ++slot->reference_count;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_release_reference(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reference_count == 0u) return DAK_GAME_ASSET_INVALID_STATE;
    --slot->reference_count;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_reload_begin(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t new_version,
    uint64_t *request_sequence_out
) {
    DakGameAssetSlot *slot;
    DakGameAssetStatus status;
    if (request_sequence_out == NULL) return DAK_GAME_ASSET_INVALID_ARGUMENT;
    *request_sequence_out = 0u;
    slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->state != DAK_GAME_ASSET_READY ||
        slot->reload_state != DAK_GAME_ASSET_RELOAD_NONE ||
        new_version <= slot->version) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    status = reserve_sequence(registry, request_sequence_out);
    if (status != DAK_GAME_ASSET_OK) return status;
    slot->reload_state = DAK_GAME_ASSET_RELOAD_LOADING;
    slot->reload_sequence = *request_sequence_out;
    slot->staged_version = new_version;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_reload_complete(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence,
    uint64_t byte_size,
    uint64_t content_hash
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reload_state != DAK_GAME_ASSET_RELOAD_LOADING ||
        slot->reload_sequence != request_sequence || request_sequence == 0u ||
        byte_size == 0u || content_hash == 0u) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    slot->staged_byte_size = byte_size;
    slot->staged_content_hash = content_hash;
    slot->reload_state = DAK_GAME_ASSET_RELOAD_STAGED;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_reload_fail(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reload_state != DAK_GAME_ASSET_RELOAD_LOADING ||
        slot->reload_sequence != request_sequence || request_sequence == 0u) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    slot->reload_state = DAK_GAME_ASSET_RELOAD_FAILED;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_reload_commit(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reload_state != DAK_GAME_ASSET_RELOAD_STAGED ||
        slot->staged_version <= slot->version ||
        slot->staged_byte_size == 0u || slot->staged_content_hash == 0u) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    /* Do not invalidate provider resources while clients still hold leases. */
    if (slot->reference_count != 0u) {
        return DAK_GAME_ASSET_BACKPRESSURE;
    }
    slot->version = slot->staged_version;
    slot->byte_size = slot->staged_byte_size;
    slot->content_hash = slot->staged_content_hash;
    slot->reload_state = DAK_GAME_ASSET_RELOAD_NONE;
    slot->reload_sequence = 0u;
    slot->staged_version = 0u;
    slot->staged_byte_size = 0u;
    slot->staged_content_hash = 0u;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_reload_abort(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reload_state == DAK_GAME_ASSET_RELOAD_NONE) {
        return DAK_GAME_ASSET_INVALID_STATE;
    }
    slot->reload_state = DAK_GAME_ASSET_RELOAD_NONE;
    slot->reload_sequence = 0u;
    slot->staged_version = 0u;
    slot->staged_byte_size = 0u;
    slot->staged_content_hash = 0u;
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_unregister(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
) {
    DakGameAssetSlot *slot = resolve_slot(registry, handle);
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    if (slot->reference_count != 0u ||
        slot->state == DAK_GAME_ASSET_LOADING ||
        slot->reload_state != DAK_GAME_ASSET_RELOAD_NONE) {
        return DAK_GAME_ASSET_BACKPRESSURE;
    }
    slot->active = 0u;
    slot->state = 0u;
    slot->asset_id = 0u;
    slot->version = 0u;
    slot->byte_size = 0u;
    slot->content_hash = 0u;
    slot->request_sequence = 0u;
    if (registry->active_count > 0u) --registry->active_count;
    if (slot->generation == UINT32_MAX) {
        slot->retired = 1u;
    } else {
        ++slot->generation;
    }
    return DAK_GAME_ASSET_OK;
}

DakGameAssetStatus dak_game_asset_inspect(
    const DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    DakGameAssetInfo *info_out
) {
    const DakGameAssetSlot *slot = resolve_const_slot(registry, handle);
    if (info_out == NULL) return DAK_GAME_ASSET_INVALID_ARGUMENT;
    memset(info_out, 0, sizeof(*info_out));
    if (slot == NULL) return DAK_GAME_ASSET_STALE_HANDLE;
    info_out->handle = handle;
    info_out->asset_id = slot->asset_id;
    info_out->version = slot->version;
    info_out->byte_size = slot->byte_size;
    info_out->content_hash = slot->content_hash;
    info_out->kind = slot->kind;
    info_out->state = slot->state;
    info_out->reference_count = slot->reference_count;
    info_out->reload_state = slot->reload_state;
    return DAK_GAME_ASSET_OK;
}

const char *dak_game_asset_status_name(DakGameAssetStatus status) {
    switch (status) {
    case DAK_GAME_ASSET_OK: return "ok";
    case DAK_GAME_ASSET_INVALID_ARGUMENT: return "invalid asset registry argument";
    case DAK_GAME_ASSET_CAPACITY_EXCEEDED: return "asset registry capacity exceeded";
    case DAK_GAME_ASSET_NOT_FOUND: return "asset not found";
    case DAK_GAME_ASSET_STALE_HANDLE: return "stale asset handle";
    case DAK_GAME_ASSET_INVALID_STATE: return "invalid asset lifecycle state";
    case DAK_GAME_ASSET_BACKPRESSURE: return "asset operation is blocked by references or pending work";
    case DAK_GAME_ASSET_SEQUENCE_EXHAUSTED: return "asset request sequence exhausted";
    default: return "unknown asset status";
    }
}
