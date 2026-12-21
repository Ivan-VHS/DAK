#ifndef DAK_NOO_LAN_POLICY_H
#define DAK_NOO_LAN_POLICY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NOO_LAN_POLICY_ABI_V1 UINT32_C(1)

enum dak_noo_lan_mode {
    DAK_NOO_LAN_MODE_CONNECTED = 0,
    DAK_NOO_LAN_MODE_LOCAL_ONLY = 1,
    DAK_NOO_LAN_MODE_PAIRED_MESH = 2,
    DAK_NOO_LAN_MODE_AIR_GAP = 3
};

enum dak_noo_lan_destination_scope {
    DAK_NOO_LAN_SCOPE_UNKNOWN = 0,
    DAK_NOO_LAN_SCOPE_LOOPBACK = 1,
    DAK_NOO_LAN_SCOPE_LAN = 2,
    DAK_NOO_LAN_SCOPE_WAN = 3,
    DAK_NOO_LAN_SCOPE_MULTICAST = 4
};

enum dak_noo_lan_transport {
    DAK_NOO_LAN_TRANSPORT_OTHER = 0,
    DAK_NOO_LAN_TRANSPORT_TCP = 1,
    DAK_NOO_LAN_TRANSPORT_UDP = 2,
    DAK_NOO_LAN_TRANSPORT_DNS = 3,
    DAK_NOO_LAN_TRANSPORT_DOT = 4,
    DAK_NOO_LAN_TRANSPORT_DOH = 5,
    DAK_NOO_LAN_TRANSPORT_QUIC = 6
};

enum dak_noo_lan_decision {
    DAK_NOO_LAN_DECISION_INVALID = 0,
    DAK_NOO_LAN_DECISION_DEFER_CONNECTED_POLICY = 1,
    DAK_NOO_LAN_DECISION_ALLOW_LOOPBACK = 2,
    DAK_NOO_LAN_DECISION_ALLOW_PAIRED_LAN = 3,
    DAK_NOO_LAN_DECISION_ALLOW_DISCOVERY = 4,
    DAK_NOO_LAN_DECISION_DENY_CAPABILITY = 5,
    DAK_NOO_LAN_DECISION_DENY_UNKNOWN_SCOPE = 6,
    DAK_NOO_LAN_DECISION_DENY_WAN = 7,
    DAK_NOO_LAN_DECISION_DENY_EXTERNAL_DNS = 8,
    DAK_NOO_LAN_DECISION_DENY_LAN_DISABLED = 9,
    DAK_NOO_LAN_DECISION_DENY_UNPAIRED_PEER = 10,
    DAK_NOO_LAN_DECISION_DENY_UNAUTHENTICATED_PEER = 11,
    DAK_NOO_LAN_DECISION_DENY_USER_CONSENT = 12,
    DAK_NOO_LAN_DECISION_DENY_DISCOVERY = 13,
    DAK_NOO_LAN_DECISION_DENY_AIR_GAP = 14
};

enum dak_noo_lan_cloud_decision {
    DAK_NOO_LAN_CLOUD_INVALID = 0,
    DAK_NOO_LAN_CLOUD_DEFER_CONNECTED_POLICY = 1,
    DAK_NOO_LAN_CLOUD_QUEUE_LOCAL = 2,
    DAK_NOO_LAN_CLOUD_DENY_NO_CONSENT = 3,
    DAK_NOO_LAN_CLOUD_DENY_NO_DURABLE_OUTBOX = 4
};

struct dak_noo_lan_config {
    uint32_t abi_version;
    enum dak_noo_lan_mode mode;
    bool lan_access_enabled;
    bool discovery_enabled;
};

struct dak_noo_lan_request {
    enum dak_noo_lan_destination_scope destination_scope;
    enum dak_noo_lan_transport transport;
    bool capability_granted;
    bool peer_paired;
    bool peer_authenticated;
    bool user_consent;
    bool multicast_group_approved;
    bool resolver_external;
};

/*
 * Pure policy evaluation only. The caller must classify the destination using
 * trusted kernel route/interface metadata and must enforce the returned
 * decision in the native network path. This function does not open sockets,
 * change routes, disable radios, or install firewall rules.
 */
enum dak_noo_lan_decision dak_noo_lan_decide(
    const struct dak_noo_lan_config *config,
    const struct dak_noo_lan_request *request
);

/*
 * A cloud-bound operation is never sent while an offline profile is active.
 * It may be queued only when the user requested the later sync and a durable,
 * encrypted local outbox is available.
 */
enum dak_noo_lan_cloud_decision dak_noo_lan_cloud_decide(
    const struct dak_noo_lan_config *config,
    bool user_requested_sync,
    bool durable_encrypted_outbox
);

#ifdef __cplusplus
}
#endif

#endif
