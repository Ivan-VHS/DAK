#ifndef DAK_VANTA_PRIVACY_POLICY_H
#define DAK_VANTA_PRIVACY_POLICY_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_vanta_request_decision {
    DAK_VANTA_REQUEST_ALLOW = 0,
    DAK_VANTA_REQUEST_BLOCK_TRACKER = 1,
    DAK_VANTA_REQUEST_UPGRADE_HTTPS = 2
} dak_vanta_request_decision;

typedef struct dak_vanta_request_context {
    const char *scheme;
    const char *request_host;
    const char *first_party_host;
    bool tracker_protection_enabled;
} dak_vanta_request_context;

/* Pure policy: no DNS, sockets, persistence, telemetry or host access. */
dak_vanta_request_decision dak_vanta_request_policy_decide(
    const dak_vanta_request_context *context);

bool dak_vanta_host_is_known_tracker(const char *host);
bool dak_vanta_host_is_local(const char *host);

#ifdef __cplusplus
}
#endif

#endif
