#include "netstack.h"

static void zero_bytes(void *destination, size_t byte_count) {
    uint8_t *output = (uint8_t *)destination;
    size_t index;
    for (index = 0u; index < byte_count; ++index) output[index] = 0u;
}

static void copy_message(char *destination, size_t capacity, const char *source) {
    size_t index = 0u;
    if (destination == NULL || capacity == 0u) return;
    if (source != NULL) {
        while (index + 1u < capacity && source[index] != '\0') {
            destination[index] = source[index];
            ++index;
        }
    }
    destination[index] = '\0';
}
#define ETHERTYPE_IPV4 0x0800u
#define ETHERTYPE_VLAN 0x8100u
#define ETHERTYPE_QINQ 0x88a8u
#define IP_FLAG_MF 0x2000u
#define IP_FRAGMENT_OFFSET 0x1fffu
#define TCP_MIN_HEADER 20u
#define UDP_HEADER 8u
static uint16_t read_be16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8u) | (uint16_t)p[1]);
}
static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24u) | ((uint32_t)p[1] << 16u) |
           ((uint32_t)p[2] << 8u) | (uint32_t)p[3];
}
static int range_ok(size_t total, size_t offset, size_t length) {
    return offset <= total && length <= total - offset;
}
static dak_net_status fail(dak_net_error *error, dak_net_status status,
                           size_t offset, const char *message) {
    if (error != NULL) {
        error->status = status;
        error->offset = offset;
        copy_message(error->message, sizeof error->message, message);
    }
    return status;
}
uint16_t dak_net_checksum(const void *bytes, size_t byte_count) {
    const uint8_t *p = (const uint8_t *)bytes;
    uint32_t sum = 0u;
    size_t index = 0u;
    if (bytes == NULL && byte_count != 0u) return 0u;
    while (index + 1u < byte_count) {
        sum += ((uint32_t)p[index] << 8u) | (uint32_t)p[index + 1u];
        index += 2u;
        sum = (sum & 0xffffu) + (sum >> 16u);
    }
    if (index < byte_count) sum += (uint32_t)p[index] << 8u;
    while ((sum >> 16u) != 0u) sum = (sum & 0xffffu) + (sum >> 16u);
    return (uint16_t)~sum;
}
uint16_t dak_net_ipv4_transport_checksum(
    uint32_t source_ipv4, uint32_t destination_ipv4,
    uint8_t protocol, const void *segment, size_t segment_bytes) {
    const uint8_t *p = (const uint8_t *)segment;
    uint32_t sum = 0u;
    size_t index = 0u;
    if ((segment == NULL && segment_bytes != 0u) || segment_bytes > 65535u)
        return 0u;
    sum += (source_ipv4 >> 16u) & 0xffffu;
    sum += source_ipv4 & 0xffffu;
    sum += (destination_ipv4 >> 16u) & 0xffffu;
    sum += destination_ipv4 & 0xffffu;
    sum += protocol;
    sum += (uint32_t)segment_bytes;
    while (index + 1u < segment_bytes) {
        sum += ((uint32_t)p[index] << 8u) | (uint32_t)p[index + 1u];
        index += 2u;
        sum = (sum & 0xffffu) + (sum >> 16u);
    }
    if (index < segment_bytes) sum += (uint32_t)p[index] << 8u;
    while ((sum >> 16u) != 0u) sum = (sum & 0xffffu) + (sum >> 16u);
    return (uint16_t)~sum;
}
dak_net_status dak_net_parse_ethernet_ipv4(
    const void *frame, size_t frame_bytes,
    dak_net_packet *packet, dak_net_error *error) {
    const uint8_t *p = (const uint8_t *)frame;
    size_t ip_offset = DAK_NET_ETHERNET_HEADER_BYTES;
    uint16_t ether_type;
    uint16_t vlan_id = 0u;
    uint8_t vlan_present = 0u;
    const uint8_t *ip;
    uint8_t version, ihl;
    uint16_t total_length, fragment;
    uint8_t protocol;
    size_t l4_offset, l4_bytes;
    const uint8_t *l4;
    if (error != NULL) zero_bytes(error, sizeof(*error));
    if (packet != NULL) zero_bytes(packet, sizeof(*packet));
    if (frame == NULL || packet == NULL)
        return fail(error, DAK_NET_INVALID_ARGUMENT, 0u, "frame and packet are required");
    if (!range_ok(frame_bytes, 0u, DAK_NET_ETHERNET_HEADER_BYTES))
        return fail(error, DAK_NET_TOO_SHORT, frame_bytes, "Ethernet header is truncated");
    ether_type = read_be16(p + 12u);
    if (ether_type == ETHERTYPE_VLAN || ether_type == ETHERTYPE_QINQ) {
        if (!range_ok(frame_bytes, ip_offset, 4u))
            return fail(error, DAK_NET_TOO_SHORT, ip_offset, "VLAN header is truncated");
        vlan_present = 1u;
        vlan_id = (uint16_t)(read_be16(p + ip_offset) & 0x0fffu);
        ether_type = read_be16(p + ip_offset + 2u);
        ip_offset += 4u;
        if (ether_type == ETHERTYPE_VLAN || ether_type == ETHERTYPE_QINQ)
            return fail(error, DAK_NET_UNSUPPORTED_PROTOCOL, ip_offset,
                        "nested VLAN tags are not supported in this profile");
    }
    if (ether_type != ETHERTYPE_IPV4)
        return fail(error, DAK_NET_UNSUPPORTED_PROTOCOL, 12u,
                    "only Ethernet IPv4 frames are accepted");
    if (!range_ok(frame_bytes, ip_offset, DAK_NET_IPV4_HEADER_BYTES))
        return fail(error, DAK_NET_TOO_SHORT, ip_offset, "IPv4 header is truncated");
    ip = p + ip_offset;
    version = (uint8_t)(ip[0] >> 4u);
    ihl = (uint8_t)((ip[0] & 0x0fu) * 4u);
    if (version != 4u || ihl < DAK_NET_IPV4_HEADER_BYTES ||
        !range_ok(frame_bytes, ip_offset, ihl))
        return fail(error, DAK_NET_BAD_IPV4, ip_offset,
                    "IPv4 version or header length is invalid");
    total_length = read_be16(ip + 2u);
    if (total_length < ihl || !range_ok(frame_bytes, ip_offset, total_length))
        return fail(error, DAK_NET_BAD_IPV4, ip_offset + 2u,
                    "IPv4 total length exceeds the received frame");
    if (dak_net_checksum(ip, ihl) != 0u)
        return fail(error, DAK_NET_BAD_CHECKSUM, ip_offset + 10u,
                    "IPv4 header checksum does not verify");
    fragment = read_be16(ip + 6u);
    if ((fragment & 0x8000u) != 0u)
        return fail(error, DAK_NET_BAD_IPV4, ip_offset + 6u,
                    "IPv4 reserved fragment flag must be zero");
    if ((fragment & (IP_FLAG_MF | IP_FRAGMENT_OFFSET)) != 0u)
        return fail(error, DAK_NET_FRAGMENTED, ip_offset + 6u,
                    "fragment reassembly is not enabled");
    protocol = ip[9u];
    l4_offset = ip_offset + ihl;
    l4_bytes = (size_t)total_length - ihl;
    l4 = p + l4_offset;
    packet->frame = p;
    packet->ip_header = ip;
    packet->frame_bytes = frame_bytes;
    packet->ip_header_bytes = ihl;
    packet->source_ipv4 = read_be32(ip + 12u);
    packet->destination_ipv4 = read_be32(ip + 16u);
    packet->ether_type = ether_type;
    packet->vlan_id = vlan_id;
    packet->vlan_present = vlan_present;
    packet->protocol = protocol;
    packet->address_family = 4u;
    packet->ttl = ip[8u];
    packet->transport_header = l4;
    if (protocol == DAK_NET_TRANSPORT_UDP) {
        uint16_t udp_length, udp_checksum;
        if (l4_bytes < UDP_HEADER)
            return fail(error, DAK_NET_BAD_TRANSPORT, l4_offset, "UDP header is truncated");
        udp_length = read_be16(l4 + 4u);
        udp_checksum = read_be16(l4 + 6u);
        if (udp_length < UDP_HEADER || udp_length != l4_bytes)
            return fail(error, DAK_NET_BAD_TRANSPORT, l4_offset + 4u,
                        "UDP length exceeds the IPv4 payload");
        if (udp_checksum != 0u &&
            dak_net_ipv4_transport_checksum(packet->source_ipv4,
                packet->destination_ipv4, protocol, l4, udp_length) != 0u)
            return fail(error, DAK_NET_BAD_CHECKSUM, l4_offset + 6u,
                        "UDP checksum does not verify");
        packet->source_port = read_be16(l4);
        packet->destination_port = read_be16(l4 + 2u);
        packet->transport_header_bytes = UDP_HEADER;
        packet->payload = l4 + UDP_HEADER;
        packet->payload_bytes = (size_t)udp_length - UDP_HEADER;
    } else if (protocol == DAK_NET_TRANSPORT_TCP) {
        size_t header_bytes;
        if (l4_bytes < TCP_MIN_HEADER)
            return fail(error, DAK_NET_BAD_TRANSPORT, l4_offset, "TCP header is truncated");
        header_bytes = (size_t)(l4[12u] >> 4u) * 4u;
        if (header_bytes < TCP_MIN_HEADER || header_bytes > l4_bytes)
            return fail(error, DAK_NET_BAD_TRANSPORT, l4_offset + 12u,
                        "TCP data offset is invalid");
        if (dak_net_ipv4_transport_checksum(packet->source_ipv4,
                packet->destination_ipv4, protocol, l4, l4_bytes) != 0u)
            return fail(error, DAK_NET_BAD_CHECKSUM, l4_offset + 16u,
                        "TCP checksum does not verify");
        packet->source_port = read_be16(l4);
        packet->destination_port = read_be16(l4 + 2u);
        packet->tcp_flags = l4[13u];
        packet->transport_header_bytes = header_bytes;
        packet->payload = l4 + header_bytes;
        packet->payload_bytes = l4_bytes - header_bytes;
    } else if (protocol == DAK_NET_TRANSPORT_ICMP) {
        if (l4_bytes < 8u || dak_net_checksum(l4, l4_bytes) != 0u)
            return fail(error, DAK_NET_BAD_CHECKSUM, l4_offset,
                        "ICMP header or checksum is invalid");
        packet->transport_header_bytes = 8u;
        packet->payload = l4 + 8u;
        packet->payload_bytes = l4_bytes - 8u;
    } else {
        return fail(error, DAK_NET_UNSUPPORTED_PROTOCOL, ip_offset + 9u,
                    "unsupported IPv4 transport protocol");
    }
    return DAK_NET_OK;
}
static uint32_t prefix_mask(uint8_t prefix) {
    if (prefix == 0u) return 0u;
    if (prefix == 32u) return UINT32_MAX;
    return UINT32_MAX << (32u - prefix);
}
dak_net_status dak_net_route_table_init(
    dak_net_route_table *table, dak_net_route *storage, size_t capacity) {
    if (table == NULL || storage == NULL || capacity == 0u ||
        capacity > DAK_NET_MAX_ROUTES) return DAK_NET_INVALID_ARGUMENT;
    table->routes = storage;
    table->count = 0u;
    table->capacity = capacity;
    return DAK_NET_OK;
}
dak_net_status dak_net_route_add(
    dak_net_route_table *table, const dak_net_route *route) {
    size_t index;
    uint32_t expected_mask;
    if (table == NULL || route == NULL || table->routes == NULL ||
        table->capacity == 0u || table->capacity > DAK_NET_MAX_ROUTES ||
        table->count > table->capacity) return DAK_NET_INVALID_ARGUMENT;
    if (route->prefix_length > 32u || route->interface_id == 0u)
        return DAK_NET_INVALID_ARGUMENT;
    expected_mask = prefix_mask(route->prefix_length);
    if (route->mask != expected_mask || (route->network & route->mask) != route->network)
        return DAK_NET_INVALID_ARGUMENT;
    for (index = 0u; index < table->count; ++index) {
        const dak_net_route *old = &table->routes[index];
        if (old->network == route->network && old->prefix_length == route->prefix_length &&
            old->interface_id == route->interface_id)
            return DAK_NET_ROUTE_DUPLICATE;
    }
    if (table->count == table->capacity) return DAK_NET_ROUTE_FULL;
    table->routes[table->count++] = *route;
    return DAK_NET_OK;
}
const dak_net_route *dak_net_route_lookup(
    const dak_net_route_table *table, uint32_t destination_ipv4) {
    const dak_net_route *best = NULL;
    size_t index;
    if (table == NULL || table->routes == NULL || table->count > table->capacity ||
        table->capacity > DAK_NET_MAX_ROUTES) return NULL;
    for (index = 0u; index < table->count; ++index) {
        const dak_net_route *route = &table->routes[index];
        if (route->prefix_length > 32u ||
            route->mask != prefix_mask(route->prefix_length) ||
            (route->network & route->mask) != route->network)
            return NULL;
        if ((destination_ipv4 & route->mask) == route->network &&
            (best == NULL || route->prefix_length > best->prefix_length ||
             (route->prefix_length == best->prefix_length && route->metric < best->metric)))
            best = route;
    }
    return best;
}
const char *dak_net_status_name(dak_net_status status) {
    switch (status) {
        case DAK_NET_OK: return "ok";
        case DAK_NET_INVALID_ARGUMENT: return "invalid argument";
        case DAK_NET_TOO_SHORT: return "too short";
        case DAK_NET_BAD_ETHERNET: return "bad Ethernet";
        case DAK_NET_UNSUPPORTED_PROTOCOL: return "unsupported protocol";
        case DAK_NET_BAD_IPV4: return "bad IPv4";
        case DAK_NET_FRAGMENTED: return "fragmented packet";
        case DAK_NET_BAD_TRANSPORT: return "bad transport";
        case DAK_NET_BAD_CHECKSUM: return "bad checksum";
        case DAK_NET_ROUTE_FULL: return "route table full";
        case DAK_NET_ROUTE_DUPLICATE: return "duplicate route";
        case DAK_NET_ROUTE_NOT_FOUND: return "route not found";
        case DAK_NET_BAD_IPV6: return "bad IPv6";
        case DAK_NET_EXTENSION_LIMIT: return "IPv6 extension limit";
        default: return "unknown network status";
    }
}
