#ifndef DAK_IPC_BUS_H
#define DAK_IPC_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_IPC_ABI 1u
#define DAK_IPC_MAX_ENDPOINTS 64u
#define DAK_IPC_MAX_MESSAGES_PER_ENDPOINT 16u
#define DAK_IPC_MAX_SENDERS 16u
#define DAK_IPC_LABEL_BYTES 48u
#define DAK_IPC_PAYLOAD_BYTES 128u

typedef enum dak_ipc_status {
    DAK_IPC_OK = 0,
    DAK_IPC_INVALID_ARGUMENT = 1,
    DAK_IPC_PERMISSION_DENIED = 2,
    DAK_IPC_CAPACITY = 3,
    DAK_IPC_NOT_FOUND = 4,
    DAK_IPC_ALREADY_EXISTS = 5,
    DAK_IPC_QUEUE_FULL = 6,
    DAK_IPC_QUEUE_EMPTY = 7,
    DAK_IPC_STALE_HANDLE = 8,
    DAK_IPC_OVERFLOW = 9
} dak_ipc_status;

typedef struct dak_ipc_endpoint_handle {
    uint32_t id;
    uint32_t generation;
} dak_ipc_endpoint_handle;

typedef struct dak_ipc_message {
    uint64_t sequence;
    uint64_t timestamp_ns;
    uint32_t sender_process;
    uint32_t message_type;
    uint32_t payload_bytes;
    uint8_t payload[DAK_IPC_PAYLOAD_BYTES];
} dak_ipc_message;

typedef struct dak_ipc_queued_message {
    dak_ipc_message message;
    bool occupied;
} dak_ipc_queued_message;

typedef struct dak_ipc_endpoint {
    dak_ipc_endpoint_handle handle;
    uint32_t owner_process;
    char label[DAK_IPC_LABEL_BYTES];
    uint32_t allowed_senders[DAK_IPC_MAX_SENDERS];
    uint32_t allowed_sender_count;
    dak_ipc_queued_message queue[DAK_IPC_MAX_MESSAGES_PER_ENDPOINT];
    uint32_t queue_capacity;
    uint32_t queue_head;
    uint32_t queue_count;
    bool occupied;
} dak_ipc_endpoint;

typedef struct dak_ipc_bus {
    dak_ipc_endpoint endpoints[DAK_IPC_MAX_ENDPOINTS];
    uint32_t next_endpoint_id;
    uint32_t next_generation;
    uint64_t next_sequence;
    bool initialized;
} dak_ipc_bus;

dak_ipc_status dak_ipc_bus_init(dak_ipc_bus *bus);

dak_ipc_status dak_ipc_endpoint_create(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    const char *label,
    uint32_t queue_capacity,
    dak_ipc_endpoint_handle *out_handle
);

dak_ipc_status dak_ipc_endpoint_grant_sender(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle,
    uint32_t sender_process
);

dak_ipc_status dak_ipc_endpoint_revoke_sender(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle,
    uint32_t sender_process
);

dak_ipc_status dak_ipc_send(
    dak_ipc_bus *bus,
    uint32_t sender_process,
    dak_ipc_endpoint_handle handle,
    uint64_t timestamp_ns,
    uint32_t message_type,
    const void *payload,
    size_t payload_bytes
);

dak_ipc_status dak_ipc_receive(
    dak_ipc_bus *bus,
    uint32_t receiver_process,
    dak_ipc_endpoint_handle handle,
    dak_ipc_message *out_message
);

dak_ipc_status dak_ipc_endpoint_close(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle
);

uint32_t dak_ipc_endpoint_pending(
    const dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle
);

const char *dak_ipc_status_name(dak_ipc_status status);

#ifdef __cplusplus
}
#endif

#endif
