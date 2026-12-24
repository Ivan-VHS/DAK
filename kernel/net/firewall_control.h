#ifndef DAK_NET_FIREWALL_CONTROL_H
#define DAK_NET_FIREWALL_CONTROL_H

#include "firewall.h"
#include "capability_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NET_FIREWALL_CONTROL_ABI_V1 1u

typedef enum dak_net_firewall_control_status {
    DAK_NET_FIREWALL_CONTROL_OK = 0,
    DAK_NET_FIREWALL_CONTROL_INVALID_ARGUMENT = -1,
    DAK_NET_FIREWALL_CONTROL_UNAUTHORIZED = -2,
    DAK_NET_FIREWALL_CONTROL_POLICY_REJECTED = -3,
    DAK_NET_FIREWALL_CONTROL_LEDGER_FAILURE = -4,
    DAK_NET_FIREWALL_CONTROL_ROLLBACK_FAILED = -5
} dak_net_firewall_control_status;

typedef struct dak_net_firewall_control {
    uint32_t abi_version;
    uint32_t struct_size;
    dak_net_firewall *firewall;
    dak_capability_ledger *ledger;
    dak_capability_handle capability;
    dak_capability_principal caller;
    uint64_t object_id;
    uint64_t object_generation;
    uint64_t range_begin;
} dak_net_firewall_control;

/*
 * The broker supplies the authenticated caller principal and a process-owned
 * capability handle. User-provided principal IDs or raw ledger handles must
 * never be trusted as IPC identity.
 */
dak_net_firewall_control_status dak_net_firewall_control_init(
    dak_net_firewall_control *control,
    dak_net_firewall *firewall,
    dak_capability_ledger *ledger,
    dak_capability_handle capability,
    dak_capability_principal authenticated_caller,
    uint64_t object_id,
    uint64_t object_generation
);

/*
 * These operations consume one DAK_CAP_CONTROL operation from the granted
 * DAK_RESOURCE_NETWORK capability. The broker serializes calls for one policy.
 * The time argument is the kernel monotonic capability clock, not user input.
 */
/*
 * Only a kernel broker with an authenticated process principal may delegate
 * a narrower process-owned capability. The returned handle remains kernel
 * metadata and must be installed in that process's handle table by the broker.
 */
dak_net_firewall_control_status dak_net_firewall_control_delegate(
    dak_net_firewall_control *control,
    dak_capability_principal authenticated_child,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t now,
    dak_capability_handle *out_child_capability);

dak_net_firewall_control_status dak_net_firewall_control_add(
    dak_net_firewall_control *control,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now);
dak_net_firewall_control_status dak_net_firewall_control_remove(
    dak_net_firewall_control *control,
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now);

const char *dak_net_firewall_control_status_name(
    dak_net_firewall_control_status status);

#ifdef __cplusplus
}
#endif

#endif
