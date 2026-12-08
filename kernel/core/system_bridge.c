#include "system_bridge.h"

#include "dak/reaper/dabi64_desktop.h"

#include <string.h>

typedef struct DakSystemBridgeAdmissionContext {
    DakSystemBridge *bridge;
    uint32_t side;
    uint64_t now;
    uint64_t required_rights;
    DakSystemBridgeStatus result;
    DakSystemBridgeStatus drop_result;
} DakSystemBridgeAdmissionContext;

static dak_capability_principal capability_principal(
    const duckos_desktop_ipc_principal *principal
) {
    dak_capability_principal result;
    result.id = principal->task_id;
    result.generation = principal->generation;
    return result;
}

static int ipc_principal_equal(
    const duckos_desktop_ipc_principal *left,
    const duckos_desktop_ipc_principal *right
) {
    return left->task_id == right->task_id &&
           left->generation == right->generation;
}

static int bridge_side(
    const DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller
) {
    if (ipc_principal_equal(&bridge->endpoint->owner, caller)) {
        return 0;
    }
    if (ipc_principal_equal(&bridge->endpoint->peer, caller)) {
        return 1;
    }
    return -1;
}

static DakSystemBridgeStatus map_capability_status(
    dak_capability_status status
) {
    switch (status) {
    case DAK_CAPABILITY_OK:
        return DAK_SYSTEM_BRIDGE_OK;
    case DAK_CAPABILITY_ACCESS_DENIED:
    case DAK_CAPABILITY_EXPIRED:
        return DAK_SYSTEM_BRIDGE_ACCESS_DENIED;
    case DAK_CAPABILITY_QUOTA_EXCEEDED:
    case DAK_CAPABILITY_TABLE_FULL:
    case DAK_CAPABILITY_OVERFLOW:
        return DAK_SYSTEM_BRIDGE_RESOURCE_LIMIT;
    case DAK_CAPABILITY_SEQUENCE_MISMATCH:
        return DAK_SYSTEM_BRIDGE_SEQUENCE_MISMATCH;
    case DAK_CAPABILITY_SEQUENCE_EXHAUSTED:
        return DAK_SYSTEM_BRIDGE_SEQUENCE_EXHAUSTED;
    case DAK_CAPABILITY_NOT_INITIALIZED:
    case DAK_CAPABILITY_STALE_HANDLE:
    case DAK_CAPABILITY_EPOCH_MISMATCH:
    case DAK_CAPABILITY_INVALID_ARGUMENT:
    case DAK_CAPABILITY_RESOURCE_MISMATCH:
    case DAK_CAPABILITY_SCOPE_MISMATCH:
    case DAK_CAPABILITY_TICKET_INVALID:
    case DAK_CAPABILITY_GENERATION_EXHAUSTED:
    default:
        return DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY;
    }
}

static DakSystemBridgeStatus map_ipc_status(
    duckos_desktop_ipc_status status
) {
    switch (status) {
    case DUCKOS_DESKTOP_IPC_OK:
        return DAK_SYSTEM_BRIDGE_OK;
    case DUCKOS_DESKTOP_IPC_INVALID_ARGUMENT:
    case DUCKOS_DESKTOP_IPC_INVALID_CAPACITY:
    case DUCKOS_DESKTOP_IPC_INVALID_MESSAGE_KIND:
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    case DUCKOS_DESKTOP_IPC_CLOSED:
        return DAK_SYSTEM_BRIDGE_CLOSED;
    case DUCKOS_DESKTOP_IPC_IDENTITY_MISMATCH:
        return DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;
    case DUCKOS_DESKTOP_IPC_QUEUE_FULL:
        return DAK_SYSTEM_BRIDGE_QUEUE_FULL;
    case DUCKOS_DESKTOP_IPC_QUEUE_EMPTY:
        return DAK_SYSTEM_BRIDGE_QUEUE_EMPTY;
    case DUCKOS_DESKTOP_IPC_BUFFER_TOO_SMALL:
        return DAK_SYSTEM_BRIDGE_BUFFER_TOO_SMALL;
    case DUCKOS_DESKTOP_IPC_MALFORMED_FRAME:
    case DUCKOS_DESKTOP_IPC_NOT_DESKTOP_OPERATION:
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    case DUCKOS_DESKTOP_IPC_UNKNOWN_OPERATION:
        return DAK_SYSTEM_BRIDGE_UNKNOWN_OPERATION;
    case DUCKOS_DESKTOP_IPC_SEQUENCE_MISMATCH:
        return DAK_SYSTEM_BRIDGE_SEQUENCE_MISMATCH;
    case DUCKOS_DESKTOP_IPC_SEQUENCE_EXHAUSTED:
        return DAK_SYSTEM_BRIDGE_SEQUENCE_EXHAUSTED;
    case DUCKOS_DESKTOP_IPC_INTERNAL_ERROR:
    default:
        return DAK_SYSTEM_BRIDGE_INTERNAL_ERROR;
    }
}

static DakSystemBridgeStatus validate_capability_binding(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal owner,
    uint64_t required_rights,
    uint64_t endpoint_id,
    uint64_t endpoint_generation
) {
    dak_capability_view view;
    dak_capability_status status;

    memset(&view, 0, sizeof(view));
    status = dak_capability_query(ledger, handle, owner, &view);
    if (status != DAK_CAPABILITY_OK) {
        return map_capability_status(status);
    }

    if (view.grant.resource_type != (uint32_t)DAK_RESOURCE_IPC_ENDPOINT ||
        view.grant.object_id != endpoint_id ||
        view.grant.object_generation != endpoint_generation ||
        (view.grant.rights & required_rights) != required_rights ||
        view.grant.range_begin != 0U ||
        view.grant.range_end < DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES) {
        return DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY;
    }

    return DAK_SYSTEM_BRIDGE_OK;
}

static DakSystemBridgeStatus authorize_bytes(
    DakSystemBridge *bridge,
    dak_capability_handle handle,
    const duckos_desktop_ipc_principal *caller,
    uint64_t required_rights,
    size_t frame_size,
    uint64_t now
) {
    dak_capability_principal principal;
    dak_capability_view view;
    dak_capability_ticket ticket;
    dak_capability_status status;
    uint64_t byte_count;

    if (frame_size > DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES) {
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    }

    principal = capability_principal(caller);
    memset(&view, 0, sizeof(view));
    status = dak_capability_query(bridge->ledger, handle, principal, &view);
    if (status != DAK_CAPABILITY_OK) {
        return map_capability_status(status);
    }

    if (view.grant.resource_type != (uint32_t)DAK_RESOURCE_IPC_ENDPOINT ||
        view.grant.object_id != bridge->endpoint->endpoint_id ||
        view.grant.object_generation != bridge->endpoint_generation ||
        (view.grant.rights & required_rights) != required_rights ||
        view.grant.range_begin != 0U ||
        view.grant.range_end < (uint64_t)frame_size) {
        return DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY;
    }

    byte_count = (uint64_t)frame_size;
    memset(&ticket, 0, sizeof(ticket));
    status = dak_capability_reserve(
        bridge->ledger,
        handle,
        principal,
        required_rights,
        (uint32_t)DAK_RESOURCE_IPC_ENDPOINT,
        bridge->endpoint->endpoint_id,
        bridge->endpoint_generation,
        0U,
        byte_count,
        view.next_sequence,
        now,
        &ticket
    );
    if (status != DAK_CAPABILITY_OK) {
        return map_capability_status(status);
    }

    status = dak_capability_commit(bridge->ledger, ticket, principal,
                                   byte_count);
    if (status != DAK_CAPABILITY_OK) {
        (void)dak_capability_abort(bridge->ledger, ticket, principal);
        return map_capability_status(status);
    }

    return DAK_SYSTEM_BRIDGE_OK;
}

static duckos_desktop_ipc_status send_admit(
    void *context,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    const duckos_desktop_ipc_metadata *metadata
) {
    DakSystemBridgeAdmissionContext *admission =
        (DakSystemBridgeAdmissionContext *)context;
    DakSystemBridge *bridge = admission->bridge;
    int side = bridge_side(bridge, caller);

    (void)frame;
    (void)metadata;

    if (side < 0 || (uint32_t)side != admission->side) {
        admission->result = DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;
    } else {
        admission->result = authorize_bytes(
            bridge, bridge->submit[admission->side], caller,
            admission->required_rights, frame_size, admission->now
        );
    }

    return admission->result == DAK_SYSTEM_BRIDGE_OK
        ? DUCKOS_DESKTOP_IPC_OK
        : DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
}

static int find_pending(
    const DakSystemBridgePending *table,
    uint64_t request_id
) {
    uint32_t index;

    for (index = 0U; index < DAK_SYSTEM_BRIDGE_MAX_PENDING; ++index) {
        if (table[index].active != 0U &&
            table[index].request_id == request_id) {
            return (int)index;
        }
    }
    return -1;
}

static int find_free_pending(const DakSystemBridgePending *table) {
    uint32_t index;

    for (index = 0U; index < DAK_SYSTEM_BRIDGE_MAX_PENDING; ++index) {
        if (table[index].active == 0U) {
            return (int)index;
        }
    }
    return -1;
}

static int find_replyable(
    const DakSystemBridgeReplyable *table,
    uint64_t request_id
) {
    uint32_t index;

    for (index = 0U; index < DAK_SYSTEM_BRIDGE_MAX_PENDING; ++index) {
        if (table[index].active != 0U &&
            table[index].request_id == request_id) {
            return (int)index;
        }
    }
    return -1;
}

static int find_free_replyable(const DakSystemBridgeReplyable *table) {
    uint32_t index;

    for (index = 0U; index < DAK_SYSTEM_BRIDGE_MAX_PENDING; ++index) {
        if (table[index].active == 0U) {
            return (int)index;
        }
    }
    return -1;
}

static DakSystemBridgeStatus read_request_header(
    const void *frame,
    size_t frame_size,
    DakDabi64DesktopRequestV1 *request
) {
    DakDabi64DesktopStatus status;

    if (frame == NULL || request == NULL ||
        frame_size < sizeof(*request) ||
        frame_size > DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES) {
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    }

    memcpy(request, frame, sizeof(*request));
    status = dak_dabi64_desktop_request_validate(request, frame_size);
    if (status == DAK_DABI64_DESKTOP_STATUS_UNKNOWN_OPERATION) {
        return DAK_SYSTEM_BRIDGE_UNKNOWN_OPERATION;
    }
    if (status != DAK_DABI64_DESKTOP_STATUS_OK) {
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    }

    return DAK_SYSTEM_BRIDGE_OK;
}

static DakSystemBridgeStatus read_response_header(
    const void *frame,
    size_t frame_size,
    DakDabi64DesktopResponseV1 *response
) {
    if (frame == NULL || response == NULL ||
        frame_size < sizeof(*response) ||
        frame_size > DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES) {
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    }

    memcpy(response, frame, sizeof(*response));
    if (dak_dabi64_desktop_response_validate(response, frame_size) !=
        DAK_DABI64_DESKTOP_STATUS_OK) {
        return DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
    }

    return DAK_SYSTEM_BRIDGE_OK;
}

DakSystemBridgeStatus dak_system_bridge_init(
    DakSystemBridge *bridge,
    duckos_desktop_ipc_endpoint *endpoint,
    dak_capability_ledger *ledger,
    uint64_t endpoint_generation,
    dak_capability_handle owner_submit,
    dak_capability_handle owner_read,
    dak_capability_handle peer_submit,
    dak_capability_handle peer_read
) {
    DakSystemBridge candidate;
    DakSystemBridgeStatus status;
    dak_capability_principal owner;
    dak_capability_principal peer;

    if (bridge == NULL || endpoint == NULL || ledger == NULL ||
        endpoint_generation == 0U || endpoint->active == 0U ||
        endpoint->endpoint_id == 0U) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    owner = capability_principal(&endpoint->owner);
    peer = capability_principal(&endpoint->peer);

    status = validate_capability_binding(
        ledger, owner_submit, owner, DAK_CAP_SUBMIT,
        endpoint->endpoint_id, endpoint_generation
    );
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    status = validate_capability_binding(
        ledger, owner_read, owner, DAK_CAP_READ,
        endpoint->endpoint_id, endpoint_generation
    );
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    status = validate_capability_binding(
        ledger, peer_submit, peer, DAK_CAP_SUBMIT,
        endpoint->endpoint_id, endpoint_generation
    );
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    status = validate_capability_binding(
        ledger, peer_read, peer, DAK_CAP_READ,
        endpoint->endpoint_id, endpoint_generation
    );
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    memset(&candidate, 0, sizeof(candidate));
    candidate.endpoint = endpoint;
    candidate.ledger = ledger;
    candidate.endpoint_generation = endpoint_generation;
    candidate.submit[0] = owner_submit;
    candidate.read[0] = owner_read;
    candidate.submit[1] = peer_submit;
    candidate.read[1] = peer_read;
    candidate.active = 1U;

    *bridge = candidate;
    return DAK_SYSTEM_BRIDGE_OK;
}

static DakSystemBridgeStatus send_message(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    duckos_desktop_ipc_message_kind message_kind,
    uint64_t now
) {
    DakSystemBridgeAdmissionContext admission;
    duckos_desktop_ipc_status ipc_status;
    int side;

    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (caller == NULL || frame == NULL) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    side = bridge_side(bridge, caller);
    if (side < 0) return DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;

    memset(&admission, 0, sizeof(admission));
    admission.bridge = bridge;
    admission.side = (uint32_t)side;
    admission.now = now;
    admission.required_rights = DAK_CAP_SUBMIT;
    admission.result = DAK_SYSTEM_BRIDGE_OK;

    ipc_status = duckos_desktop_ipc_send_message_admitted(
        bridge->endpoint, caller, frame, frame_size, message_kind,
        send_admit, &admission
    );

    if (admission.result != DAK_SYSTEM_BRIDGE_OK) {
        return admission.result;
    }
    return map_ipc_status(ipc_status);
}

DakSystemBridgeStatus dak_system_bridge_send_request(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now,
    uint64_t expires_at
) {
    DakDabi64DesktopRequestV1 request;
    DakSystemBridgeStatus status;
    DakSystemBridgePending *pending;
    int side;
    int pending_index;

    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (caller == NULL || frame == NULL || expires_at <= now) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    status = read_request_header(frame, frame_size, &request);
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    side = bridge_side(bridge, caller);
    if (side < 0) return DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;

    if (find_pending(bridge->pending[(uint32_t)side],
                     request.request_id) >= 0) {
        return DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST;
    }

    pending_index = find_free_pending(bridge->pending[(uint32_t)side]);
    if (pending_index < 0) return DAK_SYSTEM_BRIDGE_PENDING_TABLE_FULL;

    pending = &bridge->pending[(uint32_t)side][(uint32_t)pending_index];
    pending->request_id = request.request_id;
    pending->expires_at = expires_at;
    pending->active = 1U;

    status = send_message(
        bridge, caller, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST, now
    );

    if (status != DAK_SYSTEM_BRIDGE_OK) {
        memset(pending, 0, sizeof(*pending));
    }

    return status;
}

DakSystemBridgeStatus dak_system_bridge_send_event(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now
) {
    DakDabi64DesktopRequestV1 request;
    DakSystemBridgeStatus status;

    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (caller == NULL || frame == NULL) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    status = read_request_header(frame, frame_size, &request);
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    return send_message(
        bridge, caller, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_EVENT, now
    );
}

DakSystemBridgeStatus dak_system_bridge_send_response(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now
) {
    DakDabi64DesktopResponseV1 response;
    DakSystemBridgeStatus status;
    DakSystemBridgeReplyable *replyable;
    int side;
    int reply_index;

    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (caller == NULL || frame == NULL) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    status = read_response_header(frame, frame_size, &response);
    if (status != DAK_SYSTEM_BRIDGE_OK) return status;

    side = bridge_side(bridge, caller);
    if (side < 0) return DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;

    reply_index = find_replyable(bridge->replyable[(uint32_t)side],
                                 response.request_id);
    if (reply_index < 0) return DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE;

    replyable = &bridge->replyable[(uint32_t)side][(uint32_t)reply_index];
    if (replyable->in_flight != 0U) {
        return DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST;
    }

    replyable->in_flight = 1U;
    status = send_message(
        bridge, caller, frame, frame_size,
        DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE, now
    );

    if (status == DAK_SYSTEM_BRIDGE_OK) {
        memset(replyable, 0, sizeof(*replyable));
    } else {
        replyable->in_flight = 0U;
    }

    return status;
}

static duckos_desktop_ipc_status receive_admit(
    void *context,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    const duckos_desktop_ipc_metadata *metadata
) {
    DakSystemBridgeAdmissionContext *admission =
        (DakSystemBridgeAdmissionContext *)context;
    DakSystemBridge *bridge = admission->bridge;
    DakSystemBridgeStatus authorization;
    int side = bridge_side(bridge, caller);
    int reply_index = -1;
    int pending_index = -1;
    int duplicate = 0;
    int table_full = 0;

    if (side < 0 || (uint32_t)side != admission->side) {
        admission->result = DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;
        return DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
    }

    if (metadata->message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST) {
        duplicate = find_replyable(
            bridge->replyable[admission->side], metadata->request_id
        ) >= 0;
        reply_index = find_free_replyable(
            bridge->replyable[admission->side]
        );
        table_full = reply_index < 0;
        if (duplicate != 0) {
            admission->drop_result = DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST;
        } else if (table_full != 0) {
            admission->drop_result = DAK_SYSTEM_BRIDGE_PENDING_TABLE_FULL;
        }
    } else if (metadata->message_kind ==
               DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE) {
        pending_index = find_pending(
            bridge->pending[admission->side], metadata->request_id
        );
        if (pending_index < 0) {
            admission->drop_result = DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE;
        } else if (admission->now >=
                   bridge->pending[admission->side]
                       [(uint32_t)pending_index].expires_at) {
            admission->drop_result = DAK_SYSTEM_BRIDGE_REQUEST_TIMEOUT;
        }
    } else if (metadata->message_kind != DUCKOS_DESKTOP_IPC_MESSAGE_EVENT) {
        admission->result = DAK_SYSTEM_BRIDGE_MALFORMED_FRAME;
        return DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
    }

    authorization = authorize_bytes(
        bridge, bridge->read[admission->side], caller,
        admission->required_rights, frame_size, admission->now
    );
    if (authorization != DAK_SYSTEM_BRIDGE_OK) {
        admission->result = authorization;
        return DUCKOS_DESKTOP_IPC_INTERNAL_ERROR;
    }

    if (metadata->message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_REQUEST &&
        admission->drop_result == DAK_SYSTEM_BRIDGE_OK) {
        DakSystemBridgeReplyable *replyable =
            &bridge->replyable[admission->side][(uint32_t)reply_index];
        replyable->request_id = metadata->request_id;
        replyable->active = 1U;
        replyable->in_flight = 0U;
    }

    if (metadata->message_kind == DUCKOS_DESKTOP_IPC_MESSAGE_RESPONSE &&
        pending_index >= 0) {
        memset(&bridge->pending[admission->side][(uint32_t)pending_index],
               0, sizeof(bridge->pending[admission->side][0]));
    }

    admission->result = DAK_SYSTEM_BRIDGE_OK;
    (void)frame;
    return DUCKOS_DESKTOP_IPC_OK;
}

static void zero_frame(void *frame, size_t frame_size) {
    volatile uint8_t *bytes = (volatile uint8_t *)frame;
    size_t index;

    for (index = 0U; index < frame_size; ++index) {
        bytes[index] = 0U;
    }
}

DakSystemBridgeStatus dak_system_bridge_receive(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    void *frame,
    size_t frame_capacity,
    size_t *frame_size,
    duckos_desktop_ipc_metadata *metadata,
    uint64_t now
) {
    DakSystemBridgeAdmissionContext admission;
    duckos_desktop_ipc_status ipc_status;
    int side;

    if (frame_size != NULL) *frame_size = 0U;
    if (metadata != NULL) memset(metadata, 0, sizeof(*metadata));

    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (caller == NULL || frame_size == NULL || metadata == NULL) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    side = bridge_side(bridge, caller);
    if (side < 0) return DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH;

    memset(&admission, 0, sizeof(admission));
    admission.bridge = bridge;
    admission.side = (uint32_t)side;
    admission.now = now;
    admission.required_rights = DAK_CAP_READ;
    admission.result = DAK_SYSTEM_BRIDGE_OK;
    admission.drop_result = DAK_SYSTEM_BRIDGE_OK;

    ipc_status = duckos_desktop_ipc_receive_admitted(
        bridge->endpoint, caller, frame, frame_capacity, frame_size,
        metadata, receive_admit, &admission
    );

    if (admission.result != DAK_SYSTEM_BRIDGE_OK) {
        return admission.result;
    }

    if (ipc_status != DUCKOS_DESKTOP_IPC_OK) {
        return map_ipc_status(ipc_status);
    }

    if (admission.drop_result != DAK_SYSTEM_BRIDGE_OK) {
        if (frame != NULL && *frame_size > 0U &&
            *frame_size <= frame_capacity) {
            zero_frame(frame, *frame_size);
        }
        *frame_size = 0U;
        memset(metadata, 0, sizeof(*metadata));
        return admission.drop_result;
    }

    return DAK_SYSTEM_BRIDGE_OK;
}

DakSystemBridgeStatus dak_system_bridge_maintenance(
    DakSystemBridge *bridge,
    uint64_t now,
    uint32_t *expired_count
) {
    uint32_t side;
    uint32_t index;
    uint32_t expired = 0U;

    if (expired_count != NULL) *expired_count = 0U;
    if (bridge == NULL || bridge->active == 0U ||
        bridge->endpoint == NULL || bridge->ledger == NULL) {
        return DAK_SYSTEM_BRIDGE_NOT_INITIALIZED;
    }
    if (expired_count == NULL) {
        return DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT;
    }

    for (side = 0U; side < 2U; ++side) {
        for (index = 0U; index < DAK_SYSTEM_BRIDGE_MAX_PENDING; ++index) {
            DakSystemBridgePending *pending =
                &bridge->pending[side][index];
            if (pending->active != 0U && now >= pending->expires_at) {
                memset(pending, 0, sizeof(*pending));
                expired++;
            }
        }
    }

    *expired_count = expired;
    return DAK_SYSTEM_BRIDGE_OK;
}

const char *dak_system_bridge_status_name(DakSystemBridgeStatus status) {
    switch (status) {
    case DAK_SYSTEM_BRIDGE_OK: return "ok";
    case DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SYSTEM_BRIDGE_NOT_INITIALIZED: return "not-initialized";
    case DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY: return "invalid-capability";
    case DAK_SYSTEM_BRIDGE_ACCESS_DENIED: return "access-denied";
    case DAK_SYSTEM_BRIDGE_QUEUE_FULL: return "queue-full";
    case DAK_SYSTEM_BRIDGE_QUEUE_EMPTY: return "queue-empty";
    case DAK_SYSTEM_BRIDGE_BUFFER_TOO_SMALL: return "buffer-too-small";
    case DAK_SYSTEM_BRIDGE_MALFORMED_FRAME: return "malformed-frame";
    case DAK_SYSTEM_BRIDGE_UNKNOWN_OPERATION: return "unknown-operation";
    case DAK_SYSTEM_BRIDGE_SEQUENCE_MISMATCH: return "sequence-mismatch";
    case DAK_SYSTEM_BRIDGE_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
    case DAK_SYSTEM_BRIDGE_RESOURCE_LIMIT: return "resource-limit";
    case DAK_SYSTEM_BRIDGE_PENDING_TABLE_FULL: return "pending-table-full";
    case DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST: return "duplicate-request";
    case DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE: return "unmatched-response";
    case DAK_SYSTEM_BRIDGE_REQUEST_TIMEOUT: return "request-timeout";
    case DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH: return "identity-mismatch";
    case DAK_SYSTEM_BRIDGE_CLOSED: return "closed";
    case DAK_SYSTEM_BRIDGE_INTERNAL_ERROR: return "internal-error";
    }
    return "unknown-status";
}
