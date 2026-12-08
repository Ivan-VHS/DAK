#include "noo_lan_policy.h"

static bool config_valid(const struct dak_noo_lan_config *config)
{
    if (config == NULL || config->abi_version != DAK_NOO_LAN_POLICY_ABI_V1) {
        return false;
    }

    switch (config->mode) {
    case DAK_NOO_LAN_MODE_CONNECTED:
    case DAK_NOO_LAN_MODE_LOCAL_ONLY:
    case DAK_NOO_LAN_MODE_AIR_GAP:
        return !config->lan_access_enabled && !config->discovery_enabled;
    case DAK_NOO_LAN_MODE_PAIRED_MESH:
        return config->lan_access_enabled;
    default:
        return false;
    }
}

static bool request_valid(const struct dak_noo_lan_request *request)
{
    if (request == NULL) {
        return false;
    }

    if ((unsigned int)request->destination_scope >
        (unsigned int)DAK_NOO_LAN_SCOPE_MULTICAST) {
        return false;
    }

    if ((unsigned int)request->transport >
        (unsigned int)DAK_NOO_LAN_TRANSPORT_QUIC) {
        return false;
    }

    return true;
}

static bool is_dns_transport(enum dak_noo_lan_transport transport)
{
    return transport == DAK_NOO_LAN_TRANSPORT_DNS ||
           transport == DAK_NOO_LAN_TRANSPORT_DOT ||
           transport == DAK_NOO_LAN_TRANSPORT_DOH;
}

enum dak_noo_lan_decision dak_noo_lan_decide(
    const struct dak_noo_lan_config *config,
    const struct dak_noo_lan_request *request)
{
    if (!config_valid(config) || !request_valid(request)) {
        return DAK_NOO_LAN_DECISION_INVALID;
    }

    if (config->mode == DAK_NOO_LAN_MODE_CONNECTED) {
        return DAK_NOO_LAN_DECISION_DEFER_CONNECTED_POLICY;
    }

    if (request->resolver_external && is_dns_transport(request->transport)) {
        return DAK_NOO_LAN_DECISION_DENY_EXTERNAL_DNS;
    }

    if (request->destination_scope == DAK_NOO_LAN_SCOPE_UNKNOWN) {
        return DAK_NOO_LAN_DECISION_DENY_UNKNOWN_SCOPE;
    }

    if (request->destination_scope == DAK_NOO_LAN_SCOPE_WAN) {
        return DAK_NOO_LAN_DECISION_DENY_WAN;
    }

    if (request->destination_scope == DAK_NOO_LAN_SCOPE_LOOPBACK) {
        return request->capability_granted
            ? DAK_NOO_LAN_DECISION_ALLOW_LOOPBACK
            : DAK_NOO_LAN_DECISION_DENY_CAPABILITY;
    }

    if (config->mode == DAK_NOO_LAN_MODE_AIR_GAP) {
        return DAK_NOO_LAN_DECISION_DENY_AIR_GAP;
    }

    if (request->destination_scope == DAK_NOO_LAN_SCOPE_MULTICAST) {
        if (config->mode != DAK_NOO_LAN_MODE_PAIRED_MESH ||
            !config->discovery_enabled ||
            !request->multicast_group_approved) {
            return DAK_NOO_LAN_DECISION_DENY_DISCOVERY;
        }
        if (!request->capability_granted) {
            return DAK_NOO_LAN_DECISION_DENY_CAPABILITY;
        }
        if (!request->user_consent) {
            return DAK_NOO_LAN_DECISION_DENY_USER_CONSENT;
        }
        return DAK_NOO_LAN_DECISION_ALLOW_DISCOVERY;
    }

    if (request->destination_scope == DAK_NOO_LAN_SCOPE_LAN) {
        if (config->mode != DAK_NOO_LAN_MODE_PAIRED_MESH ||
            !config->lan_access_enabled) {
            return DAK_NOO_LAN_DECISION_DENY_LAN_DISABLED;
        }
        if (!request->capability_granted) {
            return DAK_NOO_LAN_DECISION_DENY_CAPABILITY;
        }
        if (!request->peer_paired) {
            return DAK_NOO_LAN_DECISION_DENY_UNPAIRED_PEER;
        }
        if (!request->peer_authenticated) {
            return DAK_NOO_LAN_DECISION_DENY_UNAUTHENTICATED_PEER;
        }
        if (!request->user_consent) {
            return DAK_NOO_LAN_DECISION_DENY_USER_CONSENT;
        }
        return DAK_NOO_LAN_DECISION_ALLOW_PAIRED_LAN;
    }

    return DAK_NOO_LAN_DECISION_INVALID;
}

enum dak_noo_lan_cloud_decision dak_noo_lan_cloud_decide(
    const struct dak_noo_lan_config *config,
    bool user_requested_sync,
    bool durable_encrypted_outbox)
{
    if (!config_valid(config)) {
        return DAK_NOO_LAN_CLOUD_INVALID;
    }

    if (config->mode == DAK_NOO_LAN_MODE_CONNECTED) {
        return DAK_NOO_LAN_CLOUD_DEFER_CONNECTED_POLICY;
    }

    if (!user_requested_sync) {
        return DAK_NOO_LAN_CLOUD_DENY_NO_CONSENT;
    }

    if (!durable_encrypted_outbox) {
        return DAK_NOO_LAN_CLOUD_DENY_NO_DURABLE_OUTBOX;
    }

    return DAK_NOO_LAN_CLOUD_QUEUE_LOCAL;
}
