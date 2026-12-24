#include "dak/deployment/device_target_profile.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_pc_iso_profile(void)
{
    CHECK(dak_device_target_profile_validate_v1(
        "dak-stage1-iso", "pc", "x86_64", 0u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-stage1-iso", "pc", "arm64", 0u
    ) == DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-stage1-iso", "android", "x86_64", 0u
    ) == DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE);
    return 1;
}

static int test_pwa_browser_profiles(void)
{
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-pwa", "ios-browser", "any", 0u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-pwa", "android-browser", "any", 0u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-pwa", "desktop-browser", "any", 0u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-pwa", "ios", "arm64", 0u
    ) == DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE);
    return 1;
}

static int test_android_api_and_abi_profiles(void)
{
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-android", "android", "arm64-v8a", 26u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-android", "android", "x86_64", 35u
    ) == DAK_DEVICE_TARGET_OK);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-android", "android", "arm64-v8a", 25u
    ) == DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-anthem-android", "android", "armeabi-v7a", 35u
    ) == DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE);
    return 1;
}

static int test_invalid_inputs_and_unknown_ids(void)
{
    CHECK(dak_device_target_profile_validate_v1(
        NULL, "pc", "x86_64", 0u
    ) == DAK_DEVICE_TARGET_INVALID_ARGUMENT);
    CHECK(dak_device_target_profile_validate_v1(
        "dak-stage1-iso", "", "x86_64", 0u
    ) == DAK_DEVICE_TARGET_INVALID_ARGUMENT);
    CHECK(dak_device_target_profile_validate_v1(
        "unknown-target", "pc", "x86_64", 0u
    ) == DAK_DEVICE_TARGET_UNKNOWN_ID);
    return 1;
}

int main(void)
{
    CHECK(test_pc_iso_profile());
    CHECK(test_pwa_browser_profiles());
    CHECK(test_android_api_and_abi_profiles());
    CHECK(test_invalid_inputs_and_unknown_ids());
    puts("DAK device target profile contracts: PASS");
    return 0;
}
