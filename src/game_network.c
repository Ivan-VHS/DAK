#include "dak/game/network.h"

#include <string.h>

static int session_valid(const DakGameNetworkSession *session) {
    return session != NULL && session->initialized == 1u &&
           session->peers != NULL && session->inputs != NULL &&
           session->peer_capacity > 0u &&
           session->peer_capacity <= DAK_GAME_NETWORK_MAX_PEERS &&
           session->window_ticks > 0u &&
           session->window_ticks <= DAK_GAME_NETWORK_MAX_WINDOW;
}

static size_t input_index(const DakGameNetworkSession *session,
                          uint32_t peer_index, uint64_t tick) {
    return (size_t)peer_index * (size_t)session->window_ticks +
           (size_t)(tick % (uint64_t)session->window_ticks);
}

static DakGameNetworkPeerSlot *resolve_peer(
    DakGameNetworkSession *session,
    DakGameNetworkPeerHandle handle
) {
    DakGameNetworkPeerSlot *slot;
    if (!session_valid(session) || handle.index >= session->peer_capacity ||
        handle.generation == 0u) return NULL;
    slot = &session->peers[handle.index];
    if (slot->active != 1u || slot->generation != handle.generation) return NULL;
    return slot;
}

DakGameNetworkStatus dak_game_network_init(
    DakGameNetworkSession *session,
    DakGameNetworkPeerSlot *peers,
    uint32_t peer_capacity,
    DakGameNetworkInputSlot *input_slots,
    size_t input_slot_count,
    uint32_t window_ticks
) {
    size_t required;
    if (session == NULL || peers == NULL || input_slots == NULL ||
        peer_capacity == 0u || peer_capacity > DAK_GAME_NETWORK_MAX_PEERS ||
        window_ticks == 0u || window_ticks > DAK_GAME_NETWORK_MAX_WINDOW ||
        (size_t)peer_capacity > SIZE_MAX / (size_t)window_ticks) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    required = (size_t)peer_capacity * (size_t)window_ticks;
    if (input_slot_count < required) return DAK_GAME_NETWORK_INVALID_ARGUMENT;

    memset(peers, 0, (size_t)peer_capacity * sizeof(*peers));
    memset(input_slots, 0, required * sizeof(*input_slots));
    memset(session, 0, sizeof(*session));
    session->peers = peers;
    session->inputs = input_slots;
    session->peer_capacity = peer_capacity;
    session->window_ticks = window_ticks;
    session->initialized = 1u;
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_network_peer_add(
    DakGameNetworkSession *session,
    uint64_t peer_id,
    DakGameNetworkPeerHandle *handle_out
) {
    uint32_t index;
    if (!session_valid(session) || peer_id == 0u || handle_out == NULL) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    for (index = 0u; index < session->peer_capacity; ++index) {
        const DakGameNetworkPeerSlot *peer = &session->peers[index];
        if (peer->active == 1u && peer->peer_id == peer_id) {
            return DAK_GAME_NETWORK_DUPLICATE_PEER;
        }
    }
    for (index = 0u; index < session->peer_capacity; ++index) {
        DakGameNetworkPeerSlot *peer = &session->peers[index];
        if (peer->active == 0u && peer->retired == 0u) {
            if (peer->generation == 0u) peer->generation = 1u;
            peer->active = 1u;
            peer->peer_id = peer_id;
            peer->last_sequence = 0u;
            peer->last_tick = 0u;
            peer->tick_initialized = 0u;
            ++session->active_peer_count;
            handle_out->index = index;
            handle_out->generation = peer->generation;
            return DAK_GAME_NETWORK_OK;
        }
    }
    return DAK_GAME_NETWORK_CAPACITY_EXCEEDED;
}

DakGameNetworkStatus dak_game_network_peer_remove(
    DakGameNetworkSession *session,
    DakGameNetworkPeerHandle handle
) {
    DakGameNetworkPeerSlot *peer = resolve_peer(session, handle);
    uint32_t tick;
    if (peer == NULL) return DAK_GAME_NETWORK_STALE_PEER;
    for (tick = 0u; tick < session->window_ticks; ++tick) {
        DakGameNetworkInputSlot *slot =
            &session->inputs[input_index(session, handle.index, tick)];
        memset(slot, 0, sizeof(*slot));
    }
    peer->active = 0u;
    peer->peer_id = 0u;
    peer->last_sequence = 0u;
    peer->last_tick = 0u;
    peer->tick_initialized = 0u;
    if (session->active_peer_count > 0u) --session->active_peer_count;
    if (peer->generation == UINT32_MAX) {
        peer->retired = 1u;
    } else {
        ++peer->generation;
    }
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_network_set_current_tick(
    DakGameNetworkSession *session,
    uint64_t current_tick
) {
    uint32_t peer_index;
    if (!session_valid(session)) return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    if (current_tick < session->current_tick) return DAK_GAME_NETWORK_TICK_REGRESSION;
    session->current_tick = current_tick;
    for (peer_index = 0u; peer_index < session->peer_capacity; ++peer_index) {
        uint32_t slot_index;
        for (slot_index = 0u; slot_index < session->window_ticks; ++slot_index) {
            DakGameNetworkInputSlot *slot =
                &session->inputs[(size_t)peer_index * session->window_ticks + slot_index];
            if (slot->active == 1u && slot->tick < current_tick &&
                current_tick - slot->tick >= session->window_ticks) {
                memset(slot, 0, sizeof(*slot));
            }
        }
    }
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_network_receive_input(
    DakGameNetworkSession *session,
    DakGameNetworkPeerHandle peer_handle,
    uint64_t tick,
    uint64_t sequence,
    const uint8_t *payload,
    uint32_t payload_size
) {
    DakGameNetworkPeerSlot *peer = resolve_peer(session, peer_handle);
    DakGameNetworkInputSlot *slot;
    size_t index;
    if (peer == NULL) return DAK_GAME_NETWORK_STALE_PEER;
    if (sequence == 0u || payload_size > DAK_GAME_NETWORK_MAX_INPUT_BYTES ||
        (payload == NULL && payload_size != 0u)) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    if (tick < session->current_tick &&
        session->current_tick - tick >= session->window_ticks) {
        return DAK_GAME_NETWORK_WINDOW_EXCEEDED;
    }
    if (tick >= session->current_tick &&
        tick - session->current_tick >= session->window_ticks) {
        return DAK_GAME_NETWORK_WINDOW_EXCEEDED;
    }

    index = input_index(session, peer_handle.index, tick);
    slot = &session->inputs[index];
    if (slot->active == 1u && slot->tick == tick) {
        if (slot->sequence == sequence && slot->payload_size == payload_size &&
            (payload_size == 0u || memcmp(slot->payload, payload, payload_size) == 0)) {
            return DAK_GAME_NETWORK_DUPLICATE_INPUT;
        }
        return DAK_GAME_NETWORK_BACKPRESSURE;
    }
    if (sequence != peer->last_sequence + 1u) {
        return DAK_GAME_NETWORK_SEQUENCE_ERROR;
    }
    if (peer->tick_initialized == 1u && tick < peer->last_tick) {
        return DAK_GAME_NETWORK_TICK_REGRESSION;
    }
    if (slot->active == 1u) {
        return DAK_GAME_NETWORK_BACKPRESSURE;
    }

    memset(slot, 0, sizeof(*slot));
    slot->active = 1u;
    slot->peer_id = peer->peer_id;
    slot->tick = tick;
    slot->sequence = sequence;
    slot->payload_size = payload_size;
    if (payload_size != 0u) memcpy(slot->payload, payload, payload_size);
    peer->last_sequence = sequence;
    peer->last_tick = tick;
    peer->tick_initialized = 1u;
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_network_collect_tick(
    DakGameNetworkSession *session,
    uint64_t tick,
    DakGameNetworkInput *outputs,
    size_t output_capacity,
    size_t *required_count_out
) {
    uint32_t order[DAK_GAME_NETWORK_MAX_PEERS];
    uint32_t active_count = 0u;
    uint32_t peer_index;
    uint32_t ordered;
    if (!session_valid(session) || required_count_out == NULL ||
        (outputs == NULL && output_capacity != 0u)) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    *required_count_out = 0u;
    if (tick < session->current_tick &&
        session->current_tick - tick >= session->window_ticks) {
        return DAK_GAME_NETWORK_WINDOW_EXCEEDED;
    }

    for (peer_index = 0u; peer_index < session->peer_capacity; ++peer_index) {
        if (session->peers[peer_index].active == 1u) {
            const size_t slot_index = input_index(session, peer_index, tick);
            const DakGameNetworkInputSlot *slot = &session->inputs[slot_index];
            if (slot->active != 1u || slot->tick != tick ||
                slot->peer_id != session->peers[peer_index].peer_id) {
                return DAK_GAME_NETWORK_NOT_READY;
            }
            order[active_count++] = peer_index;
        }
    }
    *required_count_out = active_count;
    if (output_capacity < active_count) return DAK_GAME_NETWORK_BUFFER_TOO_SMALL;

    /* Insertion sort by peer_id for deterministic lockstep input ordering. */
    for (ordered = 1u; ordered < active_count; ++ordered) {
        const uint32_t value = order[ordered];
        uint32_t position = ordered;
        while (position > 0u &&
               session->peers[order[position - 1u]].peer_id >
               session->peers[value].peer_id) {
            order[position] = order[position - 1u];
            --position;
        }
        order[position] = value;
    }
    for (ordered = 0u; ordered < active_count; ++ordered) {
        const uint32_t index = order[ordered];
        const DakGameNetworkInputSlot *source =
            &session->inputs[input_index(session, index, tick)];
        DakGameNetworkInput *destination = &outputs[ordered];
        destination->peer_id = source->peer_id;
        destination->tick = source->tick;
        destination->sequence = source->sequence;
        destination->payload_size = source->payload_size;
        memset(destination->payload, 0, sizeof(destination->payload));
        if (source->payload_size != 0u) {
            memcpy(destination->payload, source->payload, source->payload_size);
        }
    }
    for (ordered = 0u; ordered < active_count; ++ordered) {
        memset(&session->inputs[input_index(session, order[ordered], tick)],
               0, sizeof(DakGameNetworkInputSlot));
    }
    return DAK_GAME_NETWORK_OK;
}

static uint64_t rollback_checksum(uint64_t tick,
                                  const uint8_t *state,
                                  size_t state_size) {
    uint64_t hash = UINT64_C(14695981039346656037);
    unsigned shift;
    size_t index;
    for (shift = 0u; shift < 64u; shift += 8u) {
        hash = (hash ^ (uint8_t)(tick >> shift)) * UINT64_C(1099511628211);
    }
    for (index = 0u; index < state_size; ++index) {
        hash = (hash ^ state[index]) * UINT64_C(1099511628211);
    }
    return hash;
}

DakGameNetworkStatus dak_game_rollback_init(
    DakGameRollbackStore *store,
    DakGameRollbackFrame *frames,
    size_t frame_capacity,
    uint8_t *storage,
    size_t storage_bytes,
    size_t frame_stride
) {
    size_t required;
    if (store == NULL || frames == NULL || storage == NULL ||
        frame_capacity == 0u || frame_capacity > DAK_GAME_NETWORK_MAX_WINDOW ||
        frame_stride == 0u || frame_stride > UINT32_MAX ||
        frame_capacity > SIZE_MAX / frame_stride) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    required = frame_capacity * frame_stride;
    if (storage_bytes < required) return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    memset(frames, 0, frame_capacity * sizeof(*frames));
    memset(storage, 0, required);
    memset(store, 0, sizeof(*store));
    store->frames = frames;
    store->storage = storage;
    store->frame_capacity = frame_capacity;
    store->frame_stride = frame_stride;
    store->initialized = 1u;
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_rollback_capture(
    DakGameRollbackStore *store,
    uint64_t tick,
    const uint8_t *state,
    size_t state_size
) {
    size_t index;
    DakGameRollbackFrame *frame;
    if (store == NULL || store->initialized != 1u || store->frames == NULL ||
        store->storage == NULL || state == NULL || state_size == 0u) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    if (state_size > store->frame_stride || state_size > UINT32_MAX) {
        return DAK_GAME_NETWORK_CAPACITY_EXCEEDED;
    }
    index = (size_t)(tick % (uint64_t)store->frame_capacity);
    frame = &store->frames[index];
    memset(store->storage + index * store->frame_stride, 0, store->frame_stride);
    memcpy(store->storage + index * store->frame_stride, state, state_size);
    frame->tick = tick;
    frame->size = (uint32_t)state_size;
    frame->checksum = rollback_checksum(tick, state, state_size);
    frame->active = 1u;
    return DAK_GAME_NETWORK_OK;
}

DakGameNetworkStatus dak_game_rollback_restore(
    const DakGameRollbackStore *store,
    uint64_t tick,
    uint8_t *state_out,
    size_t state_capacity,
    size_t *required_size_out
) {
    size_t index;
    const DakGameRollbackFrame *frame;
    const uint8_t *stored;
    if (store == NULL || store->initialized != 1u || store->frames == NULL ||
        store->storage == NULL || store->frame_capacity == 0u ||
        store->frame_stride == 0u || required_size_out == NULL ||
        (state_out == NULL && state_capacity != 0u)) {
        return DAK_GAME_NETWORK_INVALID_ARGUMENT;
    }
    *required_size_out = 0u;
    index = (size_t)(tick % (uint64_t)store->frame_capacity);
    frame = &store->frames[index];
    if (frame->active != 1u || frame->tick != tick) {
        return DAK_GAME_NETWORK_WINDOW_EXCEEDED;
    }
    *required_size_out = frame->size;
    if (state_capacity < frame->size) return DAK_GAME_NETWORK_BUFFER_TOO_SMALL;
    stored = store->storage + index * store->frame_stride;
    if (rollback_checksum(tick, stored, frame->size) != frame->checksum) {
        return DAK_GAME_NETWORK_CHECKSUM_MISMATCH;
    }
    if (frame->size != 0u) memcpy(state_out, stored, frame->size);
    return DAK_GAME_NETWORK_OK;
}

const char *dak_game_network_status_name(DakGameNetworkStatus status) {
    switch (status) {
    case DAK_GAME_NETWORK_OK: return "ok";
    case DAK_GAME_NETWORK_INVALID_ARGUMENT: return "invalid network argument";
    case DAK_GAME_NETWORK_CAPACITY_EXCEEDED: return "network capacity exceeded";
    case DAK_GAME_NETWORK_STALE_PEER: return "stale peer handle";
    case DAK_GAME_NETWORK_DUPLICATE_PEER: return "peer is already registered";
    case DAK_GAME_NETWORK_WINDOW_EXCEEDED: return "tick is outside the configured window";
    case DAK_GAME_NETWORK_SEQUENCE_ERROR: return "peer input sequence is not contiguous";
    case DAK_GAME_NETWORK_TICK_REGRESSION: return "peer tick regressed";
    case DAK_GAME_NETWORK_NOT_READY: return "not all active peers supplied this tick";
    case DAK_GAME_NETWORK_BUFFER_TOO_SMALL: return "network output buffer is too small";
    case DAK_GAME_NETWORK_DUPLICATE_INPUT: return "duplicate peer input packet";
    case DAK_GAME_NETWORK_BACKPRESSURE: return "network input slot is already occupied";
    case DAK_GAME_NETWORK_CHECKSUM_MISMATCH: return "rollback snapshot checksum mismatch";
    default: return "unknown network status";
    }
}
