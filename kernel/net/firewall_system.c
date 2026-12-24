#include "firewall_system.h"

static dak_net_firewall system_firewall;
static dak_net_firewall_rule_v1 system_rules[DAK_NET_FIREWALL_MAX_RULES];
static dak_net_firewall_control system_control;
static dak_capability_handle system_capability;
static int system_ready;
static int system_control_ready;

dak_net_firewall_status dak_net_firewall_system_init(void) {
    dak_net_firewall_status status;
    status = dak_net_firewall_init(
        &system_firewall, system_rules, DAK_NET_FIREWALL_MAX_RULES);
    system_ready = status == DAK_NET_FIREWALL_OK;
    system_control_ready = 0;
    return status;
}

dak_net_firewall *dak_net_firewall_system_get(void) {
    return system_ready != 0 ? &system_firewall : NULL;
}

dak_net_firewall_control_status dak_net_firewall_system_control_init(
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    uint64_t now) {
    const dak_capability_principal service_owner = {
        DAK_NET_FIREWALL_SYSTEM_SERVICE_ID,
        DAK_NET_FIREWALL_SYSTEM_SERVICE_GENERATION
    };
    dak_capability_grant grant = {0};
    dak_capability_status issue_status;
    dak_net_firewall_control_status control_status;
    dak_net_firewall *firewall;

    if (system_ready == 0 || ledger == NULL)
        return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;
    firewall = dak_net_firewall_system_get();
    if (firewall == NULL) return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;

    grant.resource_type = (uint32_t)DAK_RESOURCE_NETWORK;
    grant.object_id = DAK_NET_FIREWALL_SYSTEM_OBJECT_ID;
    grant.object_generation = DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION;
    grant.rights = DAK_CAP_CONTROL | DAK_CAP_OBSERVE | DAK_CAP_DELEGATE;
    grant.range_begin = 0u;
    grant.range_end = 1u;
    grant.byte_quota = 0u;
    grant.operation_quota = DAK_NET_FIREWALL_SYSTEM_OPERATION_QUOTA;
    grant.expires_at = UINT64_MAX;

    issue_status = dak_capability_issue_root(
        ledger, kernel_authority, service_owner, &grant, now, &system_capability);
    if (issue_status != DAK_CAPABILITY_OK)
        return DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;

    control_status = dak_net_firewall_control_init(
        &system_control,
        firewall,
        ledger,
        system_capability,
        service_owner,
        DAK_NET_FIREWALL_SYSTEM_OBJECT_ID,
        DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION);
    if (control_status != DAK_NET_FIREWALL_CONTROL_OK) {
        uint32_t revoked_count = 0u;
        (void)dak_capability_revoke_as_authority(
            ledger, kernel_authority, system_capability, now, &revoked_count);
        return control_status;
    }
    system_control_ready = 1;
    return DAK_NET_FIREWALL_CONTROL_OK;
}


dak_net_firewall_control_status dak_net_firewall_system_delegate_control(
    dak_capability_principal authenticated_child,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t now,
    dak_capability_handle *out_child_capability) {
    if (system_control_ready == 0)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    return dak_net_firewall_control_delegate(
        &system_control, authenticated_child, operation_quota,
        expires_at, now, out_child_capability);
}

dak_net_firewall_control_status dak_net_firewall_system_add_rule(
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now) {
    if (system_control_ready == 0)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    return dak_net_firewall_control_add(&system_control, rule, now);
}

dak_net_firewall_control_status dak_net_firewall_system_remove_rule(
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now) {
    if (system_control_ready == 0)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    return dak_net_firewall_control_remove(&system_control, rule, now);
}
