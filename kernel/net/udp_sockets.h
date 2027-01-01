#ifndef DAK_UDP_SOCKETS_H
#define DAK_UDP_SOCKETS_H
#include <stddef.h>
#include <stdint.h>
#include "netstack.h"
#include "firewall.h"
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_UDP_MAX_SOCKETS 32u
#define DAK_UDP_QUEUE_DEPTH 4u
#define DAK_UDP_MAX_PAYLOAD 512u
typedef enum dak_udp_status {
    DAK_UDP_OK = 0, DAK_UDP_INVALID_ARGUMENT,
    DAK_UDP_LIMIT, DAK_UDP_STALE_HANDLE,
    DAK_UDP_ALREADY_BOUND, DAK_UDP_PORT_IN_USE,
    DAK_UDP_NOT_BOUND, DAK_UDP_QUEUE_FULL,
    DAK_UDP_EMPTY, DAK_UDP_BUFFER_TOO_SMALL,
    DAK_UDP_TRANSPORT_FAILURE, DAK_UDP_FIREWALL_REJECTED
} dak_udp_status;
typedef struct dak_udp_handle { uint32_t slot, generation; } dak_udp_handle;
typedef struct dak_udp_datagram {
    uint32_t source_ipv4;
    uint16_t source_port;
    uint16_t length;
    uint8_t bytes[DAK_UDP_MAX_PAYLOAD];
} dak_udp_datagram;
typedef struct dak_udp_socket {
    dak_udp_handle handle;
    uint32_t local_ipv4;
    uint16_t local_port;
    uint16_t queue_head, queue_count;
    uint64_t dropped_datagrams;
    uint8_t active, bound;
    uint8_t reserved[6];
    dak_udp_datagram queue[DAK_UDP_QUEUE_DEPTH];
} dak_udp_socket;
typedef int (*dak_udp_transmit_fn)(
    void *context, uint32_t source_ipv4, uint32_t destination_ipv4,
    uint16_t source_port, uint16_t destination_port,
    const void *payload, size_t payload_bytes);
typedef struct dak_udp_table {
    dak_udp_socket *sockets;
    size_t capacity;
    uint32_t next_generation;
    void *transmit_context;
    dak_udp_transmit_fn transmit;
    dak_net_firewall *firewall;
} dak_udp_table;
typedef struct dak_udp_received {
    uint32_t source_ipv4;
    uint16_t source_port;
    uint16_t length;
} dak_udp_received;
dak_udp_status dak_udp_table_init(
    dak_udp_table *table, dak_udp_socket *storage, size_t capacity,
    void *transmit_context, dak_udp_transmit_fn transmit);
/* Kernel-only attachment; the control plane must authorize policy changes. */
dak_udp_status dak_udp_table_attach_firewall(
    dak_udp_table *table, dak_net_firewall *firewall);
dak_udp_status dak_udp_socket_open(dak_udp_table *table, dak_udp_handle *handle);
dak_udp_status dak_udp_socket_bind(
    dak_udp_table *table, dak_udp_handle handle,
    uint32_t local_ipv4, uint16_t local_port);
dak_udp_status dak_udp_socket_send(
    dak_udp_table *table, dak_udp_handle handle,
    uint32_t destination_ipv4, uint16_t destination_port,
    const void *payload, size_t payload_bytes);
dak_udp_status dak_udp_deliver(
    dak_udp_table *table, const dak_net_packet *packet);
dak_udp_status dak_udp_socket_receive(
    dak_udp_table *table, dak_udp_handle handle,
    void *buffer, size_t buffer_capacity, dak_udp_received *received);
dak_udp_status dak_udp_socket_close(
    dak_udp_table *table, dak_udp_handle handle);
const char *dak_udp_status_name(dak_udp_status status);
#ifdef __cplusplus
}
#endif
#endif
