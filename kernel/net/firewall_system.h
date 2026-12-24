#ifndef DAK_NET_FIREWALL_SYSTEM_H
#define DAK_NET_FIREWALL_SYSTEM_H

#include "firewall.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Boot-owned singleton policy table. It does not imply an active NIC datapath. */
dak_net_firewall_status dak_net_firewall_system_init(void);
dak_net_firewall *dak_net_firewall_system_get(void);

#ifdef __cplusplus
}
#endif

#endif
