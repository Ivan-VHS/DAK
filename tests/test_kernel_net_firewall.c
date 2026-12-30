#include "firewall.h"
#include "firewall_control.h"
#include "firewall_system.h"
#include "udp_sockets.h"
#include "capability_ledger.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define IP_203_0_113_9 UINT32_C(0xcb007109)
#define IP_203_0_113_10 UINT32_C(0xcb00710a)
#define IP_192_0_2_5 UINT32_C(0xc0000205)

static int transmit_calls;
static uint32_t last_destination;
static uint16_t last_port;

static int transmit(void *context, uint32_t source_ipv4, uint32_t destination_ipv4,
                    uint16_t source_port, uint16_t destination_port,
                    const void *payload, size_t payload_bytes) {
    (void)context;
    (void)source_ipv4;
    (void)source_port;
    (void)payload;
    (void)payload_bytes;
    ++transmit_calls;
    last_destination = destination_ipv4;
    last_port = destination_port;
    return 0;
}

static dak_net_firewall_rule_v1 remote_rule(uint32_t ip) {
    dak_net_firewall_rule_v1 rule = {0};
    rule.remote_ipv4 = ip;
    rule.direction = (uint8_t)DAK_NET_FIREWALL_BOTH;
    rule.match_flags = (uint8_t)DAK_NET_FIREWALL_MATCH_REMOTE_IPV4;
    return rule;
}

static dak_net_firewall_rule_v1 port_rule(uint8_t protocol, uint16_t port) {
    dak_net_firewall_rule_v1 rule = {0};
    rule.destination_port = port;
    rule.direction = (uint8_t)DAK_NET_FIREWALL_BOTH;
    rule.match_flags = (uint8_t)(DAK_NET_FIREWALL_MATCH_PROTOCOL |
        DAK_NET_FIREWALL_MATCH_DESTINATION_PORT);
    rule.protocol = protocol;
    return rule;
}

static void write_be16(uint8_t *bytes, uint16_t value) {
    bytes[0] = (uint8_t)(value >> 8u);
    bytes[1] = (uint8_t)value;
}

static void write_ipv4(uint8_t *bytes, uint32_t value) {
    bytes[0] = (uint8_t)(value >> 24u);
    bytes[1] = (uint8_t)(value >> 16u);
    bytes[2] = (uint8_t)(value >> 8u);
    bytes[3] = (uint8_t)value;
}

static void make_udp_frame(uint8_t frame[42], uint32_t source, uint32_t destination,
                           uint16_t destination_port) {
    uint8_t *ip = frame + DAK_NET_ETHERNET_HEADER_BYTES;
    uint8_t *udp = ip + DAK_NET_IPV4_HEADER_BYTES;
    uint16_t checksum;
    memset(frame, 0, 42u);
    frame[12] = 0x08u;
    frame[13] = 0x00u;
    ip[0] = 0x45u;
    write_be16(ip + 2u, 28u);
    ip[8] = 64u;
    ip[9] = (uint8_t)DAK_NET_TRANSPORT_UDP;
    write_ipv4(ip + 12u, source);
    write_ipv4(ip + 16u, destination);
    write_be16(udp, 40000u);
    write_be16(udp + 2u, destination_port);
    write_be16(udp + 4u, 8u);
    write_be16(udp + 6u, 0u);
    checksum = dak_net_checksum(ip, DAK_NET_IPV4_HEADER_BYTES);
    write_be16(ip + 10u, checksum);
}

static void test_policy_validation_and_limits(void) {
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 rules[2];
    dak_net_firewall_rule_v1 rule = remote_rule(IP_203_0_113_9);
    dak_net_firewall_rule_v1 invalid = {0};
    assert(dak_net_firewall_init(&firewall, rules, 2u) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_validate(&firewall) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &rule) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &rule) == DAK_NET_FIREWALL_DUPLICATE);
    assert(dak_net_firewall_add(&firewall, &invalid) == DAK_NET_FIREWALL_INVALID_ARGUMENT);
    assert(dak_net_firewall_add(&firewall, &(dak_net_firewall_rule_v1){
        .remote_ipv4 = UINT32_C(0x7f000001),
        .direction = (uint8_t)DAK_NET_FIREWALL_BOTH,
        .match_flags = (uint8_t)DAK_NET_FIREWALL_MATCH_REMOTE_IPV4
    }) == DAK_NET_FIREWALL_INVALID_ARGUMENT);
    assert(dak_net_firewall_add(&firewall, &(dak_net_firewall_rule_v1){
        .remote_ipv4 = UINT32_C(0xe0000001),
        .direction = (uint8_t)DAK_NET_FIREWALL_BOTH,
        .match_flags = (uint8_t)DAK_NET_FIREWALL_MATCH_REMOTE_IPV4
    }) == DAK_NET_FIREWALL_INVALID_ARGUMENT);
    rule = port_rule((uint8_t)DAK_NET_TRANSPORT_UDP, 53u);
    assert(dak_net_firewall_add(&firewall, &rule) == DAK_NET_FIREWALL_OK);
    invalid = port_rule((uint8_t)DAK_NET_TRANSPORT_UDP, 0u);
    assert(dak_net_firewall_add(&firewall, &invalid) == DAK_NET_FIREWALL_INVALID_ARGUMENT);
    rule = remote_rule(IP_203_0_113_9);
    assert(dak_net_firewall_remove(&firewall, &rule) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_remove(&firewall, &rule) == DAK_NET_FIREWALL_NOT_FOUND);
    assert(firewall.count == 1u);
}

static void test_directional_evaluation_and_stats(void) {
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 storage[4];
    dak_net_firewall_rule_v1 address = remote_rule(IP_203_0_113_9);
    dak_net_firewall_rule_v1 port = port_rule((uint8_t)DAK_NET_TRANSPORT_UDP, 53u);
    dak_net_packet packet = {0};
    size_t matched = SIZE_MAX;
    assert(dak_net_firewall_init(&firewall, storage, 4u) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &address) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &port) == DAK_NET_FIREWALL_OK);

    packet.source_ipv4 = IP_203_0_113_9;
    packet.destination_ipv4 = IP_192_0_2_5;
    packet.source_port = 40000u;
    packet.destination_port = 5353u;
    packet.protocol = (uint8_t)DAK_NET_TRANSPORT_UDP;
    assert(dak_net_firewall_evaluate(&firewall, DAK_NET_FIREWALL_INGRESS,
        &packet, &matched) == DAK_NET_FIREWALL_DENY);
    assert(matched == 0u);

    packet.source_ipv4 = IP_192_0_2_5;
    packet.destination_ipv4 = IP_203_0_113_9;
    assert(dak_net_firewall_evaluate(&firewall, DAK_NET_FIREWALL_EGRESS,
        &packet, &matched) == DAK_NET_FIREWALL_DENY);
    assert(matched == 0u);

    packet.destination_ipv4 = IP_203_0_113_10;
    packet.destination_port = 53u;
    assert(dak_net_firewall_evaluate(&firewall, DAK_NET_FIREWALL_EGRESS,
        &packet, &matched) == DAK_NET_FIREWALL_DENY);
    assert(matched == 1u);

    packet.destination_port = 443u;
    assert(dak_net_firewall_evaluate(&firewall, DAK_NET_FIREWALL_EGRESS,
        &packet, &matched) == DAK_NET_FIREWALL_ALLOW);
    assert(firewall.stats.denied_packets == 3u);
    assert(firewall.stats.allowed_packets == 1u);
}

static void test_raw_ethernet_ipv4_frame_filter(void) {
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 storage[2];
    dak_net_firewall_rule_v1 block_source = remote_rule(IP_203_0_113_9);
    uint8_t frame[42];
    dak_net_error error;
    size_t matched = SIZE_MAX;
    assert(dak_net_firewall_init(&firewall, storage, 2u) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &block_source) == DAK_NET_FIREWALL_OK);
    make_udp_frame(frame, IP_203_0_113_9, IP_192_0_2_5, 5353u);
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_INGRESS,
        frame, sizeof(frame), &matched, &error) == DAK_NET_FIREWALL_DENY);
    assert(matched == 0u);
    make_udp_frame(frame, IP_192_0_2_5, IP_203_0_113_9, 5353u);
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_EGRESS,
        frame, sizeof(frame), &matched, &error) == DAK_NET_FIREWALL_DENY);
    frame[0] = 0u;
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_INGRESS,
        frame, 5u, &matched, &error) == DAK_NET_FIREWALL_INVALID);
    assert(firewall.stats.invalid_packets == 1u);
}

static void test_udp_socket_path_enforces_firewall(void) {
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 rules[4];
    dak_net_firewall_rule_v1 block_remote = remote_rule(IP_203_0_113_9);
    dak_net_firewall_rule_v1 block_port = port_rule((uint8_t)DAK_NET_TRANSPORT_UDP, 53u);
    dak_udp_table table;
    dak_udp_socket sockets[2];
    dak_udp_handle handle;
    const uint8_t outbound[] = {0x11u, 0x22u};
    const uint8_t inbound[] = {0x33u, 0x44u};
    dak_net_packet packet = {0};
    dak_udp_received received;
    uint8_t output[4] = {0u};

    transmit_calls = 0;
    assert(dak_net_firewall_init(&firewall, rules, 4u) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &block_remote) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_add(&firewall, &block_port) == DAK_NET_FIREWALL_OK);
    assert(dak_udp_table_init(&table, sockets, 2u, NULL, transmit) == DAK_UDP_OK);
    assert(dak_udp_table_attach_firewall(&table, &firewall) == DAK_UDP_OK);
    assert(dak_udp_socket_open(&table, &handle) == DAK_UDP_OK);
    assert(dak_udp_socket_bind(&table, handle, IP_192_0_2_5, 4000u) == DAK_UDP_OK);

    assert(dak_udp_socket_send(&table, handle, IP_203_0_113_9, 443u,
        outbound, sizeof(outbound)) == DAK_UDP_FIREWALL_REJECTED);
    assert(dak_udp_socket_send(&table, handle, IP_192_0_2_5, 53u,
        outbound, sizeof(outbound)) == DAK_UDP_FIREWALL_REJECTED);
    assert(transmit_calls == 0);
    assert(dak_udp_socket_send(&table, handle, IP_192_0_2_5, 443u,
        outbound, sizeof(outbound)) == DAK_UDP_OK);
    assert(transmit_calls == 1);
    assert(last_destination == IP_192_0_2_5 && last_port == 443u);

    packet.source_ipv4 = IP_203_0_113_9;
    packet.destination_ipv4 = IP_192_0_2_5;
    packet.source_port = 41000u;
    packet.destination_port = 4000u;
    packet.protocol = (uint8_t)DAK_NET_TRANSPORT_UDP;
    packet.payload = inbound;
    packet.payload_bytes = sizeof(inbound);
    assert(dak_udp_deliver(&table, &packet) == DAK_UDP_FIREWALL_REJECTED);
    assert(dak_udp_socket_receive(&table, handle, output, sizeof(output), &received) == DAK_UDP_EMPTY);

    packet.source_ipv4 = IP_192_0_2_5;
    assert(dak_udp_deliver(&table, &packet) == DAK_UDP_OK);
    assert(dak_udp_socket_receive(&table, handle, output, sizeof(output), &received) == DAK_UDP_OK);
    assert(received.length == sizeof(inbound));
    assert(output[0] == inbound[0] && output[1] == inbound[1]);
}

static void test_invalid_policy_fails_closed_at_udp_entry(void) {
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 rules[1];
    dak_udp_table table;
    dak_udp_socket sockets[1];
    dak_udp_handle handle;
    const uint8_t payload = 1u;
    assert(dak_net_firewall_init(&firewall, rules, 1u) == DAK_NET_FIREWALL_OK);
    assert(dak_udp_table_init(&table, sockets, 1u, NULL, transmit) == DAK_UDP_OK);
    assert(dak_udp_table_attach_firewall(&table, &firewall) == DAK_UDP_OK);
    assert(dak_udp_socket_open(&table, &handle) == DAK_UDP_OK);
    assert(dak_udp_socket_bind(&table, handle, IP_192_0_2_5, 4000u) == DAK_UDP_OK);
    firewall.count = firewall.capacity + 1u;
    assert(dak_udp_socket_send(&table, handle, IP_192_0_2_5, 443u,
        &payload, sizeof(payload)) == DAK_UDP_FIREWALL_REJECTED);
}

static void test_boot_owned_policy_singleton(void) {
    static dak_capability_ledger ledger;
    const dak_capability_principal authority = {1u, 1u};
    const dak_capability_principal desktop_process = {100u, 7u};
    const dak_capability_principal other_process = {101u, 2u};
    dak_net_firewall_rule_v1 rule = remote_rule(IP_203_0_113_9);
    dak_capability_handle desktop_capability;
    dak_net_firewall_control desktop_control;
    dak_net_firewall_control other_control;
    dak_net_firewall *firewall;
    assert(dak_net_firewall_system_init() == DAK_NET_FIREWALL_OK);
    firewall = dak_net_firewall_system_get();
    assert(firewall != NULL);
    assert(dak_net_firewall_validate(firewall) == DAK_NET_FIREWALL_OK);
    assert(firewall->count == 0u);
    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) == DAK_CAPABILITY_OK);
    assert(dak_net_firewall_system_control_init(&ledger, authority, 1u) ==
        DAK_NET_FIREWALL_CONTROL_OK);

    /* The broker receives a process principal from the kernel, then maps this handle. */
    assert(dak_net_firewall_system_delegate_control(
        desktop_process, 16u, 100u, 2u, &desktop_capability) ==
        DAK_NET_FIREWALL_CONTROL_OK);
    assert(dak_net_firewall_control_init(&desktop_control, firewall, &ledger,
        desktop_capability, desktop_process, DAK_NET_FIREWALL_SYSTEM_OBJECT_ID,
        DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION) == DAK_NET_FIREWALL_CONTROL_OK);
    assert(dak_net_firewall_control_add(&desktop_control, &rule, 3u) ==
        DAK_NET_FIREWALL_CONTROL_OK);
    assert(firewall->count == 1u);

    /* The same process-owned capability cannot be rebound to a different process. */
    assert(dak_net_firewall_control_init(&other_control, firewall, &ledger,
        desktop_capability, other_process, DAK_NET_FIREWALL_SYSTEM_OBJECT_ID,
        DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION) ==
        DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED);
    assert(dak_net_firewall_control_remove(&desktop_control, &rule, 4u) ==
        DAK_NET_FIREWALL_CONTROL_OK);
    assert(firewall->count == 0u);
}


static void write_ipv6(uint8_t *bytes, const uint8_t address[16]) {
    for (size_t index = 0u; index < 16u; ++index) bytes[index] = address[index];
}

static void make_tcp_ipv6_frame(uint8_t frame[74], const uint8_t destination[16]) {
    static const uint8_t source[16] = {
        0x20u,0x01u,0x0du,0xb8u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,1u
    };
    uint8_t *ip = frame + DAK_NET_ETHERNET_HEADER_BYTES;
    uint8_t *tcp = ip + 40u;
    memset(frame, 0, 74u);
    frame[12] = 0x86u;
    frame[13] = 0xddu;
    ip[0] = 0x60u;
    write_be16(ip + 4u, 20u);
    ip[6] = (uint8_t)DAK_NET_TRANSPORT_TCP;
    ip[7] = 64u;
    write_ipv6(ip + 8u, source);
    write_ipv6(ip + 24u, destination);
    write_be16(tcp, 40000u);
    write_be16(tcp + 2u, 443u);
    tcp[12] = 0x50u;
    tcp[13] = 0x02u;
    write_be16(tcp + 14u, 65535u);
    write_be16(tcp + 16u, 0u);
    write_be16(tcp + 18u, 0u);
    write_be16(tcp + 16u, dak_net_ipv6_transport_checksum(
        source, destination, (uint8_t)DAK_NET_TRANSPORT_TCP, tcp, 20u));
}

static void test_ipv6_tcp_frame_and_firewall(void) {
    static const uint8_t blocked_address[16] = {
        0x20u,0x01u,0x0du,0xb8u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,2u
    };
    static const uint8_t allowed_address[16] = {
        0x20u,0x01u,0x0du,0xb8u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,3u
    };
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 rules[2] = {{0}};
    dak_net_firewall_rule_v1 rule = {0};
    dak_net_packet packet;
    dak_net_error error;
    uint8_t frame[74];
    size_t matched = SIZE_MAX;

    assert(dak_net_firewall_init(&firewall, rules, 2u) == DAK_NET_FIREWALL_OK);
    rule.direction = (uint8_t)DAK_NET_FIREWALL_EGRESS;
    rule.match_flags = (uint8_t)(DAK_NET_FIREWALL_MATCH_REMOTE_IPV6 |
        DAK_NET_FIREWALL_MATCH_PROTOCOL | DAK_NET_FIREWALL_MATCH_DESTINATION_PORT);
    rule.protocol = (uint8_t)DAK_NET_TRANSPORT_TCP;
    rule.destination_port = 443u;
    write_ipv6(rule.remote_ipv6, blocked_address);
    assert(dak_net_firewall_add(&firewall, &rule) == DAK_NET_FIREWALL_OK);

    make_tcp_ipv6_frame(frame, blocked_address);
    assert(dak_net_parse_ethernet_ipv6(frame, sizeof(frame), &packet, &error) == DAK_NET_OK);
    assert(packet.address_family == 6u);
    assert(packet.protocol == (uint8_t)DAK_NET_TRANSPORT_TCP);
    assert(packet.destination_port == 443u && packet.source_port == 40000u);
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_EGRESS,
        frame, sizeof(frame), &matched, &error) == DAK_NET_FIREWALL_DENY);
    assert(matched == 0u);

    make_tcp_ipv6_frame(frame, allowed_address);
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_EGRESS,
        frame, sizeof(frame), &matched, &error) == DAK_NET_FIREWALL_ALLOW);
    assert(matched == SIZE_MAX);
}

static void test_ipv6_fragment_is_rejected(void) {
    uint8_t frame[62] = {0};
    dak_net_packet packet;
    dak_net_error error;
    frame[12] = 0x86u;
    frame[13] = 0xddu;
    frame[14] = 0x60u;
    write_be16(frame + 18u, 8u);
    frame[20u] = 44u;
    frame[21u] = 64u;
    frame[54u] = (uint8_t)DAK_NET_TRANSPORT_TCP;
    assert(dak_net_parse_ethernet_ipv6(frame, sizeof(frame), &packet, &error) ==
        DAK_NET_FRAGMENTED);
}

static void test_bounded_arp_frames_are_admitted_for_neighbor_discovery(void) {
    uint8_t frame[42] = {0};
    dak_net_packet packet;
    dak_net_error error;
    dak_net_firewall firewall;
    dak_net_firewall_rule_v1 rules[2] = {{0}};
    frame[12] = 0x08u;
    frame[13] = 0x06u;
    write_be16(frame + 14u, 1u);
    write_be16(frame + 16u, 0x0800u);
    frame[18u] = 6u;
    frame[19u] = 4u;
    write_be16(frame + 20u, 1u);
    assert(dak_net_parse_ethernet(frame, sizeof(frame), &packet, &error) == DAK_NET_OK);
    assert(packet.protocol == (uint8_t)DAK_NET_TRANSPORT_ARP);
    assert(dak_net_firewall_init(&firewall, rules, 2u) == DAK_NET_FIREWALL_OK);
    assert(dak_net_firewall_filter_frame(&firewall, DAK_NET_FIREWALL_INGRESS,
        frame, sizeof(frame), NULL, &error) == DAK_NET_FIREWALL_ALLOW);
    frame[18u] = 5u;
    assert(dak_net_parse_ethernet(frame, sizeof(frame), &packet, &error) ==
        DAK_NET_UNSUPPORTED_PROTOCOL);
}

int main(void) {
    test_policy_validation_and_limits();
    test_directional_evaluation_and_stats();
    test_raw_ethernet_ipv4_frame_filter();
    test_ipv6_tcp_frame_and_firewall();
    test_ipv6_fragment_is_rejected();
    test_bounded_arp_frames_are_admitted_for_neighbor_discovery();
    test_udp_socket_path_enforces_firewall();
    test_invalid_policy_fails_closed_at_udp_entry();
    test_capability_gated_policy_updates();
    test_observe_only_capability_cannot_change_policy();
    test_boot_owned_policy_singleton();
    puts("DAK native firewall tests passed.");
    return 0;
}
