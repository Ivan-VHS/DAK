#ifndef DAK_NET_FIREWALL_SYSTEM_H
#define DAK_NET_FIREWALL_SYSTEM_H

#include "firewall.h"
#include "firewall_control.h"
#include "capability_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NET_FIREWALL_SYSTEM_OBJECT_ID UINT64_C(0x44414b4657504f4c)
#define DAK_NET_FIREWALL_SYSTEM_OBJECT_GENERATION UINT64_C(1)
#define DAK_NET_FIREWALL_SYSTEM_SERVICE_ID UINT64_C(0x44414b4e45544657)
#define DAK_NET_FIREWALL_SYSTEM_SERVICE_GENERATION UINT64_C(1)
#define DAK_NET_FIREWALL_SYSTEM_OPERATION_QUOTA UINT64_C(256)

/* Boot-owned singleton policy table. It does not imply an active NIC datapath. */
dak_net_firewall_status dak_net_firewall_system_init(void);
dak_net_firewall *dak_net_firewall_system_get(void);

/*
 * Issues a kernel-owned DAK_RESOURCE_NETWORK capability to the reserved
 * network-policy service principal. It is not a user-facing or IPC identity.
 */
dak_net_firewall_control_status dak_net_firewall_system_control_init(
    dak_capability_ledger *ledger,
    dak_capability_principal kernel_authority,
    uint64_t now);

/* Internal service calls consume one CONTROL operation in the capability ledger. */
dak_net_firewall_control_status dak_net_firewall_system_delegate_control(
    dak_capability_principal authenticated_child,
    uint64_t operation_quota,
    uint64_t expires_at,
    uint64_t now,
    dak_capability_handle *out_child_capability);

dak_net_firewall_control_status dak_net_firewall_system_add_rule(
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now);
dak_net_firewall_control_status dak_net_firewall_system_remove_rule(
    const dak_net_firewall_rule_v1 *rule,
    uint64_t now);

#ifdef __cplusplus
}
#endif

#endif
