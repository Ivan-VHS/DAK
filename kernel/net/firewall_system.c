#include "firewall_system.h"

static dak_net_firewall system_firewall;
static dak_net_firewall_rule_v1 system_rules[DAK_NET_FIREWALL_MAX_RULES];
static int system_ready;

dak_net_firewall_status dak_net_firewall_system_init(void) {
    dak_net_firewall_status status;
    status = dak_net_firewall_init(
        &system_firewall, system_rules, DAK_NET_FIREWALL_MAX_RULES);
    system_ready = status == DAK_NET_FIREWALL_OK;
    return status;
}

dak_net_firewall *dak_net_firewall_system_get(void) {
    return system_ready != 0 ? &system_firewall : NULL;
}
