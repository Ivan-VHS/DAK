#include "firewall_control.h"

static dak_net_firewall_control_status capability_snapshot(
    dak_net_firewall_control *control,
    dak_capability_view *view) {
    if (control == NULL || view == NULL ||
        control->abi_version != DAK_NET_FIREWALL_CONTROL_ABI_V1 ||
        control->struct_size != (uint32_t)sizeof(*control) ||
        control->firewall == NULL || control->ledger == NULL ||
        control->object_id == 0u || control->object_generation == 0u)
        return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;

    if (dak_net_firewall_validate(control->firewall) != DAK_NET_FIREWALL_OK)
        return DAK_NET_FIREWALL_CONTROL_POLICY_REJECTED;

    if (dak_capability_query(control->ledger, control->capability,
            control->caller, view) != DAK_CAPABILITY_OK)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;

    if (view->grant.resource_type != (uint32_t)DAK_RESOURCE_NETWORK ||
        view->grant.object_id != control->object_id ||
        view->grant.object_generation != control->object_generation ||
        (view->grant.rights & DAK_CAP_CONTROL) == 0u)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;

    return DAK_NET_FIREWALL_CONTROL_OK;
}

static dak_net_firewall_control_status reserve_operation(
    dak_net_firewall_control *control,
    const dak_capability_view *view,
    uint64_t now,
    dak_capability_ticket *ticket) {
    const dak_capability_status status = dak_capability_reserve(
        control->ledger,
        control->capability,
        control->caller,
        DAK_CAP_CONTROL,
        (uint32_t)DAK_RESOURCE_NETWORK,
        control->object_id,
        control->object_generation,
        view->grant.range_begin,
        0u,
        view->next_sequence,
        now,
        ticket
    );
    if (status == DAK_CAPABILITY_OK) return DAK_NET_FIREWALL_CONTROL_OK;
    if (status == DAK_CAPABILITY_ACCESS_DENIED ||
        status == DAK_CAPABILITY_EXPIRED ||
        status == DAK_CAPABILITY_STALE_HANDLE ||
        status == DAK_CAPABILITY_EPOCH_MISMATCH ||
        status == DAK_CAPABILITY_RESOURCE_MISMATCH ||
        status == DAK_CAPABILITY_SCOPE_MISMATCH)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    return DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
}

static dak_net_firewall_control_status abort_operation(
    dak_net_firewall_control *control,
    dak_capability_ticket ticket) {
    return dak_capability_abort(control->ledger, ticket, control->caller) ==
        DAK_CAPABILITY_OK ?
        DAK_NET_FIREWALL_CONTROL_OK :
        DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
}

static dak_net_firewall_control_status commit_operation(
    dak_net_firewall_control *control,
    dak_capability_ticket ticket) {
    return dak_capability_commit(control->ledger, ticket, control->caller, 0u) ==
        DAK_CAPABILITY_OK ?
        DAK_NET_FIREWALL_CONTROL_OK :
        DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
}

dak_net_firewall_control_status dak_net_firewall_control_init(
    dak_net_firewall_control *control,
    dak_net_firewall *firewall,
    dak_capability_ledger *ledger,
    dak_capability_handle capability,
    dak_capability_principal authenticated_caller,
    uint64_t object_id,
    uint64_t object_generation) {
    dak_capability_view view;
    if (control == NULL || firewall == NULL || ledger == NULL ||
        authenticated_caller.id == 0u || authenticated_caller.generation == 0u ||
        object_id == 0u || object_generation == 0u)
        return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;

    control->abi_version = DAK_NET_FIREWALL_CONTROL_ABI_V1;
    control->struct_size = (uint32_t)sizeof(*control);
    control->firewall = firewall;
    control->ledger = ledger;
    control->capability = capability;
    control->caller = authenticated_caller;
    control->object_id = object_id;
    control->object_generation = object_generation;
    control->range_begin = 0u;

    if (capability_snapshot(control, &view) != DAK_NET_FIREWALL_CONTROL_OK) {
        control->firewall = NULL;
        control->ledger = NULL;
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    }
    control->range_begin = view.grant.range_begin;
    return DAK_NET_FIREWALL_CONTROL_OK;
}

dak_net_firewall_control_status dak_net_firewall_control_add(
    dak_net_firewall_control *control,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now) {
    dak_capability_view view;
    dak_capability_ticket ticket = {0};
    dak_net_firewall_control_status status;

    if (rule == NULL) return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;
    status = capability_snapshot(control, &view);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) return status;
    status = reserve_operation(control, &view, now, &ticket);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) return status;

    if (dak_net_firewall_add(control->firewall, rule) != DAK_NET_FIREWALL_OK) {
        (void)abort_operation(control, ticket);
        return DAK_NET_FIREWALL_CONTROL_POLICY_REJECTED;
    }

    status = commit_operation(control, ticket);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) {
        if (dak_net_firewall_remove(control->firewall, rule) != DAK_NET_FIREWALL_OK)
            return DAK_NET_FIREWALL_CONTROL_ROLLBACK_FAILED;
        return DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
    }
    return DAK_NET_FIREWALL_CONTROL_OK;
}

dak_net_firewall_control_status dak_net_firewall_control_remove(
    dak_net_firewall_control *control,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now) {
    dak_capability_view view;
    dak_capability_ticket ticket = {0};
    dak_net_firewall_control_status status;

    if (rule == NULL) return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;
    status = capability_snapshot(control, &view);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) return status;
    status = reserve_operation(control, &view, now, &ticket);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) return status;

    if (dak_net_firewall_remove(control->firewall, rule) != DAK_NET_FIREWALL_OK) {
        (void)abort_operation(control, ticket);
        return DAK_NET_FIREWALL_CONTROL_POLICY_REJECTED;
    }

    status = commit_operation(control, ticket);
    if (status != DAK_NET_FIREWALL_CONTROL_OK) {
        if (dak_net_firewall_add(control->firewall, rule) != DAK_NET_FIREWALL_OK)
            return DAK_NET_FIREWALL_CONTROL_ROLLBACK_FAILED;
        return DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
    }
    return DAK_NET_FIREWALL_CONTROL_OK;
}

const char *dak_net_firewall_control_status_name(
    dak_net_firewall_control_status status) {
    switch (status) {
        case DAK_NET_FIREWALL_CONTROL_OK: return "ok";
        case DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT: return "invalid argument";
        case DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED: return "unauthorized";
        case DAK_NET_FIREWALL_CONTROL_POLICY_REJECTED: return "policy rejected";
        case DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE: return "capability ledger failure";
        case DAK_NET_FIREWALL_CONTROL_ROLLBACK_FAILED: return "rollback failed";
        default: return "unknown firewall control status";
    }
}
