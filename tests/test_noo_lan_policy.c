#include "noo_lan_policy.h"

#include <assert.h>
#include <stdio.h>

static struct dak_noo_lan_config local_config(void)
{
    const struct dak_noo_lan_config config = {
        DAK_NOO_LAN_POLICY_ABI_V1,
        DAK_NOO_LAN_MODE_LOCAL_ONLY,
        false,
        false
    };
    return config;
}

static struct dak_noo_lan_request request_for(
    enum dak_noo_lan_destination_scope scope,
    enum dak_noo_lan_transport transport)
{
    const struct dak_noo_lan_request request = {
        scope,
        transport,
        true,
        false,
        false,
        false,
        false,
        false
    };
    return request;
}

int main(void)
{
    struct dak_noo_lan_config config = local_config();
    struct dak_noo_lan_request request =
        request_for(DAK_NOO_LAN_SCOPE_LOOPBACK, DAK_NOO_LAN_TRANSPORT_TCP);

    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_ALLOW_LOOPBACK);

    request.capability_granted = false;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_CAPABILITY);

    request = request_for(DAK_NOO_LAN_SCOPE_WAN, DAK_NOO_LAN_TRANSPORT_TCP);
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_WAN);

    request = request_for(DAK_NOO_LAN_SCOPE_WAN, DAK_NOO_LAN_TRANSPORT_DOH);
    request.resolver_external = true;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_EXTERNAL_DNS);

    request = request_for(DAK_NOO_LAN_SCOPE_UNKNOWN, DAK_NOO_LAN_TRANSPORT_OTHER);
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_UNKNOWN_SCOPE);

    request = request_for(DAK_NOO_LAN_SCOPE_LAN, DAK_NOO_LAN_TRANSPORT_TCP);
    request.peer_paired = true;
    request.peer_authenticated = true;
    request.user_consent = true;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_LAN_DISABLED);

    config.mode = DAK_NOO_LAN_MODE_PAIRED_MESH;
    config.lan_access_enabled = true;
    config.discovery_enabled = true;

    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_ALLOW_PAIRED_LAN);

    request.peer_authenticated = false;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_UNAUTHENTICATED_PEER);

    request.peer_authenticated = true;
    request.user_consent = false;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_USER_CONSENT);

    request.user_consent = true;
    request.peer_paired = false;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_UNPAIRED_PEER);

    request = request_for(DAK_NOO_LAN_SCOPE_MULTICAST, DAK_NOO_LAN_TRANSPORT_UDP);
    request.multicast_group_approved = true;
    request.user_consent = true;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_ALLOW_DISCOVERY);

    request.multicast_group_approved = false;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_DISCOVERY);

    config.mode = DAK_NOO_LAN_MODE_AIR_GAP;
    config.lan_access_enabled = false;
    config.discovery_enabled = false;
    request = request_for(DAK_NOO_LAN_SCOPE_LAN, DAK_NOO_LAN_TRANSPORT_TCP);
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DENY_AIR_GAP);

    request = request_for(DAK_NOO_LAN_SCOPE_LOOPBACK, DAK_NOO_LAN_TRANSPORT_TCP);
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_ALLOW_LOOPBACK);

    config.mode = DAK_NOO_LAN_MODE_CONNECTED;
    request = request_for(DAK_NOO_LAN_SCOPE_WAN, DAK_NOO_LAN_TRANSPORT_TCP);
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_DEFER_CONNECTED_POLICY);

    config.abi_version = 99U;
    assert(dak_noo_lan_decide(&config, &request) ==
           DAK_NOO_LAN_DECISION_INVALID);

    config = local_config();
    assert(dak_noo_lan_cloud_decide(&config, false, true) ==
           DAK_NOO_LAN_CLOUD_DENY_NO_CONSENT);
    assert(dak_noo_lan_cloud_decide(&config, true, false) ==
           DAK_NOO_LAN_CLOUD_DENY_NO_DURABLE_OUTBOX);
    assert(dak_noo_lan_cloud_decide(&config, true, true) ==
           DAK_NOO_LAN_CLOUD_QUEUE_LOCAL);

    config.mode = DAK_NOO_LAN_MODE_CONNECTED;
    assert(dak_noo_lan_cloud_decide(&config, true, false) ==
           DAK_NOO_LAN_CLOUD_DEFER_CONNECTED_POLICY);

    puts("NOO LAN policy contracts passed.");
    return 0;
}
