#include "desktop_ipc.h"

#include "dak/reaper/dabi64_desktop.h"

#include <stdint.h>
#include <string.h>

_Static_assert(sizeof(DakDabi64DesktopRequestV1) == 40U,
               "DABI64 request layout mismatch");
_Static_assert(sizeof(DakDabi64DesktopResponseV1) == 32U,
               "DABI64 response layout mismatch");
_Static_assert(DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES ==
                   sizeof(DakDabi64DesktopRequestV1) +
                       DAK_DABI64_DESKTOP_MAX_PAYLOAD_BYTES,
               "DABI64 frame ceiling mismatch");

static int principal_valid(const duckos_desktop_ipc_principal *principal) {
    return principal != NULL && principal->task_id != 0U &&
           principal->generation != 0U;
}

static int principal_equal(const duckos_desktop_ipc_principal *left,
                           const duckos_desktop_ipc_principal *right) {
    return left->task_id == right->task_id &&
           left->generation == right->generation;
}

static int overlap(const uint8_t *left, uint32_t left_size,
                   const uint8_t *right, uint32_t right_size) {
    uintptr_t left_address = (uintptr_t)left;
    uintptr_t right_address = (uintptr_t)right;

    if ((uintptr_t)left_size > UINTPTR_MAX - left_address ||
        (uintptr_t)right_size > UINTPTR_MAX - right_address) {
        return 1;
    }

    return left_address < right_address + (uintptr_t)right_size &&
           right_address < left_address + (uintptr_t)left_size;
}

static duckos_desktop_ipc_status validate_slots(
    duckos_desktop_ipc_slot *slots,
    uint32_t count
) {
    uint32_t index;
    uint32_t other;

    if (slots == NULL || count == 0U ||
        count > DUCKOS_DESKTOP_IPC_MAX_QUEUE_SLOTS) {
        return DUCKOS_DESKTOP_IPC_INVALID_CAPACITY;
    }

    for (index = 0U; index < count; ++index) {
        if (slots[index].storage == NULL ||
            slots[index].storage_capacity <
                sizeof(DakDabi64DesktopRequestV1) ||
            slots[index].storage_capacity >
                DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES) {
            return DUCKOS_DESKTOP_IPC_INVALID_CAPACITY;
        }

        for (other = 0U; other < index; ++other) {
            if (overlap(slots[index].storage,
                        slots[index].storage_capacity,
                        slots[other].storage,
                        slots[other].storage_capacity)) {
                return DUCKOS_DESKTOP_IPC_INVALID_CAPACITY;
            }
        }
    }

    return DUCKOS_DESKTOP_IPC_OK;
}

static void init_queue(duckos_desktop_ipc_queue *queue) {
    uint32_t index;

    for (index = 0U; index < queue->capacity; ++index) {
        uint8_t *storage = queue->slots[index].storage;
        uint32_t storage_capacity = queue->slots[index].storage_capacity;

        memset(&queue->slots[index], 0, sizeof(queue->slots[index]));
        queue->slots[index].storage = storage;
        queue->slots[index].storage_capacity = storage_capacity;
    }

    queue->head = 0U;
    queue->tail = 0U;
    queue->count = 0U;
}

static void clear_slot(duckos_desktop_ipc_slot *slot) {
    uint8_t *storage = slot->storage;
    uint32_t storage_capacity = slot->storage_capacity;

    if (storage != NULL && slot->frame_size > 0U &&
        slot->frame_size <= storage_capacity) {
        memset(storage, 0, slot->frame_size);
    }

    memset(slot, 0, sizeof(*slot));
    slot->storage = storage;
    slot->storage_capacity = storage_capacity;
}

static void clear_queue(duckos_desktop_ipc_queue *queue) {
    uint32_t index;

    for (index = 0U; index < queue->capacity; ++index) {
        clear_slot(&queue->slots[index]);
    }

    queue->head = 0U;
    queue->tail = 0U;
    queue->count = 0U;
}

static int side_of(const duckos_desktop_ipc_endpoint *endpoint,
                   const duckos_desktop_ipc_principal *principal) {
    if (principal_equal(&endpoint->owner, principal)) {
        return 0;
    }
    if (principal_equal(&endpoint->peer, principal)) {
        return 1;
    }
    return -1;
}

duckos_desktop_ipc_status duckos_desktop_ipc_endpoint_init(
    duckos_desktop_ipc_endpoint *endpoint,
    uint64_t endpoint_id,
    duckos_desktop_ipc_principal owner,
    duckos_desktop_ipc_principal peer,
    duckos_desktop_ipc_slot *owner_to_peer_slots,
    uint32_t owner_to_peer_capacity,
    duckos_desktop_ipc_slot *peer_to_owner_slots,
    uint32_t peer_to_owner_capacity
) {
    uint32_t index;
    uint32_t other;
    duckos_desktop_ipc_status status;

    if (endpoint == NULL || endpoint_id == 0U ||
        !principal_valid(&owner) || !principal_valid(&peer) ||
        principal_equal(&owner, &peer)) {
        return DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT;
    }

    status = validate_slots(owner_to_peer_slots, owner_to_peer_capacity);
    if (status != DUCKOS_DESKTOP_IPC_OK) {
        return status;
    }

    status = validate_slots(peer_to_owner_slots, peer_to_owner_capacity);
    if (status != DUCKOS_DESKTOP_IPC_OK) {
        return status;
    }

    for (index = 0U; index < owner_to_peer_capacity; ++index) {
        for (other = 0U; other < peer_to_owner_capacity; ++other) {
            if (overlap(owner_to_peer_slots[index].storage,
                        owner_to_peer_slots[index].storage_capacity,
                        peer_to_owner_slots[other].storage,
                        peer_to_owner_slots[other].storage_capacity)) {
                return DUCKOS_DESKTOP_IPC_INVALID_CAPACITY;
            }
        }
    }

    memset(endpoint, 0, sizeof(*endpoint));
    endpoint->endpoint_id = endpoint_id;
    endpoint->owner = owner;
    endpoint->peer = peer;
    endpoint->outbound[0].slots = owner_to_peer_slots;
    endpoint->outbound[0].capacity = owner_to_peer_capacity;
    endpoint->outbound[1].slots = peer_to_owner_slots;
    endpoint->outbound[1].capacity = peer_to_owner_capacity;

    init_queue(&endpoint->outbound[0]);
    init_queue(&endpoint->outbound[1]);
    endpoint->active = 1U;

    return DUCKOS_DESKTOP_IPC_OK;
}

static duckos_desktop_ipc_status validate_message(
    duckos_desktop_ipc_message_kind message_kind,
    const void *frame,
    size_t frame_size,
    uint64_t expected_sequence,
    uint64_t *sequence,
    uint64_t *request_id,
    uint16_t *operation
) {
    if (frame == NULL || sequence == NULL || request_id == NULL ||
        operation == NULL || frame_size == 0U ||
        frame_size > DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES) {
        return DUCKOS_DESKTOP_IPC_MALFORMED_FRAME;
    }

    *sequence = 0U;
    *request_id = 0U;
    *operation = 0U;

    if (message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST ||
        message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_EVENT) {
        DakDabi64DesktopRequestV1 request;
        DakDabi64DesktopStatus abi_status;

        if (frame_size < sizeof(request)) {
            return DUCKOS_DESKTOP_IPC_MALFORMED_FRAME;
        }

        memcpy(&request, frame, sizeof(request));
        abi_status = dak_dabi64_desktop_request_validate(&request, frame_size);

        if (abi_status == DAK_DABI64_DESKTOP_STATUS_UNKNOWN_OPERATION) {
            return DUCKOS_DESKTOP_IPC_UNKNOWN_OPERATION;
        }
        if (abi_status != DAK_DABI64_DESKTOP_STATUS_OK) {
            return DUCKOS_DESKTOP_IPC_MALFORMED_FRAME;
        }
        if (request.sequence != expected_sequence) {
            return DUCKOS_DESKTOP_IPC_SEQUENCE_MISMATCH;
        }

        *sequence = request.sequence;
        *request_id = request.request_id;
        *operation = request.operation;
        return DUCKOS_DESKTOP_IPC_OK;
    }

    if (message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE) {
        DakDabi64DesktopResponseV1 response;
        DakDabi64DesktopStatus abi_status;

        if (frame_size < sizeof(response)) {
            return DUCKOS_DESKTOP_IPC_MALFORMED_FRAME;
        }

        memcpy(&response, frame, sizeof(response));
        abi_status = dak_dabi64_desktop_response_validate(&response,
                                                          frame_size);
        if (abi_status != DAK_DABI64_DESKTOP_STATUS_OK) {
            return DUCKOS_DESKTOP_IPC_MALFORMED_FRAME;
        }

        *request_id = response.request_id;
        /* Response v1 has no operation field. Do not mislabel its status. */
        *operation = 0U;
        return DUCKOS_DESKTOP_IPC_OK;
    }

    return DUCKOS_DESKTOP_IPC_INVALID_MESSAGE_KIND;
}

duckos_desktop_ipc_status duckos_desktop_ipc_send_message_admitted(
    duckos_desktop_ipc_endpoint *endpoint,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    duckos_desktop_ipc_message_kind message_kind,
    duckos_desktop_ipc_admit_fn admit,
    void *admit_context
) {
    duckos_desktop_ipc_status status;
    duckos_desktop_ipc_queue *queue;
    duckos_desktop_ipc_slot *slot;
    duckos_desktop_ipc_metadata metadata;
    uint64_t sequence;
    uint64_t request_id;
    uint16_t operation;
    uint64_t expected_sequence = 0U;
    int side;

    if (endpoint == NULL || !principal_valid(caller)) {
        return DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT;
    }
    if (endpoint->active == 0U) {
        return DUCKOS_DESKTOP_IPC_CLOSED;
    }

    side = side_of(endpoint, caller);
    if (side < 0) {
        return DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH;
    }

    if (message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST ||
        message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_EVENT) {
        if (endpoint->last_sequence[(uint32_t)side] == UINT64_MAX) {
            return DUCKOS_DESKTOP_IPC_SEQUENCE_EXHAUSTED;
        }
        expected_sequence = endpoint->last_sequence[(uint32_t)side] + 1U;
    }

    status = validate_message(message_kind, frame, frame_size,
                              expected_sequence, &sequence, &request_id,
                              &operation);
    if (status != DUCKOS_DESKTOP_IPC_OK) {
        return status;
    }

    queue = &endpoint->outbound[(uint32_t)side];
    if (queue->count == queue->capacity) {
        return DUCKOS_DESKTOP_IPC_QUEUE_FULL;
    }

    slot = &queue->slots[queue->tail];
    if (frame_size > slot->storage_capacity) {
        return DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL;
    }

    memmove(slot->storage, frame, frame_size);
    slot->frame_size = (uint32_t)frame_size;
    slot->sender_task_id = caller->task_id;
    slot->sender_generation = caller->generation;
    slot->receiver_task_id =
        side == 0 ? endpoint->peer.task_id : endpoint->owner.task_id;
    slot->receiver_generation =
        side == 0 ? endpoint->peer.generation : endpoint->owner.generation;
    slot->sequence = sequence;
    slot->request_id = request_id;
    slot->operation = operation;
    slot->message_kind = (uint16_t)message_kind;

    metadata.sender_task_id = slot->sender_task_id;
    metadata.sender_generation = slot->sender_generation;
    metadata.receiver_task_id = slot->receiver_task_id;
    metadata.receiver_generation = slot->receiver_generation;
    metadata.sequence = slot->sequence;
    metadata.request_id = slot->request_id;
    metadata.operation = slot->operation;
    metadata.message_kind = slot->message_kind;

    /*
     * The slot is not visible until admission commits. Callers serialize
     * endpoint operations, so the preflighted tail slot cannot be stolen.
     */
    if (admit != NULL) {
        status = admit(admit_context, caller, slot->storage,
                       frame_size, &metadata);
        if (status != DUCKOS_DESKTOP_IPC_OK) {
            clear_slot(slot);
            return status;
        }
    }

    queue->tail = (queue->tail + 1U) % queue->capacity;
    queue->count++;
    if (message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST ||
        message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_EVENT) {
        endpoint->last_sequence[(uint32_t)side] = sequence;
    }

    return DUCKOS_DESKTOP_IPC_OK;
}

duckos_desktop_ipc_status duckos_desktop_ipc_send(
    duckos_desktop_ipc_endpoint *endpoint,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size
) {
    return duckos_desktop_ipc_send_message_admitted(
        endpoint, caller, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST, NULL, NULL
    );
}

duckos_desktop_ipc_status duckos_desktop_ipc_receive_admitted(
    duckos_desktop_ipc_endpoint *endpoint,
    const duckos_desktop_ipc_principal *caller,
    void *frame,
    size_t frame_capacity,
    size_t *frame_size,
    duckos_desktop_ipc_metadata *metadata,
    duckos_desktop_ipc_admit_fn admit,
    void *admit_context
) {
    duckos_desktop_ipc_queue *queue;
    duckos_desktop_ipc_slot *slot;
    duckos_desktop_ipc_metadata received_metadata;
    duckos_desktop_ipc_status status;
    int side;

    if (frame_size != NULL) {
        *frame_size = 0U;
    }
    if (metadata != NULL) {
        memset(metadata, 0, sizeof(*metadata));
    }
    if (endpoint == NULL || !principal_valid(caller) ||
        frame_size == NULL || metadata == NULL) {
        return DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT;
    }
    if (endpoint->active == 0U) {
        return DUCKOS_DESKTOP_IPC_CLOSED;
    }

    side = side_of(endpoint, caller);
    if (side < 0) {
        return DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH;
    }

    queue = &endpoint->outbound[(uint32_t)(1 - side)];
    if (queue->count == 0U) {
        return DUCKOS_DESKTOP_IPC_QUEUE_EMPTY;
    }

    slot = &queue->slots[queue->head];
    if (slot->receiver_task_id != caller->task_id ||
        slot->receiver_generation != caller->generation) {
        return DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
    }

    if (slot->storage == NULL || slot->frame_size == 0U ||
        slot->frame_size > slot->storage_capacity ||
        slot->frame_size > DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES) {
        return DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
    }

    *frame_size = slot->frame_size;
    if (frame == NULL || frame_capacity < slot->frame_size) {
        return DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL;
    }
    if (overlap((const uint8_t *)frame, slot->frame_size,
                slot->storage, slot->frame_size)) {
        return DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT;
    }

    received_metadata.sender_task_id = slot->sender_task_id;
    received_metadata.sender_generation = slot->sender_generation;
    received_metadata.receiver_task_id = slot->receiver_task_id;
    received_metadata.receiver_generation = slot->receiver_generation;
    received_metadata.sequence = slot->sequence;
    received_metadata.request_id = slot->request_id;
    received_metadata.operation = slot->operation;
    received_metadata.message_kind = slot->message_kind;

    if (admit != NULL) {
        status = admit(admit_context, caller, slot->storage,
                       slot->frame_size, &received_metadata);
        if (status != DUCKOS_DESKTOP_IPC_OK) {
            return status;
        }
    }

    memmove(frame, slot->storage, slot->frame_size);
    *metadata = received_metadata;

    clear_slot(slot);
    queue->head = (queue->head + 1U) % queue->capacity;
    queue->count--;
    if (queue->count == 0U) {
        queue->tail = queue->head;
    }

    return DUCKOS_DESKTOP_IPC_OK;
}

duckos_desktop_ipc_status duckos_desktop_ipc_receive(
    duckos_desktop_ipc_endpoint *endpoint,
    const duckos_desktop_ipc_principal *caller,
    void *frame,
    size_t frame_capacity,
    size_t *frame_size,
    duckos_desktop_ipc_metadata *metadata
) {
    return duckos_desktop_ipc_receive_admitted(
        endpoint, caller, frame, frame_capacity, frame_size, metadata,
        NULL, NULL
    );
}

duckos_desktop_ipc_status duckos_desktop_ipc_endpoint_close(
    duckos_desktop_ipc_endpoint *endpoint,
    const duckos_desktop_ipc_principal *caller
) {
    if (endpoint == NULL || !principal_valid(caller)) {
        return DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT;
    }
    if (endpoint->active == 0U) {
        return DUCKOS_DESKTOP_IPC_CLOSED;
    }
    if (!principal_equal(&endpoint->owner, caller)) {
        return DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH;
    }

    clear_queue(&endpoint->outbound[0]);
    clear_queue(&endpoint->outbound[1]);
    endpoint->active = 0U;
    return DUCKOS_DESKTOP_IPC_OK;
}

const char *duckos_desktop_ipc_status_name(duckos_desktop_ipc_status status) {
    switch (status) {
    case DUCKOS_DESKTOP_IPC_OK: return "ok";
    case DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT: return "invalid-argument";
    case DUCKOS_DESKTOP_IPC_INVALID_CAPACITY: return "invalid-capacity";
    case DUCKOS_DESKTOP_IPC_CLOSED: return "closed";
    case DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH: return "identity-mismatch";
    case DUCKOS_DESKTOP_IPC_QUEUE_FULL: return "queue-full";
    case DUCKOS_DESKTOP_IPC_QUEUE_EMPTY: return "queue-empty";
    case DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL: return "buffer-too-small";
    case DUCKOS_DESKTOP_IPC_MALFORMED_FRAME: return "malformed-frame";
    case DUCKOS_DESKTOP_IPC_UNKNOWN_OPERATION: return "unknown-operation";
    case DUCKOS_DESKTOP_IPC_NOT_DESKTOP_OPERATION: return "not-desktop-operation";
    case DUCKOS_DESKTOP_IPC_SEQUENCE_MISMATCH: return "sequence-mismatch";
    case DUCKOS_DESKTOP_IPC_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
    case DUCKOS_DESKTOP_IPC_INTERNAL_ERROR: return "internal-error";
    case DUCKOS_DESKTOP_IPC_INVALID_MESSAGE_KIND: return "invalid-message-kind";
    }
    return "unknown-status";
}
