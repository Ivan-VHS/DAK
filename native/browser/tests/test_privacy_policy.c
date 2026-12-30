#include "privacy_policy.h"

#include <stdio.h>
#include <stdlib.h>

static int checks = 0;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    dak_vanta_request_context request = {
        "https", "google-analytics.com", "news.example", true
    };

    check(dak_vanta_host_is_known_tracker("www.google-analytics.com"),
          "tracker subdomains are recognized");
    check(!dak_vanta_host_is_known_tracker("notgoogle-analytics.com"),
          "suffix lookalikes are not trackers");
    check(dak_vanta_host_is_local("localhost"), "localhost is local");
    check(dak_vanta_host_is_local("printer.local"), ".local names are local");
    check(!dak_vanta_host_is_local("example.com"), "public host is not local");

    check(dak_vanta_request_policy_decide(&request) == DAK_VANTA_REQUEST_BLOCK_TRACKER,
          "third-party known tracker is blocked");

    request.first_party_host = "google-analytics.com";
    check(dak_vanta_request_policy_decide(&request) == DAK_VANTA_REQUEST_ALLOW,
          "first-party visit is not blocked as a tracker");

    request.first_party_host = "news.example";
    request.tracker_protection_enabled = false;
    check(dak_vanta_request_policy_decide(&request) == DAK_VANTA_REQUEST_ALLOW,
          "user can disable tracker blocking");

    request.tracker_protection_enabled = true;
    request.scheme = "http";
    request.request_host = "example.com";
    check(dak_vanta_request_policy_decide(&request) == DAK_VANTA_REQUEST_UPGRADE_HTTPS,
          "public HTTP request is upgraded");

    request.request_host = "localhost";
    check(dak_vanta_request_policy_decide(&request) == DAK_VANTA_REQUEST_ALLOW,
          "local HTTP development endpoints are not rewritten");

    check(dak_vanta_request_policy_decide(NULL) == DAK_VANTA_REQUEST_ALLOW,
          "invalid context fails open without dereference");

    printf("VANTA request policy: %d checks passed.\n", checks);
    return EXIT_SUCCESS;
}
