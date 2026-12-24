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


dak_net_firewall_control_status dak_net_firewall_control_delegate(
    dak_net_firewall_control *control,
    dak_capability_principal authenticated_child,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t now,
    dak_capability_handle *out_child_capability) {
    dak_capability_view view;
    dak_capability_grant child_grant = {0};
    dak_capability_status status;
    dak_net_firewall_control_status snapshot_status;

    if (out_child_capability == NULL || authenticated_child.id == 0u ||
        authenticated_child.generation == 0u || operation_quota == 0u ||
        expires_at <= now) return DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT;
    out_child_capability->slot = DAK_CAPABILITY_INVALID_SLOT;
    out_child_capability->generation = 0u;

    snapshot_status = capability_snapshot(control, &view);
    if (snapshot_status != DAK_NET_FIREWALL_CONTROL_OK) return snapshot_status;
    if ((view.grant.rights & DAK_CAP_DELEGATE) == 0u ||
        operation_quota > view.operations_remaining ||
        expires_at > view.grant.expires_at)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;

    child_grant.resource_type = view.grant.resource_type;
    child_grant.object_id = view.grant.object_id;
    child_grant.object_generation = view.grant.object_generation;
    child_grant.rights = DAK_CAP_CONTROL | DAK_CAP_OBSERVE;
    child_grant.range_begin = view.grant.range_begin;
    child_grant.range_end = view.grant.range_end;
    child_grant.byte_quota = 0u;
    child_grant.operation_quota = operation_quota;
    child_grant.expires_at = expires_at;

    status = dak_capability_delegate(
        control->ledger,
        control->capability,
        control->caller,
        authenticated_child,
        &child_grant,
        now,
        out_child_capability);
    if (status == DAK_CAPABILITY_OK) return DAK_NET_FIREWALL_CONTROL_OK;
    if (status == DAK_CAPABILITY_ACCESS_DENIED ||
        status == DAK_CAPABILITY_EXPIRED ||
        status == DAK_CAPABILITY_STALE_HANDLE ||
        status == DAK_CAPABILITY_RESOURCE_MISMATCH ||
        status == DAK_CAPABILITY_SCOPE_MISMATCH)
        return DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED;
    return DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE;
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
