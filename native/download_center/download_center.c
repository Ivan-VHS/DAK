#include "dak/download_center.h"
#include <stddef.h>

static bool valid_request(const dak_download_request *request)
{
    if (request == NULL) return false;
    if (request->artifact < DAK_DOWNLOAD_ARTIFACT_DAK_ISO ||
        request->artifact > DAK_DOWNLOAD_ARTIFACT_ANTHEM_PWA) return false;
    if (request->device < DAK_DOWNLOAD_DEVICE_UNKNOWN ||
        request->device > DAK_DOWNLOAD_DEVICE_OTHER) return false;
    if (request->architecture < DAK_DOWNLOAD_ARCH_UNKNOWN ||
        request->architecture > DAK_DOWNLOAD_ARCH_OTHER) return false;
    return true;
}

dak_download_decision dak_download_evaluate(const dak_download_request *request)
{
    if (!valid_request(request)) return DAK_DOWNLOAD_DENY_INVALID_REQUEST;
    if (!request->published) return DAK_DOWNLOAD_DENY_NOT_PUBLISHED;

    if (request->artifact == DAK_DOWNLOAD_ARTIFACT_ANTHEM_PWA) {
        return request->browser_available
            ? DAK_DOWNLOAD_ALLOW
            : DAK_DOWNLOAD_DENY_BROWSER_UNAVAILABLE;
    }
    if (!request->checksum_verified) return DAK_DOWNLOAD_DENY_NO_CHECKSUM;

    switch (request->artifact) {
    case DAK_DOWNLOAD_ARTIFACT_DAK_ISO:
        if (request->device != DAK_DOWNLOAD_DEVICE_DESKTOP)
            return DAK_DOWNLOAD_DENY_DEVICE_MISMATCH;
        if (request->architecture != DAK_DOWNLOAD_ARCH_X86_64)
            return DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH;
        return DAK_DOWNLOAD_ALLOW;
    case DAK_DOWNLOAD_ARTIFACT_ANTHEM_APK:
        if (request->device != DAK_DOWNLOAD_DEVICE_ANDROID)
            return DAK_DOWNLOAD_DENY_DEVICE_MISMATCH;
        if (request->architecture != DAK_DOWNLOAD_ARCH_ARM64 &&
            request->architecture != DAK_DOWNLOAD_ARCH_X86_64)
            return DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH;
        if (!request->signature_verified) return DAK_DOWNLOAD_DENY_NO_SIGNATURE;
        return DAK_DOWNLOAD_ALLOW;
    default:
        return DAK_DOWNLOAD_DENY_INVALID_REQUEST;
    }
}

const char *dak_download_decision_name(dak_download_decision decision)
{
    switch (decision) {
    case DAK_DOWNLOAD_ALLOW: return "allow-download";
    case DAK_DOWNLOAD_DENY_INVALID_REQUEST: return "deny-invalid-request";
    case DAK_DOWNLOAD_DENY_NOT_PUBLISHED: return "deny-not-published";
    case DAK_DOWNLOAD_DENY_NO_CHECKSUM: return "deny-no-checksum";
    case DAK_DOWNLOAD_DENY_NO_SIGNATURE: return "deny-no-signature";
    case DAK_DOWNLOAD_DENY_DEVICE_MISMATCH: return "deny-device-mismatch";
    case DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH: return "deny-architecture-mismatch";
    case DAK_DOWNLOAD_DENY_BROWSER_UNAVAILABLE: return "deny-browser-unavailable";
    default: return "deny-unknown-decision";
    }
}
