#include <dak/device_delivery.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static dak_device_delivery_request_v1 make_request(
    uint32_t product,
    uint32_t family,
    uint32_t architecture,
    uint32_t firmware,
    uint32_t action,
    uint32_t api,
    uint32_t flags
)
{
    dak_device_delivery_request_v1 request = {
        (uint32_t)sizeof(dak_device_delivery_request_v1),
        DAK_DEVICE_DELIVERY_API_VERSION,
        product,
        family,
        architecture,
        firmware,
        action,
        api,
        flags
    };
    return request;
}

static uint32_t verified_download_flags(void)
{
    return DAK_DELIVERY_FLAG_ARTIFACT_AVAILABLE |
        DAK_DELIVERY_FLAG_SHA256_VERIFIED |
        DAK_DELIVERY_FLAG_USER_CONFIRMED;
}

static void test_dak_desktop_image_is_download_only(void)
{
    dak_device_delivery_request_v1 request = make_request(
        DAK_DELIVERY_PRODUCT_DAK,
        DAK_DELIVERY_FAMILY_DESKTOP_PC,
        DAK_DELIVERY_ARCH_X86_64,
        DAK_DELIVERY_FIRMWARE_UEFI,
        DAK_DELIVERY_ACTION_DOWNLOAD_OS_IMAGE,
        0u,
        verified_download_flags()
    );
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_ALLOW_DOWNLOAD_ONLY);

    request.firmware = DAK_DELIVERY_FIRMWARE_BIOS;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_ALLOW_DOWNLOAD_ONLY);

    request.action = DAK_DELIVERY_ACTION_WRITE_BOOT_MEDIA;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_PRIVILEGED_WRITE);
}

static void test_dak_rejects_unsupported_machine_profiles(void)
{
    dak_device_delivery_request_v1 request = make_request(
        DAK_DELIVERY_PRODUCT_DAK,
        DAK_DELIVERY_FAMILY_DESKTOP_PC,
        DAK_DELIVERY_ARCH_ARM64,
        DAK_DELIVERY_FIRMWARE_UEFI,
        DAK_DELIVERY_ACTION_DOWNLOAD_OS_IMAGE,
        0u,
        verified_download_flags()
    );
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET);

    request.device_family = DAK_DELIVERY_FAMILY_ANDROID;
    request.architecture = DAK_DELIVERY_ARCH_ARM64_V8A;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET);
}

static void test_anthem_pwa_is_browser_scoped(void)
{
    dak_device_delivery_request_v1 request = make_request(
        DAK_DELIVERY_PRODUCT_ANTHEM,
        DAK_DELIVERY_FAMILY_IOS,
        DAK_DELIVERY_ARCH_ARM64,
        DAK_DELIVERY_FIRMWARE_NONE,
        DAK_DELIVERY_ACTION_OPEN_PWA,
        0u,
        DAK_DELIVERY_FLAG_BROWSER_AVAILABLE
    );
    assert(dak_device_delivery_decide(&request) == DAK_DELIVERY_DECISION_ALLOW_PWA);

    request.flags = 0u;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET);
}

static void test_android_companion_requires_published_verified_apk(void)
{
    dak_device_delivery_request_v1 request = make_request(
        DAK_DELIVERY_PRODUCT_ANTHEM,
        DAK_DELIVERY_FAMILY_ANDROID,
        DAK_DELIVERY_ARCH_ARM64_V8A,
        DAK_DELIVERY_FIRMWARE_NONE,
        DAK_DELIVERY_ACTION_INSTALL_ANDROID_COMPANION,
        35u,
        0u
    );
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNAVAILABLE_ARTIFACT);

    request.flags = DAK_DELIVERY_FLAG_ARTIFACT_AVAILABLE |
        DAK_DELIVERY_FLAG_USER_CONFIRMED;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNVERIFIED_ARTIFACT);

    request.flags = verified_download_flags();
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_ALLOW_ANDROID_COMPANION);

    request.android_api = 25u;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET);
}

static void test_mobile_firmware_and_invalid_requests_fail_closed(void)
{
    dak_device_delivery_request_v1 request = make_request(
        DAK_DELIVERY_PRODUCT_ANTHEM,
        DAK_DELIVERY_FAMILY_ANDROID,
        DAK_DELIVERY_ARCH_ARM64_V8A,
        DAK_DELIVERY_FIRMWARE_NONE,
        DAK_DELIVERY_ACTION_INSTALL_NATIVE_OS,
        35u,
        verified_download_flags()
    );
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_DENY_PRIVILEGED_WRITE);
    assert(dak_device_delivery_decide(NULL) ==
        DAK_DELIVERY_DECISION_INVALID_REQUEST);

    request.struct_size = 0u;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_INVALID_REQUEST);

    request.struct_size = (uint32_t)sizeof(request);
    request.api_version = DAK_DEVICE_DELIVERY_API_VERSION + 1u;
    assert(dak_device_delivery_decide(&request) ==
        DAK_DELIVERY_DECISION_INVALID_REQUEST);
}

int main(void)
{
    test_dak_desktop_image_is_download_only();
    test_dak_rejects_unsupported_machine_profiles();
    test_anthem_pwa_is_browser_scoped();
    test_android_companion_requires_published_verified_apk();
    test_mobile_firmware_and_invalid_requests_fail_closed();

    puts("DAK_DEVICE_DELIVERY_V1:PASS");
    return 0;
}
