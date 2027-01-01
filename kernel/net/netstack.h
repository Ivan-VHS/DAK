#ifndef DAK_NETSTACK_H
#define DAK_NETSTACK_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_NET_MAX_ROUTES 64u
#define DAK_NET_ETHERNET_HEADER_BYTES 14u
#define DAK_NET_IPV4_HEADER_BYTES 20u
typedef enum dak_net_status {
    DAK_NET_OK = 0, DAK_NET_INVALID_ARGUMENT, DAK_NET_TOO_SHORT,
    DAK_NET_BAD_ETHERNET, DAK_NET_UNSUPPORTED_PROTOCOL,
    DAK_NET_BAD_IPV4, DAK_NET_FRAGMENTED, DAK_NET_BAD_TRANSPORT,
    DAK_NET_BAD_CHECKSUM, DAK_NET_ROUTE_FULL, DAK_NET_ROUTE_DUPLICATE,
    DAK_NET_ROUTE_NOT_FOUND,
    DAK_NET_BAD_IPV6,
    DAK_NET_EXTENSION_LIMIT
} dak_net_status;
typedef enum dak_net_transport {
    DAK_NET_TRANSPORT_ICMP = 1, DAK_NET_TRANSPORT_TCP = 6,
    DAK_NET_TRANSPORT_UDP = 17, DAK_NET_TRANSPORT_ICMPV6 = 58, DAK_NET_TRANSPORT_ARP = 0
} dak_net_transport;
typedef struct dak_net_packet {
    const uint8_t *frame;
    const uint8_t *ip_header;
    const uint8_t *transport_header;
    const uint8_t *payload;
    size_t frame_bytes;
    size_t ip_header_bytes;
    size_t transport_header_bytes;
    size_t payload_bytes;
    uint32_t source_ipv4;
    uint32_t destination_ipv4;
    uint16_t source_port;
    uint16_t destination_port;
    uint16_t ether_type;
    uint16_t vlan_id;
    uint8_t protocol;
    uint8_t tcp_flags;
    uint8_t ttl;
    uint8_t vlan_present;
    uint8_t address_family;
    uint8_t source_ipv6[16];
    uint8_t destination_ipv6[16];
} dak_net_packet;
typedef struct dak_net_error {
    dak_net_status status;
    size_t offset;
    char message[128];
} dak_net_error;
/* Network-order byte representation is retained in the IPv4 integer fields. */
dak_net_status dak_net_parse_ethernet_ipv4(
    const void *frame, size_t frame_bytes,
    dak_net_packet *packet, dak_net_error *error);
dak_net_status dak_net_parse_ethernet_ipv6(
    const void *frame, size_t frame_bytes,
    dak_net_packet *packet, dak_net_error *error);
dak_net_status dak_net_parse_ethernet(
    const void *frame, size_t frame_bytes,
    dak_net_packet *packet, dak_net_error *error);
uint16_t dak_net_checksum(const void *bytes, size_t byte_count);
uint16_t dak_net_ipv4_transport_checksum(
    uint32_t source_ipv4, uint32_t destination_ipv4,
    uint8_t protocol, const void *segment, size_t segment_bytes);
uint16_t dak_net_ipv6_transport_checksum(
    const uint8_t source_ipv6[16], const uint8_t destination_ipv6[16],
    uint8_t protocol, const void *segment, size_t segment_bytes);
typedef struct dak_net_route {
    uint32_t network;
    uint32_t mask;
    uint32_t next_hop;
    uint32_t metric;
    uint32_t interface_id;
    uint8_t prefix_length;
    uint8_t reserved[3];
} dak_net_route;
typedef struct dak_net_route_table {
    dak_net_route *routes;
    size_t count;
    size_t capacity;
} dak_net_route_table;
dak_net_status dak_net_route_table_init(
    dak_net_route_table *table, dak_net_route *storage, size_t capacity);
dak_net_status dak_net_route_add(
    dak_net_route_table *table, const dak_net_route *route);
const dak_net_route *dak_net_route_lookup(
    const dak_net_route_table *table, uint32_t destination_ipv4);
const char *dak_net_status_name(dak_net_status status);
#ifdef __cplusplus
}
#endif
#endif
