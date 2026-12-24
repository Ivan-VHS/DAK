#include "dak/deployment/device_target_profile.h"

#include <stddef.h>
#include <string.h>

static int is_browser_platform(const char *platform)
{
    return strcmp(platform, "browser") == 0 ||
           strcmp(platform, "ios-browser") == 0 ||
           strcmp(platform, "android-browser") == 0 ||
           strcmp(platform, "desktop-browser") == 0;
}

dak_device_target_status_v1 dak_device_target_profile_validate_v1(
    const char *target_id,
    const char *platform,
    const char *architecture,
    uint32_t api_level
)
{
    if (target_id == NULL || platform == NULL || architecture == NULL ||
        target_id[0] == '\0' || platform[0] == '\0' || architecture[0] == '\0') {
        return DAK_DEVICE_TARGET_INVALID_ARGUMENT;
    }

    if (strcmp(target_id, "dak-stage1-iso") == 0) {
        if (strcmp(platform, "pc") == 0 &&
            strcmp(architecture, "x86_64") == 0 &&
            api_level == UINT32_C(0)) {
            return DAK_DEVICE_TARGET_OK;
        }
        return DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE;
    }

    if (strcmp(target_id, "dak-anthem-pwa") == 0) {
        if (is_browser_platform(platform) &&
            strcmp(architecture, "any") == 0 &&
            api_level == UINT32_C(0)) {
            return DAK_DEVICE_TARGET_OK;
        }
        return DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE;
    }

    if (strcmp(target_id, "dak-anthem-android") == 0) {
        if (strcmp(platform, "android") == 0 &&
            (strcmp(architecture, "arm64-v8a") == 0 ||
             strcmp(architecture, "x86_64") == 0) &&
            api_level >= UINT32_C(26)) {
            return DAK_DEVICE_TARGET_OK;
        }
        return DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE;
    }

    return DAK_DEVICE_TARGET_UNKNOWN_ID;
}
