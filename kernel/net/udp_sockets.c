#include "udp_sockets.h"

static void bytes_zero(void *destination, size_t count) {
    uint8_t *bytes = (uint8_t *)destination;
    size_t index;
    for (index = 0u; index < count; ++index) bytes[index] = 0u;
}

static void bytes_copy(void *destination, const void *source, size_t count) {
    uint8_t *output = (uint8_t *)destination;
    const uint8_t *input = (const uint8_t *)source;
    size_t index;
    for (index = 0u; index < count; ++index) output[index] = input[index];
}
static dak_udp_socket *resolve(dak_udp_table *table, dak_udp_handle handle) {
    dak_udp_socket *socket;
    if (table == NULL || table->sockets == NULL || table->capacity == 0u ||
        table->capacity > DAK_UDP_MAX_SOCKETS || handle.slot >= table->capacity)
        return NULL;
    socket = &table->sockets[handle.slot];
    if (socket->active == 0u || socket->handle.generation != handle.generation) return NULL;
    return socket;
}
dak_udp_status dak_udp_table_init(
    dak_udp_table *table, dak_udp_socket *storage, size_t capacity,
    void *transmit_context, dak_udp_transmit_fn transmit) {
    if (table == NULL || storage == NULL || capacity == 0u ||
        capacity > DAK_UDP_MAX_SOCKETS || transmit == NULL)
        return DAK_UDP_INVALID_ARGUMENT;
    bytes_zero(storage, capacity * sizeof(*storage));
    table->sockets = storage;
    table->capacity = capacity;
    table->next_generation = 1u;
    table->transmit_context = transmit_context;
    table->transmit = transmit;
    table->firewall = NULL;
    return DAK_UDP_OK;
}

dak_udp_status dak_udp_table_attach_firewall(
    dak_udp_table *table, dak_net_firewall *firewall) {
    if (table == NULL || table->sockets == NULL || firewall == NULL ||
        dak_net_firewall_validate(firewall) != DAK_NET_FIREWALL_OK)
        return DAK_UDP_INVALID_ARGUMENT;
    table->firewall = firewall;
    return DAK_UDP_OK;
}
}
dak_udp_status dak_udp_socket_open(dak_udp_table *table, dak_udp_handle *handle) {
    size_t index;
    if (table == NULL || handle == NULL || table->sockets == NULL ||
        table->capacity == 0u || table->capacity > DAK_UDP_MAX_SOCKETS)
        return DAK_UDP_INVALID_ARGUMENT;
    handle->slot = UINT32_MAX; handle->generation = 0u;
    if (table->next_generation == 0u || table->next_generation == UINT32_MAX)
        return DAK_UDP_LIMIT;
    for (index = 0u; index < table->capacity; ++index)
        if (table->sockets[index].active == 0u) break;
    if (index == table->capacity) return DAK_UDP_LIMIT;
    bytes_zero(&table->sockets[index], sizeof(table->sockets[index]));
    table->sockets[index].handle.slot = (uint32_t)index;
    table->sockets[index].handle.generation = table->next_generation++;
    table->sockets[index].active = 1u;
    *handle = table->sockets[index].handle;
    return DAK_UDP_OK;
}
dak_udp_status dak_udp_socket_bind(
    dak_udp_table *table, dak_udp_handle handle,
    uint32_t local_ipv4, uint16_t local_port) {
    dak_udp_socket *socket;
    size_t index;
    if (table == NULL || table->sockets == NULL || local_port == 0u)
        return DAK_UDP_INVALID_ARGUMENT;
    socket = resolve(table, handle);
    if (socket == NULL) return DAK_UDP_STALE_HANDLE;
    if (socket->bound != 0u) return DAK_UDP_ALREADY_BOUND;
    for (index = 0u; index < table->capacity; ++index) {
        const dak_udp_socket *other = &table->sockets[index];
        if (other == socket || other->active == 0u || other->bound == 0u ||
            other->local_port != local_port) continue;
        if (other->local_ipv4 == 0u || local_ipv4 == 0u ||
            other->local_ipv4 == local_ipv4)
            return DAK_UDP_PORT_IN_USE;
    }
    socket->local_ipv4 = local_ipv4;
    socket->local_port = local_port;
    socket->bound = 1u;
    return DAK_UDP_OK;
}
dak_udp_status dak_udp_socket_send(
    dak_udp_table *table, dak_udp_handle handle,
    uint32_t destination_ipv4, uint16_t destination_port,
    const void *payload, size_t payload_bytes) {
    dak_udp_socket *socket;
    if (table == NULL || destination_ipv4 == 0u || destination_port == 0u ||
        payload == NULL || payload_bytes == 0u ||
        payload_bytes > DAK_UDP_MAX_PAYLOAD)
        return DAK_UDP_INVALID_ARGUMENT;
    socket = resolve(table, handle);
    if (socket == NULL) return DAK_UDP_STALE_HANDLE;
    if (socket->bound == 0u) return DAK_UDP_NOT_BOUND;
    if (table->firewall != NULL) {
        dak_net_packet packet = {0};
        packet.source_ipv4 = socket->local_ipv4;
        packet.destination_ipv4 = destination_ipv4;
        packet.source_port = socket->local_port;
        packet.destination_port = destination_port;
        packet.protocol = (uint8_t)DAK_NET_TRANSPORT_UDP;
        if (dak_net_firewall_evaluate(table->firewall,
                DAK_NET_FIREWALL_EGRESS, &packet, NULL) != DAK_NET_FIREWALL_ALLOW)
            return DAK_UDP_FIREWALL_REJECTED;
    }
    if (table->transmit(table->transmit_context, socket->local_ipv4,
        destination_ipv4, socket->local_port, destination_port,
        payload, payload_bytes) != 0) return DAK_UDP_TRANSPORT_FAILURE;
    return DAK_UDP_OK;
}
dak_udp_status dak_udp_deliver(
    dak_udp_table *table, const dak_net_packet *packet) {
    size_t index;
    int matched = 0;
    if (table == NULL || packet == NULL || table->sockets == NULL ||
        packet->protocol != DAK_NET_TRANSPORT_UDP ||
        packet->payload == NULL || packet->payload_bytes > DAK_UDP_MAX_PAYLOAD)
        return DAK_UDP_INVALID_ARGUMENT;
    if (table->firewall != NULL &&
        dak_net_firewall_evaluate(table->firewall,
            DAK_NET_FIREWALL_INGRESS, packet, NULL) != DAK_NET_FIREWALL_ALLOW)
        return DAK_UDP_FIREWALL_REJECTED;
    for (index = 0u; index < table->capacity; ++index) {
        dak_udp_socket *socket = &table->sockets[index];
        uint16_t tail;
        dak_udp_datagram *datagram;
        if (socket->active == 0u || socket->bound == 0u ||
            socket->local_port != packet->destination_port ||
            (socket->local_ipv4 != 0u &&
             socket->local_ipv4 != packet->destination_ipv4)) continue;
        matched = 1;
        if (socket->queue_head >= DAK_UDP_QUEUE_DEPTH ||
            socket->queue_count > DAK_UDP_QUEUE_DEPTH)
            return DAK_UDP_INVALID_ARGUMENT;
        if (socket->queue_count == DAK_UDP_QUEUE_DEPTH) {
            if (socket->dropped_datagrams != UINT64_MAX) ++socket->dropped_datagrams;
            return DAK_UDP_QUEUE_FULL;
        }
        tail = (uint16_t)((socket->queue_head + socket->queue_count) % DAK_UDP_QUEUE_DEPTH);
        datagram = &socket->queue[tail];
        datagram->source_ipv4 = packet->source_ipv4;
        datagram->source_port = packet->source_port;
        datagram->length = (uint16_t)packet->payload_bytes;
        if (packet->payload_bytes != 0u)
            bytes_copy(datagram->bytes, packet->payload, packet->payload_bytes);
        ++socket->queue_count;
    }
    return matched != 0 ? DAK_UDP_OK : DAK_UDP_NOT_BOUND;
}
dak_udp_status dak_udp_socket_receive(
    dak_udp_table *table, dak_udp_handle handle,
    void *buffer, size_t buffer_capacity, dak_udp_received *received) {
    dak_udp_socket *socket;
    dak_udp_datagram *datagram;
    if (table == NULL || buffer == NULL || received == NULL)
        return DAK_UDP_INVALID_ARGUMENT;
    bytes_zero(received, sizeof(*received));
    socket = resolve(table, handle);
    if (socket == NULL) return DAK_UDP_STALE_HANDLE;
    if (socket->bound == 0u) return DAK_UDP_NOT_BOUND;
    if (socket->queue_head >= DAK_UDP_QUEUE_DEPTH ||
        socket->queue_count > DAK_UDP_QUEUE_DEPTH)
        return DAK_UDP_INVALID_ARGUMENT;
    if (socket->queue_count == 0u) return DAK_UDP_EMPTY;
    datagram = &socket->queue[socket->queue_head];
    if (buffer_capacity < datagram->length) return DAK_UDP_BUFFER_TOO_SMALL;
    if (datagram->length != 0u) bytes_copy(buffer, datagram->bytes, datagram->length);
    received->source_ipv4 = datagram->source_ipv4;
    received->source_port = datagram->source_port;
    received->length = datagram->length;
    bytes_zero(datagram, sizeof(*datagram));
    socket->queue_head = (uint16_t)((socket->queue_head + 1u) % DAK_UDP_QUEUE_DEPTH);
    --socket->queue_count;
    return DAK_UDP_OK;
}
dak_udp_status dak_udp_socket_close(dak_udp_table *table, dak_udp_handle handle) {
    dak_udp_socket *socket;
    if (table == NULL || table->sockets == NULL) return DAK_UDP_INVALID_ARGUMENT;
    socket = resolve(table, handle);
    if (socket == NULL) return DAK_UDP_STALE_HANDLE;
    bytes_zero(socket, sizeof(*socket));
    return DAK_UDP_OK;
}
const char *dak_udp_status_name(dak_udp_status status) {
    switch (status) {
        case DAK_UDP_OK: return "ok";
        case DAK_UDP_INVALID_ARGUMENT: return "invalid argument";
        case DAK_UDP_LIMIT: return "limit";
        case DAK_UDP_STALE_HANDLE: return "stale handle";
        case DAK_UDP_ALREADY_BOUND: return "already bound";
        case DAK_UDP_PORT_IN_USE: return "port in use";
        case DAK_UDP_NOT_BOUND: return "not bound";
        case DAK_UDP_QUEUE_FULL: return "queue full";
        case DAK_UDP_EMPTY: return "empty";
        case DAK_UDP_BUFFER_TOO_SMALL: return "buffer too small";
        case DAK_UDP_TRANSPORT_FAILURE: return "transport failure";
        case DAK_UDP_FIREWALL_REJECTED: return "firewall rejected";
        default: return "unknown UDP status";
    }
}
