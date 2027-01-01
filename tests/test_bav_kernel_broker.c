#include "bav_kernel_broker.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>

static dak_net_firewall_rule_v1 remote_rule(uint32_t remote)
{
    dak_net_firewall_rule_v1 rule = {0};
    rule.remote_ipv4 = remote;
    rule.direction = (uint8_t)DAK_NET_FIREWALL_BOTH;
    rule.match_flags = (uint8_t)DAK_NET_FIREWALL_MATCH_REMOTE_IPV4;
    return rule;
}

int main(void)
{
    static dak_capability_ledger ledger;
    static dak_bav_kernel_broker broker;
    const dak_capability_principal authority = {1u, 1u};
    const dak_capability_principal process = {100u, 7u};
    const dak_capability_principal impostor = {101u, 7u};
    dak_bav_process_handle handle = {0};
    dak_bav_process_handle renewed = {0};
    dak_net_firewall_rule_v1 rule = remote_rule(UINT32_C(0xcb007109));
    dak_net_firewall *firewall;

    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) ==
        DAK_CAPABILITY_OK);
    assert(dak_net_firewall_system_init() == DAK_NET_FIREWALL_OK);
    assert(dak_bav_broker_init(&broker, &ledger, authority, 1u) ==
        DAK_BAV_BROKER_OK);
    assert(dak_bav_broker_bind_process(&broker, process, 8u, 1000u, 2u,
        &handle) == DAK_BAV_BROKER_OK);
    assert(handle.slot < DAK_BAV_KERNEL_BROKER_MAX_PROCESSES);
    assert(handle.owner_id == process.id && handle.owner_generation == process.generation);

    assert(dak_bav_broker_add_firewall_rule(&broker, handle, process, &rule, 3u) ==
        DAK_BAV_BROKER_OK);
    firewall = dak_net_firewall_system_get();
    assert(firewall != NULL && firewall->count == 1u);

    assert(dak_bav_broker_add_firewall_rule(&broker, handle, impostor, &rule, 4u) ==
        DAK_BAV_BROKER_UNAUTHORIZED);
    assert(firewall->count == 1u);

    assert(dak_bav_broker_revoke_process(&broker, process, 5u) ==
        DAK_BAV_BROKER_OK);
    assert(dak_bav_broker_add_firewall_rule(&broker, handle, process, &rule, 6u) ==
        DAK_BAV_BROKER_UNAUTHORIZED);

    assert(dak_bav_broker_bind_process(&broker, process, 8u, 1000u, 7u,
        &renewed) == DAK_BAV_BROKER_OK);
    assert(renewed.generation != handle.generation);
    assert(dak_bav_broker_add_firewall_rule(&broker, handle, process, &rule, 8u) ==
        DAK_BAV_BROKER_UNAUTHORIZED);

    puts("DAK BAV kernel broker tests passed.");
    return 0;
}
