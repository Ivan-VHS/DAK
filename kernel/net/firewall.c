#include "firewall.h"

#include <stdint.h>

static int direction_valid(uint8_t direction) {
    return direction == (uint8_t)DAK_NET_FIREWALL_INGRESS ||
           direction == (uint8_t)DAK_NET_FIREWALL_EGRESS ||
           direction == (uint8_t)DAK_NET_FIREWALL_BOTH;
}

static int protocol_valid(uint8_t protocol) {
    return protocol == (uint8_t)DAK_NET_TRANSPORT_ARP ||
           protocol == (uint8_t)DAK_NET_TRANSPORT_TCP ||
           protocol == (uint8_t)DAK_NET_TRANSPORT_UDP ||
           protocol == (uint8_t)DAK_NET_TRANSPORT_ICMP ||
           protocol == (uint8_t)DAK_NET_TRANSPORT_ICMPV6;
}

static int bytes_all_zero(const uint8_t *bytes, size_t length) {
    uint8_t combined = 0u;
    for (size_t index = 0u; index < length; ++index) combined |= bytes[index];
    return combined == 0u;
}

static int bytes_equal(const uint8_t *left, const uint8_t *right, size_t length) {
    uint8_t difference = 0u;
    for (size_t index = 0u; index < length; ++index)
        difference |= (uint8_t)(left[index] ^ right[index]);
    return difference == 0u;
}

static int rule_valid(const dak_net_firewall_rule_v1 *rule) {
    uint32_t first_octet;
    if (rule == NULL || !direction_valid(rule->direction) ||
        rule->match_flags == 0u ||
        (rule->match_flags & (uint8_t)~DAK_NET_FIREWALL_MATCH_KNOWN) != 0u ||
        rule->reserved[0] != 0u || rule->reserved[1] != 0u ||
        rule->reserved[2] != 0u) return 0;

    if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_REMOTE_IPV4) != 0u) {
        first_octet = rule->remote_ipv4 >> 24u;
        if (rule->remote_ipv4 == 0u || rule->remote_ipv4 == UINT32_MAX ||
            first_octet == 0u || first_octet == 127u ||
            (first_octet >= 224u && first_octet <= 255u)) return 0;
    } else if (rule->remote_ipv4 != 0u) {
        return 0;
    }

    if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_REMOTE_IPV6) != 0u) {
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_REMOTE_IPV4) != 0u ||
            bytes_all_zero(rule->remote_ipv6, sizeof(rule->remote_ipv6)) ||
            rule->remote_ipv6[0] == 0xffu)
            return 0;
    } else if (!bytes_all_zero(rule->remote_ipv6, sizeof(rule->remote_ipv6))) {
        return 0;
    }

    if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_PROTOCOL) != 0u) {
        if (!protocol_valid(rule->protocol)) return 0;
    } else if (rule->protocol != 0u) {
        return 0;
    }

    if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_DESTINATION_PORT) != 0u) {
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_PROTOCOL) == 0u ||
            (rule->protocol != (uint8_t)DAK_NET_TRANSPORT_TCP &&
             rule->protocol != (uint8_t)DAK_NET_TRANSPORT_UDP) ||
            rule->destination_port == 0u) return 0;
    } else if (rule->destination_port != 0u) {
        return 0;
    }
    return 1;
}

static int rule_equal(const dak_net_firewall_rule_v1 *left,
                      const dak_net_firewall_rule_v1 *right) {
    return left->remote_ipv4 == right->remote_ipv4 &&
           left->destination_port == right->destination_port &&
           left->direction == right->direction &&
           left->match_flags == right->match_flags &&
           left->protocol == right->protocol &&
           bytes_equal(left->remote_ipv6, right->remote_ipv6,
                       sizeof(left->remote_ipv6));
}

static void increment_saturating(uint64_t *value) {
    if (*value != UINT64_MAX) ++*value;
}

static int firewall_state_valid(const dak_net_firewall *firewall) {
    return firewall != NULL &&
           firewall->abi_version == DAK_NET_FIREWALL_ABI_V1 &&
           firewall->struct_size == (uint32_t)sizeof(*firewall) &&
           firewall->rules != NULL &&
           firewall->capacity > 0u &&
           firewall->capacity <= DAK_NET_FIREWALL_MAX_RULES &&
           firewall->count <= firewall->capacity;
}

dak_net_firewall_status dak_net_firewall_init(
    dak_net_firewall *firewall,
    dak_net_firewall_rule_v1 *storage,
    size_t capacity) {
    size_t index;
    if (firewall == NULL || storage == NULL || capacity == 0u ||
        capacity > DAK_NET_FIREWALL_MAX_RULES)
        return DAK_NET_FIREWALL_INVALID_ARGUMENT;

    firewall->abi_version = DAK_NET_FIREWALL_ABI_V1;
    firewall->struct_size = (uint32_t)sizeof(*firewall);
    firewall->rules = storage;
    firewall->count = 0u;
    firewall->capacity = capacity;
    firewall->stats.allowed_packets = 0u;
    firewall->stats.denied_packets = 0u;
    firewall->stats.invalid_packets = 0u;
    for (index = 0u; index < capacity; ++index) {
        storage[index].remote_ipv4 = 0u;
        storage[index].destination_port = 0u;
        storage[index].direction = 0u;
        storage[index].match_flags = 0u;
        storage[index].protocol = 0u;
        storage[index].reserved[0] = 0u;
        storage[index].reserved[1] = 0u;
        storage[index].reserved[2] = 0u;
        for (size_t byte = 0u; byte < sizeof(storage[index].remote_ipv6); ++byte)
            storage[index].remote_ipv6[byte] = 0u;
    }
    return DAK_NET_FIREWALL_OK;
}

dak_net_firewall_status dak_net_firewall_validate(
    const dak_net_firewall *firewall) {
    size_t index;
    if (!firewall_state_valid(firewall)) return DAK_NET_FIREWALL_INVALID_STATE;
    for (index = 0u; index < firewall->count; ++index)
        if (!rule_valid(&firewall->rules[index]))
            return DAK_NET_FIREWALL_INVALID_STATE;
    return DAK_NET_FIREWALL_OK;
}

dak_net_firewall_status dak_net_firewall_add(
    dak_net_firewall *firewall,
    const dak_net_firewall_rule_v1 *rule) {
    size_t index;
    if (!firewall_state_valid(firewall) || !rule_valid(rule))
        return DAK_NET_FIREWALL_INVALID_ARGUMENT;
    for (index = 0u; index < firewall->count; ++index)
        if (rule_equal(&firewall->rules[index], rule))
            return DAK_NET_FIREWALL_DUPLICATE;
    if (firewall->count == firewall->capacity) return DAK_NET_FIREWALL_CAPACITY;
    firewall->rules[firewall->count++] = *rule;
    return DAK_NET_FIREWALL_OK;
}

dak_net_firewall_status dak_net_firewall_remove(
    dak_net_firewall *firewall,
    const dak_net_firewall_rule_v1 *rule) {
    size_t index;
    if (!firewall_state_valid(firewall) || !rule_valid(rule))
        return DAK_NET_FIREWALL_INVALID_ARGUMENT;
    for (index = 0u; index < firewall->count; ++index) {
        if (rule_equal(&firewall->rules[index], rule)) {
            size_t move_count = firewall->count - index - 1u;
            size_t move_index;
            for (move_index = 0u; move_index < move_count; ++move_index)
                firewall->rules[index + move_index] = firewall->rules[index + move_index + 1u];
            --firewall->count;
            firewall->rules[firewall->count].remote_ipv4 = 0u;
            firewall->rules[firewall->count].destination_port = 0u;
            firewall->rules[firewall->count].direction = 0u;
            firewall->rules[firewall->count].match_flags = 0u;
            firewall->rules[firewall->count].protocol = 0u;
            firewall->rules[firewall->count].reserved[0] = 0u;
            firewall->rules[firewall->count].reserved[1] = 0u;
            firewall->rules[firewall->count].reserved[2] = 0u;
            for (size_t byte = 0u;
                 byte < sizeof(firewall->rules[firewall->count].remote_ipv6); ++byte)
                firewall->rules[firewall->count].remote_ipv6[byte] = 0u;
            return DAK_NET_FIREWALL_OK;
        }
    }
    return DAK_NET_FIREWALL_NOT_FOUND;
}

dak_net_firewall_decision dak_net_firewall_evaluate(
    dak_net_firewall *firewall,
    dak_net_firewall_direction direction,
    const dak_net_packet *packet,
    size_t *matched_rule_index) {
    size_t index;
    if (matched_rule_index != NULL) *matched_rule_index = SIZE_MAX;
    if (dak_net_firewall_validate(firewall) != DAK_NET_FIREWALL_OK ||
        (direction != DAK_NET_FIREWALL_INGRESS && direction != DAK_NET_FIREWALL_EGRESS) ||
        packet == NULL || !protocol_valid(packet->protocol) ||
        ((packet->protocol == (uint8_t)DAK_NET_TRANSPORT_TCP ||
          packet->protocol == (uint8_t)DAK_NET_TRANSPORT_UDP) &&
         (packet->source_port == 0u || packet->destination_port == 0u))) {
        if (firewall_state_valid(firewall))
            increment_saturating(&firewall->stats.invalid_packets);
        return DAK_NET_FIREWALL_INVALID;
    }

    for (index = 0u; index < firewall->count; ++index) {
        const dak_net_firewall_rule_v1 *rule = &firewall->rules[index];
        uint32_t remote_ipv4;
        if (rule->direction != (uint8_t)DAK_NET_FIREWALL_BOTH &&
            rule->direction != (uint8_t)direction) continue;
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_REMOTE_IPV4) != 0u) {
            if (packet->address_family != 0u && packet->address_family != 4u)
                continue;
            remote_ipv4 = direction == DAK_NET_FIREWALL_INGRESS ?
                packet->source_ipv4 : packet->destination_ipv4;
            if (remote_ipv4 != rule->remote_ipv4) continue;
        }
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_REMOTE_IPV6) != 0u) {
            const uint8_t *remote_ipv6 = direction == DAK_NET_FIREWALL_INGRESS
                ? packet->source_ipv6 : packet->destination_ipv6;
            if (packet->address_family != 6u ||
                !bytes_equal(remote_ipv6, rule->remote_ipv6,
                             sizeof(rule->remote_ipv6))) continue;
        }
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_PROTOCOL) != 0u &&
            packet->protocol != rule->protocol) continue;
        if ((rule->match_flags & DAK_NET_FIREWALL_MATCH_DESTINATION_PORT) != 0u &&
            packet->destination_port != rule->destination_port) continue;
        if (matched_rule_index != NULL) *matched_rule_index = index;
        increment_saturating(&firewall->stats.denied_packets);
        return DAK_NET_FIREWALL_DENY;
    }
    increment_saturating(&firewall->stats.allowed_packets);
    return DAK_NET_FIREWALL_ALLOW;
}

dak_net_firewall_decision dak_net_firewall_filter_frame(
    dak_net_firewall *firewall,
    dak_net_firewall_direction direction,
    const void *frame,
    size_t frame_bytes,
    size_t *matched_rule_index,
    dak_net_error *parse_error) {
    dak_net_packet packet;
    dak_net_status parse_status = dak_net_parse_ethernet(
        frame, frame_bytes, &packet, parse_error);
    if (parse_status != DAK_NET_OK) {
        if (matched_rule_index != NULL) *matched_rule_index = SIZE_MAX;
        if (firewall_state_valid(firewall))
            increment_saturating(&firewall->stats.invalid_packets);
        return DAK_NET_FIREWALL_INVALID;
    }
    return dak_net_firewall_evaluate(firewall, direction, &packet, matched_rule_index);
}

const char *dak_net_firewall_status_name(dak_net_firewall_status status) {
    switch (status) {
        case DAK_NET_FIREWALL_OK: return "ok";
        case DAK_NET_FIREWALL_INVALID_ARGUMENT: return "invalid argument";
        case DAK_NET_FIREWALL_CAPACITY: return "capacity";
        case DAK_NET_FIREWALL_DUPLICATE: return "duplicate";
        case DAK_NET_FIREWALL_NOT_FOUND: return "not found";
        case DAK_NET_FIREWALL_INVALID_STATE: return "invalid state";
        default: return "unknown firewall status";
    }
}
