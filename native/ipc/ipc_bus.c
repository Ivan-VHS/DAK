#include "dak/ipc/ipc_bus.h"

#include <string.h>

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static bool label_valid(const char *label, size_t *out_length)
{
    const size_t length = bounded_length(label, DAK_IPC_LABEL_BYTES);
    if (label == NULL || length == 0u || length >= DAK_IPC_LABEL_BYTES) return false;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char ch = (unsigned char)label[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-')) {
            return false;
        }
    }
    *out_length = length;
    return true;
}

static dak_ipc_endpoint *endpoint_mutable(
    dak_ipc_bus *bus,
    dak_ipc_endpoint_handle handle
)
{
    if (bus == NULL || handle.id == 0u || handle.generation == 0u) return NULL;
    for (size_t i = 0u; i < DAK_IPC_MAX_ENDPOINTS; ++i) {
        dak_ipc_endpoint *endpoint = &bus->endpoints[i];
        if (endpoint->occupied && endpoint->handle.id == handle.id &&
            endpoint->handle.generation == handle.generation) return endpoint;
    }
    return NULL;
}

static const dak_ipc_endpoint *endpoint_find(
    const dak_ipc_bus *bus,
    dak_ipc_endpoint_handle handle
)
{
    if (bus == NULL || handle.id == 0u || handle.generation == 0u) return NULL;
    for (size_t i = 0u; i < DAK_IPC_MAX_ENDPOINTS; ++i) {
        const dak_ipc_endpoint *endpoint = &bus->endpoints[i];
        if (endpoint->occupied && endpoint->handle.id == handle.id &&
            endpoint->handle.generation == handle.generation) return endpoint;
    }
    return NULL;
}

static bool sender_allowed(const dak_ipc_endpoint *endpoint, uint32_t sender)
{
    if (endpoint == NULL || sender == 0u) return false;
    if (sender == endpoint->owner_process) return true;
    for (uint32_t i = 0u; i < endpoint->allowed_sender_count; ++i) {
        if (endpoint->allowed_senders[i] == sender) return true;
    }
    return false;
}

dak_ipc_status dak_ipc_bus_init(dak_ipc_bus *bus)
{
    if (bus == NULL) return DAK_IPC_INVALID_ARGUMENT;
    memset(bus, 0, sizeof(*bus));
    bus->next_endpoint_id = 1u;
    bus->next_generation = 1u;
    bus->next_sequence = 1u;
    bus->initialized = true;
    return DAK_IPC_OK;
}

dak_ipc_status dak_ipc_endpoint_create(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    const char *label,
    uint32_t queue_capacity,
    dak_ipc_endpoint_handle *out_handle
)
{
    dak_ipc_endpoint *slot = NULL;
    size_t label_length;
    if (bus == NULL || !bus->initialized || owner_process == 0u ||
        out_handle == NULL || queue_capacity == 0u ||
        queue_capacity > DAK_IPC_MAX_MESSAGES_PER_ENDPOINT ||
        !label_valid(label, &label_length)) return DAK_IPC_INVALID_ARGUMENT;

    for (size_t i = 0u; i < DAK_IPC_MAX_ENDPOINTS; ++i) {
        dak_ipc_endpoint *candidate = &bus->endpoints[i];
        if (!candidate->occupied) {
            if (slot == NULL) slot = candidate;
        } else if (candidate->owner_process == owner_process &&
                   strcmp(candidate->label, label) == 0) {
            return DAK_IPC_ALREADY_EXISTS;
        }
    }
    if (slot == NULL) return DAK_IPC_CAPACITY;
    if (bus->next_endpoint_id == 0u || bus->next_endpoint_id == UINT32_MAX ||
        bus->next_generation == 0u || bus->next_generation == UINT32_MAX) {
        return DAK_IPC_OVERFLOW;
    }

    memset(slot, 0, sizeof(*slot));
    slot->handle.id = bus->next_endpoint_id++;
    slot->handle.generation = bus->next_generation++;
    slot->owner_process = owner_process;
    memcpy(slot->label, label, label_length + 1u);
    slot->queue_capacity = queue_capacity;
    slot->occupied = true;
    *out_handle = slot->handle;
    return DAK_IPC_OK;
}

dak_ipc_status dak_ipc_endpoint_grant_sender(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle,
    uint32_t sender_process
)
{
    dak_ipc_endpoint *endpoint;
    if (bus == NULL || !bus->initialized || owner_process == 0u ||
        sender_process == 0u) return DAK_IPC_INVALID_ARGUMENT;
    endpoint = endpoint_mutable(bus, handle);
    if (endpoint == NULL) return DAK_IPC_STALE_HANDLE;
    if (endpoint->owner_process != owner_process) return DAK_IPC_PERMISSION_DENIED;
    if (sender_process == owner_process) return DAK_IPC_OK;
    for (uint32_t i = 0u; i < endpoint->allowed_sender_count; ++i) {
        if (endpoint->allowed_senders[i] == sender_process) return DAK_IPC_OK;
    }
    if (endpoint->allowed_sender_count >= DAK_IPC_MAX_SENDERS) {
        return DAK_IPC_CAPACITY;
    }
    endpoint->allowed_senders[endpoint->allowed_sender_count++] = sender_process;
    return DAK_IPC_OK;
}

dak_ipc_status dak_ipc_endpoint_revoke_sender(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle,
    uint32_t sender_process
)
{
    dak_ipc_endpoint *endpoint;
    if (bus == NULL || !bus->initialized || owner_process == 0u ||
        sender_process == 0u) return DAK_IPC_INVALID_ARGUMENT;
    endpoint = endpoint_mutable(bus, handle);
    if (endpoint == NULL) return DAK_IPC_STALE_HANDLE;
    if (endpoint->owner_process != owner_process) return DAK_IPC_PERMISSION_DENIED;
    for (uint32_t i = 0u; i < endpoint->allowed_sender_count; ++i) {
        if (endpoint->allowed_senders[i] == sender_process) {
            const uint32_t remaining = endpoint->allowed_sender_count - i - 1u;
            if (remaining != 0u) {
                memmove(&endpoint->allowed_senders[i],
                        &endpoint->allowed_senders[i + 1u],
                        (size_t)remaining * sizeof(endpoint->allowed_senders[0]));
            }
            --endpoint->allowed_sender_count;
            endpoint->allowed_senders[endpoint->allowed_sender_count] = 0u;
            return DAK_IPC_OK;
        }
    }
    return DAK_IPC_NOT_FOUND;
}

dak_ipc_status dak_ipc_send(
    dak_ipc_bus *bus,
    uint32_t sender_process,
    dak_ipc_endpoint_handle handle,
    uint64_t timestamp_ns,
    uint32_t message_type,
    const void *payload,
    size_t payload_bytes
)
{
    dak_ipc_endpoint *endpoint;
    uint32_t index;
    dak_ipc_queued_message *queued;
    if (bus == NULL || !bus->initialized || sender_process == 0u ||
        timestamp_ns == 0u || message_type == 0u ||
        payload_bytes > DAK_IPC_PAYLOAD_BYTES ||
        (payload_bytes != 0u && payload == NULL)) return DAK_IPC_INVALID_ARGUMENT;
    endpoint = endpoint_mutable(bus, handle);
    if (endpoint == NULL) return DAK_IPC_STALE_HANDLE;
    if (!sender_allowed(endpoint, sender_process)) return DAK_IPC_PERMISSION_DENIED;
    if (endpoint->queue_count >= endpoint->queue_capacity) return DAK_IPC_QUEUE_FULL;
    if (bus->next_sequence == 0u || bus->next_sequence == UINT64_MAX) {
        return DAK_IPC_OVERFLOW;
    }
    index = (endpoint->queue_head + endpoint->queue_count) %
        DAK_IPC_MAX_MESSAGES_PER_ENDPOINT;
    queued = &endpoint->queue[index];
    memset(queued, 0, sizeof(*queued));
    queued->message.sequence = bus->next_sequence++;
    queued->message.timestamp_ns = timestamp_ns;
    queued->message.sender_process = sender_process;
    queued->message.message_type = message_type;
    queued->message.payload_bytes = (uint32_t)payload_bytes;
    if (payload_bytes != 0u) memcpy(queued->message.payload, payload, payload_bytes);
    queued->occupied = true;
    ++endpoint->queue_count;
    return DAK_IPC_OK;
}

dak_ipc_status dak_ipc_receive(
    dak_ipc_bus *bus,
    uint32_t receiver_process,
    dak_ipc_endpoint_handle handle,
    dak_ipc_message *out_message
)
{
    dak_ipc_endpoint *endpoint;
    dak_ipc_queued_message *queued;
    if (bus == NULL || !bus->initialized || receiver_process == 0u ||
        out_message == NULL) return DAK_IPC_INVALID_ARGUMENT;
    endpoint = endpoint_mutable(bus, handle);
    if (endpoint == NULL) return DAK_IPC_STALE_HANDLE;
    if (endpoint->owner_process != receiver_process) return DAK_IPC_PERMISSION_DENIED;
    if (endpoint->queue_count == 0u) return DAK_IPC_QUEUE_EMPTY;
    queued = &endpoint->queue[endpoint->queue_head];
    if (!queued->occupied) return DAK_IPC_STALE_HANDLE;
    *out_message = queued->message;
    memset(queued, 0, sizeof(*queued));
    endpoint->queue_head = (endpoint->queue_head + 1u) %
        DAK_IPC_MAX_MESSAGES_PER_ENDPOINT;
    --endpoint->queue_count;
    return DAK_IPC_OK;
}

dak_ipc_status dak_ipc_endpoint_close(
    dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle
)
{
    dak_ipc_endpoint *endpoint;
    if (bus == NULL || !bus->initialized || owner_process == 0u) {
        return DAK_IPC_INVALID_ARGUMENT;
    }
    endpoint = endpoint_mutable(bus, handle);
    if (endpoint == NULL) return DAK_IPC_STALE_HANDLE;
    if (endpoint->owner_process != owner_process) return DAK_IPC_PERMISSION_DENIED;
    memset(endpoint, 0, sizeof(*endpoint));
    return DAK_IPC_OK;
}

uint32_t dak_ipc_endpoint_pending(
    const dak_ipc_bus *bus,
    uint32_t owner_process,
    dak_ipc_endpoint_handle handle
)
{
    const dak_ipc_endpoint *endpoint;
    if (bus == NULL || !bus->initialized || owner_process == 0u) return 0u;
    endpoint = endpoint_find(bus, handle);
    if (endpoint == NULL || endpoint->owner_process != owner_process) return 0u;
    return endpoint->queue_count;
}

const char *dak_ipc_status_name(dak_ipc_status status)
{
    switch (status) {
        case DAK_IPC_OK: return "ok";
        case DAK_IPC_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_IPC_PERMISSION_DENIED: return "permission-denied";
        case DAK_IPC_CAPACITY: return "capacity";
        case DAK_IPC_NOT_FOUND: return "not-found";
        case DAK_IPC_ALREADY_EXISTS: return "already-exists";
        case DAK_IPC_QUEUE_FULL: return "queue-full";
        case DAK_IPC_QUEUE_EMPTY: return "queue-empty";
        case DAK_IPC_STALE_HANDLE: return "stale-handle";
        case DAK_IPC_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
