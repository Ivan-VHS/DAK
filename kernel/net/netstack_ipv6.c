#include "netstack.h"

#define DAK_ETHERTYPE_IPV4 0x0800u
#define DAK_ETHERTYPE_IPV6 0x86ddu
#define DAK_ETHERTYPE_VLAN 0x8100u
#define DAK_ETHERTYPE_QINQ 0x88a8u
#define DAK_IPV6_BASE_HEADER_BYTES 40u
#define DAK_IPV6_MAX_EXTENSION_HEADERS 8u
#define DAK_IPV6_MAX_EXTENSION_BYTES 256u
#define DAK_IPV6_HEADER_HOP_BY_HOP 0u
#define DAK_IPV6_HEADER_ROUTING 43u
#define DAK_IPV6_HEADER_FRAGMENT 44u
#define DAK_IPV6_HEADER_ESP 50u
#define DAK_IPV6_HEADER_AH 51u
#define DAK_IPV6_HEADER_DESTINATION 60u

static uint16_t read_be16_v6(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8u) | bytes[1]);
}

static void zero_packet_v6(dak_net_packet *packet)
{
    uint8_t *bytes = (uint8_t *)packet;
    for (size_t index = 0u; index < sizeof(*packet); ++index) bytes[index] = 0u;
}

static void copy_error_v6(dak_net_error *error, dak_net_status status,
                          size_t offset, const char *message)
{
    if (error == NULL) return;
    error->status = status;
    error->offset = offset;
    size_t index = 0u;
    while (index + 1u < sizeof(error->message) && message[index] != '\0') {
        error->message[index] = message[index];
        ++index;
    }
    error->message[index] = '\0';
}

static int fits_v6(size_t total, size_t offset, size_t length)
{
    return offset <= total && length <= total - offset;
}

uint16_t dak_net_ipv6_transport_checksum(
    const uint8_t source_ipv6[16],
    const uint8_t destination_ipv6[16],
    uint8_t protocol,
    const void *segment,
    size_t segment_bytes)
{
    const uint8_t *bytes = (const uint8_t *)segment;
    uint64_t sum = 0u;
    if (source_ipv6 == NULL || destination_ipv6 == NULL ||
        (segment == NULL && segment_bytes != 0u) ||
        segment_bytes > UINT32_MAX) return 0u;

    for (size_t index = 0u; index < 16u; index += 2u) {
        sum += ((uint32_t)source_ipv6[index] << 8u) | source_ipv6[index + 1u];
        sum += ((uint32_t)destination_ipv6[index] << 8u) |
               destination_ipv6[index + 1u];
    }
    sum += (uint32_t)(segment_bytes >> 16u);
    sum += (uint32_t)(segment_bytes & 0xffffu);
    sum += protocol;

    for (size_t index = 0u; index + 1u < segment_bytes; index += 2u) {
        sum += ((uint32_t)bytes[index] << 8u) | bytes[index + 1u];
        sum = (sum & UINT64_C(0xffffffff)) + (sum >> 32u);
    }
    if ((segment_bytes & 1u) != 0u)
        sum += (uint32_t)bytes[segment_bytes - 1u] << 8u;
    while ((sum >> 16u) != 0u) sum = (sum & UINT64_C(0xffff)) + (sum >> 16u);
    return (uint16_t)~sum;
}

dak_net_status dak_net_parse_ethernet_ipv6(
    const void *frame,
    size_t frame_bytes,
    dak_net_packet *packet,
    dak_net_error *error)
{
    const uint8_t *bytes = (const uint8_t *)frame;
    size_t ip_offset = DAK_NET_ETHERNET_HEADER_BYTES;
    uint16_t ether_type;
    uint8_t vlan_present = 0u;
    uint16_t vlan_id = 0u;
    const uint8_t *ip;
    size_t payload_length;
    size_t transport_offset;
    size_t extension_bytes = 0u;
    uint32_t extension_count = 0u;
    uint8_t next_header;

    if (error != NULL) {
        error->status = DAK_NET_OK;
        error->offset = 0u;
        error->message[0] = '\0';
    }
    if (packet != NULL) zero_packet_v6(packet);
    if (frame == NULL || packet == NULL) {
        copy_error_v6(error, DAK_NET_INVALID_ARGUMENT, 0u,
                      "frame and packet are required");
        return DAK_NET_INVALID_ARGUMENT;
    }
    if (!fits_v6(frame_bytes, 0u, DAK_NET_ETHERNET_HEADER_BYTES)) {
        copy_error_v6(error, DAK_NET_TOO_SHORT, frame_bytes,
                      "Ethernet header is truncated");
        return DAK_NET_TOO_SHORT;
    }

    ether_type = read_be16_v6(bytes + 12u);
    if (ether_type == DAK_ETHERTYPE_VLAN || ether_type == DAK_ETHERTYPE_QINQ) {
        if (!fits_v6(frame_bytes, ip_offset, 4u)) {
            copy_error_v6(error, DAK_NET_TOO_SHORT, ip_offset,
                          "VLAN header is truncated");
            return DAK_NET_TOO_SHORT;
        }
        vlan_present = 1u;
        vlan_id = (uint16_t)(read_be16_v6(bytes + ip_offset) & 0x0fffu);
        ether_type = read_be16_v6(bytes + ip_offset + 2u);
        ip_offset += 4u;
        if (ether_type == DAK_ETHERTYPE_VLAN || ether_type == DAK_ETHERTYPE_QINQ) {
            copy_error_v6(error, DAK_NET_UNSUPPORTED_PROTOCOL, ip_offset,
                          "nested VLAN tags are not supported");
            return DAK_NET_UNSUPPORTED_PROTOCOL;
        }
    }
    if (ether_type != DAK_ETHERTYPE_IPV6) {
        copy_error_v6(error, DAK_NET_UNSUPPORTED_PROTOCOL, 12u,
                      "frame is not IPv6");
        return DAK_NET_UNSUPPORTED_PROTOCOL;
    }
    if (!fits_v6(frame_bytes, ip_offset, DAK_IPV6_BASE_HEADER_BYTES)) {
        copy_error_v6(error, DAK_NET_TOO_SHORT, ip_offset,
                      "IPv6 base header is truncated");
        return DAK_NET_TOO_SHORT;
    }

    ip = bytes + ip_offset;
    if ((ip[0] >> 4u) != 6u) {
        copy_error_v6(error, DAK_NET_BAD_IPV6, ip_offset,
                      "IPv6 version is invalid");
        return DAK_NET_BAD_IPV6;
    }
    payload_length = read_be16_v6(ip + 4u);
    if (payload_length == 0u || !fits_v6(frame_bytes,
            ip_offset + DAK_IPV6_BASE_HEADER_BYTES, payload_length)) {
        copy_error_v6(error, DAK_NET_BAD_IPV6, ip_offset + 4u,
                      "zero-length jumbograms or truncated payloads are unsupported");
        return DAK_NET_BAD_IPV6;
    }

    next_header = ip[6u];
    transport_offset = ip_offset + DAK_IPV6_BASE_HEADER_BYTES;
    while (next_header == DAK_IPV6_HEADER_HOP_BY_HOP ||
           next_header == DAK_IPV6_HEADER_DESTINATION) {
        const uint8_t *extension;
        size_t extension_length;
        if (extension_count >= DAK_IPV6_MAX_EXTENSION_HEADERS ||
            extension_bytes >= DAK_IPV6_MAX_EXTENSION_BYTES ||
            !fits_v6(frame_bytes, transport_offset, 8u)) {
            copy_error_v6(error, DAK_NET_EXTENSION_LIMIT, transport_offset,
                          "IPv6 extension chain exceeds its bounded profile");
            return DAK_NET_EXTENSION_LIMIT;
        }
        extension = bytes + transport_offset;
        extension_length = ((size_t)extension[1u] + 1u) * 8u;
        if (extension_length > DAK_IPV6_MAX_EXTENSION_BYTES - extension_bytes ||
            extension_length > payload_length - (transport_offset -
                (ip_offset + DAK_IPV6_BASE_HEADER_BYTES)) ||
            !fits_v6(frame_bytes, transport_offset, extension_length)) {
            copy_error_v6(error, DAK_NET_BAD_IPV6, transport_offset,
                          "IPv6 extension header length is invalid");
            return DAK_NET_BAD_IPV6;
        }
        next_header = extension[0u];
        transport_offset += extension_length;
        extension_bytes += extension_length;
        ++extension_count;
    }

    if (next_header == DAK_IPV6_HEADER_FRAGMENT) {
        copy_error_v6(error, DAK_NET_FRAGMENTED, transport_offset,
                      "IPv6 fragmentation is rejected until bounded reassembly exists");
        return DAK_NET_FRAGMENTED;
    }
    if (next_header == DAK_IPV6_HEADER_ROUTING ||
        next_header == DAK_IPV6_HEADER_ESP ||
        next_header == DAK_IPV6_HEADER_AH) {
        copy_error_v6(error, DAK_NET_UNSUPPORTED_PROTOCOL, transport_offset,
                      "IPv6 routing, ESP and AH headers are not admitted in this profile");
        return DAK_NET_UNSUPPORTED_PROTOCOL;
    }

    const size_t consumed = transport_offset -
        (ip_offset + DAK_IPV6_BASE_HEADER_BYTES);
    const size_t upper_length = payload_length - consumed;
    const uint8_t *transport = bytes + transport_offset;
    packet->frame = bytes;
    packet->ip_header = ip;
    packet->frame_bytes = frame_bytes;
    packet->ip_header_bytes = DAK_IPV6_BASE_HEADER_BYTES;
    packet->transport_header = transport;
    packet->ether_type = DAK_ETHERTYPE_IPV6;
    packet->vlan_id = vlan_id;
    packet->vlan_present = vlan_present;
    packet->address_family = 6u;
    packet->protocol = next_header;
    packet->ttl = ip[7u];
    for (size_t index = 0u; index < 16u; ++index) {
        packet->source_ipv6[index] = ip[8u + index];
        packet->destination_ipv6[index] = ip[24u + index];
    }

    if (next_header == DAK_NET_TRANSPORT_UDP) {
        uint16_t udp_length;
        if (upper_length < 8u) {
            copy_error_v6(error, DAK_NET_BAD_TRANSPORT, transport_offset,
                          "IPv6 UDP header is truncated");
            return DAK_NET_BAD_TRANSPORT;
        }
        udp_length = read_be16_v6(transport + 4u);
        if (udp_length < 8u || udp_length != upper_length ||
            read_be16_v6(transport + 6u) == 0u ||
            dak_net_ipv6_transport_checksum(packet->source_ipv6,
                packet->destination_ipv6, next_header, transport, udp_length) != 0u) {
            copy_error_v6(error, DAK_NET_BAD_CHECKSUM, transport_offset + 4u,
                          "IPv6 UDP length or mandatory checksum is invalid");
            return DAK_NET_BAD_CHECKSUM;
        }
        packet->source_port = read_be16_v6(transport);
        packet->destination_port = read_be16_v6(transport + 2u);
        packet->transport_header_bytes = 8u;
        packet->payload = transport + 8u;
        packet->payload_bytes = (size_t)udp_length - 8u;
    } else if (next_header == DAK_NET_TRANSPORT_TCP) {
        size_t tcp_header_length;
        if (upper_length < 20u) {
            copy_error_v6(error, DAK_NET_BAD_TRANSPORT, transport_offset,
                          "IPv6 TCP header is truncated");
            return DAK_NET_BAD_TRANSPORT;
        }
        tcp_header_length = (size_t)(transport[12u] >> 4u) * 4u;
        if (tcp_header_length < 20u || tcp_header_length > upper_length ||
            dak_net_ipv6_transport_checksum(packet->source_ipv6,
                packet->destination_ipv6, next_header, transport, upper_length) != 0u) {
            copy_error_v6(error, DAK_NET_BAD_CHECKSUM, transport_offset + 12u,
                          "IPv6 TCP data offset or checksum is invalid");
            return DAK_NET_BAD_CHECKSUM;
        }
        packet->source_port = read_be16_v6(transport);
        packet->destination_port = read_be16_v6(transport + 2u);
        packet->tcp_flags = transport[13u];
        packet->transport_header_bytes = tcp_header_length;
        packet->payload = transport + tcp_header_length;
        packet->payload_bytes = upper_length - tcp_header_length;
    } else if (next_header == DAK_NET_TRANSPORT_ICMPV6) {
        if (upper_length < 4u ||
            dak_net_ipv6_transport_checksum(packet->source_ipv6,
                packet->destination_ipv6, next_header, transport, upper_length) != 0u) {
            copy_error_v6(error, DAK_NET_BAD_CHECKSUM, transport_offset,
                          "ICMPv6 message or checksum is invalid");
            return DAK_NET_BAD_CHECKSUM;
        }
        packet->transport_header_bytes = 4u;
        packet->payload = transport + 4u;
        packet->payload_bytes = upper_length - 4u;
    } else {
        copy_error_v6(error, DAK_NET_UNSUPPORTED_PROTOCOL, ip_offset + 6u,
                      "unsupported IPv6 upper-layer protocol");
        return DAK_NET_UNSUPPORTED_PROTOCOL;
    }
    return DAK_NET_OK;
}

dak_net_status dak_net_parse_ethernet(
    const void *frame,
    size_t frame_bytes,
    dak_net_packet *packet,
    dak_net_error *error)
{
    const uint8_t *bytes = (const uint8_t *)frame;
    size_t type_offset = 12u;
    size_t payload_offset = DAK_NET_ETHERNET_HEADER_BYTES;
    uint16_t ether_type;
    if (frame == NULL || packet == NULL || frame_bytes < 14u) {
        if (error != NULL) {
            error->status = DAK_NET_INVALID_ARGUMENT;
            error->offset = 0u;
            error->message[0] = '\0';
        }
        return DAK_NET_INVALID_ARGUMENT;
    }
    ether_type = read_be16_v6(bytes + type_offset);
    if (ether_type == DAK_ETHERTYPE_VLAN || ether_type == DAK_ETHERTYPE_QINQ) {
        if (frame_bytes < 18u) return DAK_NET_TOO_SHORT;
        ether_type = read_be16_v6(bytes + 16u);
        payload_offset = 18u;
    }
    if (ether_type == DAK_ETHERTYPE_IPV4)
        return dak_net_parse_ethernet_ipv4(frame, frame_bytes, packet, error);
    if (ether_type == DAK_ETHERTYPE_IPV6)
        return dak_net_parse_ethernet_ipv6(frame, frame_bytes, packet, error);
    if (ether_type == 0x0806u) {
        const size_t arp_offset = payload_offset;
        if (!fits_v6(frame_bytes, arp_offset, 28u)) {
            copy_error_v6(error, DAK_NET_TOO_SHORT, arp_offset,
                          "ARP packet is truncated");
            return DAK_NET_TOO_SHORT;
        }
        const uint8_t *arp = bytes + arp_offset;
        if (read_be16_v6(arp) != 1u || read_be16_v6(arp + 2u) != DAK_ETHERTYPE_IPV4 ||
            arp[4u] != 6u || arp[5u] != 4u ||
            (read_be16_v6(arp + 6u) != 1u && read_be16_v6(arp + 6u) != 2u)) {
            copy_error_v6(error, DAK_NET_UNSUPPORTED_PROTOCOL, arp_offset,
                          "unsupported ARP format");
            return DAK_NET_UNSUPPORTED_PROTOCOL;
        }
        zero_packet_v6(packet);
        packet->frame = bytes;
        packet->frame_bytes = frame_bytes;
        packet->ether_type = 0x0806u;
        packet->vlan_present = payload_offset != DAK_NET_ETHERNET_HEADER_BYTES ? 1u : 0u;
        packet->vlan_id = packet->vlan_present != 0u
            ? (uint16_t)(read_be16_v6(bytes + 14u) & 0x0fffu) : 0u;
        packet->protocol = (uint8_t)DAK_NET_TRANSPORT_ARP;
        packet->payload = arp;
        packet->payload_bytes = 28u;
        if (error != NULL) {
            error->status = DAK_NET_OK;
            error->offset = 0u;
            error->message[0] = '\\0';
        }
        return DAK_NET_OK;
    }
    if (error != NULL) {
        error->status = DAK_NET_UNSUPPORTED_PROTOCOL;
        error->offset = 12u;
        error->message[0] = '\0';
    }
    return DAK_NET_UNSUPPORTED_PROTOCOL;
}
