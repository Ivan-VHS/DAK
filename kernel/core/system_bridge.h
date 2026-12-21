#ifndef DAK_SYSTEM_BRIDGE_H
#define DAK_SYSTEM_BRIDGE_H

#include "capability_ledger.h"
#include "desktop_ipc.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_BRIDGE_VERSION 1U
#define DAK_SYSTEM_BRIDGE_MAX_PENDING 16U
#define DAK_SYSTEM_BRIDGE_MAX_FRAME_BYTES DUCKOS_DESKTOP_IPC_MAX_FRAME_BYTES

typedef enum DakSystemBridgeStatus {
    DAK_SYSTEM_BRIDGE_OK = 0,
    DAK_SYSTEM_BRIDGE_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_BRIDGE_NOT_INITIALIZED = -2,
    DAK_SYSTEM_BRIDGE_INVALID_CAPABILITY = -3,
    DAK_SYSTEM_BRIDGE_ACCESS_DENIED = -4,
    DAK_SYSTEM_BRIDGE_QUEUE_FULL = -5,
    DAK_SYSTEM_BRIDGE_QUEUE_EMPTY = -6,
    DAK_SYSTEM_BRIDGE_BUFFER_TOO_SMALL = -7,
    DAK_SYSTEM_BRIDGE_MALFORMED_FRAME = -8,
    DAK_SYSTEM_BRIDGE_UNKNOWN_OPERATION = -9,
    DAK_SYSTEM_BRIDGE_SEQUENCE_MISMATCH = -10,
    DAK_SYSTEM_BRIDGE_SEQUENCE_EXHAUSTED = -11,
    DAK_SYSTEM_BRIDGE_RESOURCE_LIMIT = -12,
    DAK_SYSTEM_BRIDGE_PENDING_TABLE_FULL = -13,
    DAK_SYSTEM_BRIDGE_DUPLICATE_REQUEST = -14,
    DAK_SYSTEM_BRIDGE_UNMATCHED_RESPONSE = -15,
    DAK_SYSTEM_BRIDGE_REQUEST_TIMEOUT = -16,
    DAK_SYSTEM_BRIDGE_IDENTITY_MISMATCH = -17,
    DAK_SYSTEM_BRIDGE_CLOSED = -18,
    DAK_SYSTEM_BRIDGE_INTERNAL_ERROR = -19
} DakSystemBridgeStatus;

typedef struct DakSystemBridgePending {
    uint64_t request_id;
    uint64_t expires_at;
    uint32_t active;
} DakSystemBridgePending;

typedef struct DakSystemBridgeReplyable {
    uint64_t request_id;
    uint32_t active;
    uint32_t in_flight;
} DakSystemBridgeReplyable;

/*
 * Kernel/service-owned coordinator over the bounded DABI64 endpoint.
 * Capability handles and the endpoint pointer are never copied from user data.
 *
 * Endpoint operations must be serialized by the owning kernel service. This
 * object deliberately adds no hidden locks and must not be called from NMI.
 */
typedef struct DakSystemBridge {
    duckos_desktop_ipc_endpoint *endpoint;
    dak_capability_ledger *ledger;
    uint64_t endpoint_generation;
    dak_capability_handle submit[2];
    dak_capability_handle read[2];
    DakSystemBridgePending pending[2][DAK_SYSTEM_BRIDGE_MAX_PENDING];
    DakSystemBridgeReplyable replyable[2][DAK_SYSTEM_BRIDGE_MAX_PENDING];
    uint32_t active;
} DakSystemBridge;

/*
 * Each side needs a SUBMIT and READ grant for the same IPC_ENDPOINT
 * {endpoint_id, endpoint_generation}. Grants must cover [0, MAX_FRAME_BYTES).
 */
DakSystemBridgeStatus dak_system_bridge_init(
    DakSystemBridge *bridge,
    duckos_desktop_ipc_endpoint *endpoint,
    dak_capability_ledger *ledger,
    uint64_t endpoint_generation,
    dak_capability_handle owner_submit,
    dak_capability_handle owner_read,
    dak_capability_handle peer_submit,
    dak_capability_handle peer_read
);

/* Request frames use DakDabi64DesktopRequestV1 and require a future deadline. */
DakSystemBridgeStatus dak_system_bridge_send_request(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now,
    uint64_t expires_at
);

/* Events use the request header but do not allocate a response-pending entry. */
DakSystemBridgeStatus dak_system_bridge_send_event(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now
);

/* A response is accepted for sending only after its request was received. */
DakSystemBridgeStatus dak_system_bridge_send_response(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    const void *frame,
    size_t frame_size,
    uint64_t now
);

/*
 * A valid response completes the matching local request. Unmatched or late
 * responses are consumed and discarded, with the output buffer zeroed.
 */
DakSystemBridgeStatus dak_system_bridge_receive(
    DakSystemBridge *bridge,
    const duckos_desktop_ipc_principal *caller,
    void *frame,
    size_t frame_capacity,
    size_t *frame_size,
    duckos_desktop_ipc_metadata *metadata,
    uint64_t now
);

/* Expire pending requests at the exclusive expires_at boundary. */
DakSystemBridgeStatus dak_system_bridge_maintenance(
    DakSystemBridge *bridge,
    uint64_t now,
    uint32_t *expired_count
);

const char *dak_system_bridge_status_name(DakSystemBridgeStatus status);

#ifdef __cplusplus
}
#endif

#endif
