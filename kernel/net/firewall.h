#ifndef DAK_NET_FIREWALL_H
#define DAK_NET_FIREWALL_H

#include <stddef.h>
#include <stdint.h>

#include "netstack.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NET_FIREWALL_ABI_V1 1u
#define DAK_NET_FIREWALL_MAX_RULES 64u

typedef enum dak_net_firewall_direction {
    DAK_NET_FIREWALL_INGRESS = 1u,
    DAK_NET_FIREWALL_EGRESS = 2u,
    DAK_NET_FIREWALL_BOTH = 3u
} dak_net_firewall_direction;

enum dak_net_firewall_match_flags {
    DAK_NET_FIREWALL_MATCH_REMOTE_IPV4 = 1u << 0,
    DAK_NET_FIREWALL_MATCH_PROTOCOL = 1u << 1,
    DAK_NET_FIREWALL_MATCH_DESTINATION_PORT = 1u << 2,
    DAK_NET_FIREWALL_MATCH_REMOTE_IPV6 = 1u << 3
};

#define DAK_NET_FIREWALL_MATCH_KNOWN \
    (DAK_NET_FIREWALL_MATCH_REMOTE_IPV4 | \
     DAK_NET_FIREWALL_MATCH_PROTOCOL | \
     DAK_NET_FIREWALL_MATCH_DESTINATION_PORT | \
     DAK_NET_FIREWALL_MATCH_REMOTE_IPV6)
     DAK_NET_FIREWALL_MATCH_REMOTE_IPV6)

typedef struct dak_net_firewall_rule_v1 {
    uint32_t remote_ipv4;
    uint16_t destination_port;
    uint8_t direction;
    uint8_t match_flags;
    uint8_t protocol;
    uint8_t reserved[3];
    uint8_t remote_ipv6[16];
} dak_net_firewall_rule_v1;

typedef enum dak_net_firewall_status {
    DAK_NET_FIREWALL_OK = 0,
    DAK_NET_FIREWALL_INVALID_ARGUMENT = -1,
    DAK_NET_FIREWALL_CAPACITY = -2,
    DAK_NET_FIREWALL_DUPLICATE = -3,
    DAK_NET_FIREWALL_NOT_FOUND = -4,
    DAK_NET_FIREWALL_INVALID_STATE = -5
} dak_net_firewall_status;

typedef enum dak_net_firewall_decision {
    DAK_NET_FIREWALL_INVALID = -1,
    DAK_NET_FIREWALL_ALLOW = 0,
    DAK_NET_FIREWALL_DENY = 1
} dak_net_firewall_decision;

typedef struct dak_net_firewall_stats {
    uint64_t allowed_packets;
    uint64_t denied_packets;
    uint64_t invalid_packets;
} dak_net_firewall_stats;

typedef struct dak_net_firewall {
    uint32_t abi_version;
    uint32_t struct_size;
    dak_net_firewall_rule_v1 *rules;
    size_t count;
    size_t capacity;
    dak_net_firewall_stats stats;
} dak_net_firewall;

/* Caller owns storage; no allocation or hidden global state is used. */
dak_net_firewall_status dak_net_firewall_init(
    dak_net_firewall *firewall,
    dak_net_firewall_rule_v1 *storage,
    size_t capacity);
dak_net_firewall_status dak_net_firewall_validate(
    const dak_net_firewall *firewall);

/*
 * These mutation functions are kernel-internal. A user-facing policy service
 * must authorize every update through the DAK Capability Ledger before calling.
 * Callers serialize policy mutation and packet evaluation.
 */
dak_net_firewall_status dak_net_firewall_add(
    dak_net_firewall *firewall,
    const dak_net_firewall_rule_v1 *rule);
dak_net_firewall_status dak_net_firewall_remove(
    dak_net_firewall *firewall,
    const dak_net_firewall_rule_v1 *rule);

/*
 * IPv4 values use netstack byte order. For ingress, remote_ipv4 means source;
 * for egress it means destination. destination_port always means IP destination.
 * Malformed packets or corrupted policy return INVALID; callers must drop.
 */
dak_net_firewall_decision dak_net_firewall_evaluate(
    dak_net_firewall *firewall,
    dak_net_firewall_direction direction,
    const dak_net_packet *packet,
    size_t *matched_rule_index);

/* Parses a raw Ethernet IPv4/IPv6 frame and evaluates the same policy. */
dak_net_firewall_decision dak_net_firewall_filter_frame(
    dak_net_firewall *firewall,
    dak_net_firewall_direction direction,
    const void *frame,
    size_t frame_bytes,
    size_t *matched_rule_index,
    dak_net_error *parse_error);

const char *dak_net_firewall_status_name(dak_net_firewall_status status);

#ifdef __cplusplus
}
#endif

#endif
