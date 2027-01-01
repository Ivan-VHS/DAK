#include "privacy_policy.h"

#include <stddef.h>
#include <string.h>

static const char *const tracker_hosts[] = {
    "doubleclick.net",
    "googletagmanager.com",
    "google-analytics.com",
    "adservice.google.com",
    "connect.facebook.net",
    "facebook.net",
    "hotjar.com",
    "mixpanel.com",
    "segment.io",
    "amplitude.com",
    "clarity.ms"
};

static unsigned char ascii_lower(unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z')
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    return value;
}

static bool ascii_equal(const char *left, const char *right)
{
    if (left == NULL || right == NULL)
        return false;

    while (*left != '\0' && *right != '\0') {
        if (ascii_lower((unsigned char)*left) != ascii_lower((unsigned char)*right))
            return false;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static bool host_matches_domain(const char *host, const char *domain)
{
    size_t host_length;
    size_t domain_length;

    if (host == NULL || domain == NULL)
        return false;

    host_length = strlen(host);
    domain_length = strlen(domain);
    if (host_length < domain_length)
        return false;

    if (!ascii_equal(host + host_length - domain_length, domain))
        return false;

    return host_length == domain_length || host[host_length - domain_length - 1] == '.';
}

bool dak_vanta_host_is_known_tracker(const char *host)
{
    size_t index;
    if (host == NULL || host[0] == '\0')
        return false;

    for (index = 0; index < sizeof(tracker_hosts) / sizeof(tracker_hosts[0]); ++index) {
        if (host_matches_domain(host, tracker_hosts[index]))
            return true;
    }
    return false;
}

bool dak_vanta_host_is_local(const char *host)
{
    if (host == NULL || host[0] == '\0')
        return true;

    if (ascii_equal(host, "localhost") || ascii_equal(host, "::1")
        || ascii_equal(host, "127.0.0.1"))
        return true;

    return host_matches_domain(host, "localhost")
        || host_matches_domain(host, "local");
}

dak_vanta_request_decision dak_vanta_request_policy_decide(
    const dak_vanta_request_context *context)
{
    if (context == NULL || context->scheme == NULL || context->request_host == NULL)
        return DAK_VANTA_REQUEST_ALLOW;

    if (context->tracker_protection_enabled
        && dak_vanta_host_is_known_tracker(context->request_host)
        && context->first_party_host != NULL
        && context->first_party_host[0] != '\0'
        && !ascii_equal(context->request_host, context->first_party_host)) {
        return DAK_VANTA_REQUEST_BLOCK_TRACKER;
    }

    if (ascii_equal(context->scheme, "http")
        && !dak_vanta_host_is_local(context->request_host)) {
        return DAK_VANTA_REQUEST_UPGRADE_HTTPS;
    }

    return DAK_VANTA_REQUEST_ALLOW;
}
