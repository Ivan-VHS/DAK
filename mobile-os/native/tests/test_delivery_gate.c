#include <dak/delivery_gate.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_delivery_request_v1 make_request(void)
{
    dak_delivery_request_v1 request;
    memset(&request, 0, sizeof(request));
    request.platform = (uint32_t)DAK_DELIVERY_PLATFORM_DESKTOP;
    request.architecture = (uint32_t)DAK_DELIVERY_ARCH_X86_64;
    return request;
}

static void test_desktop_image_is_downloaded_only_until_verified(void)
{
    dak_delivery_request_v1 request = make_request();
    dak_delivery_result_v1 result;

    request.browser_pwa_ready = 1u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_NONE);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_ARTIFACT_UNAVAILABLE);

    request.desktop_image_available = 1u;
    request.desktop_digest_verified = 1u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_DAK_DESKTOP_IMAGE);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_ONLY);
    assert(result.native_install_allowed == 0u);

    request.desktop_signature_verified = 1u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_AND_REVIEW);
    assert(result.requires_human_review == 1u);
    assert(result.native_install_allowed == 0u);
}

static void test_android_requires_every_device_gate(void)
{
    dak_delivery_request_v1 request = make_request();
    dak_delivery_result_v1 result;

    request.platform = (uint32_t)DAK_DELIVERY_PLATFORM_ANDROID;
    request.architecture = (uint32_t)DAK_DELIVERY_ARCH_AARCH64;
    request.android_bundle_available = 1u;
    request.android_digest_verified = 1u;
    request.android_signature_verified = 1u;
    request.browser_pwa_ready = 1u;

    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_PWA);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_PWA_ONLY);
    assert(result.native_install_allowed == 0u);

    request.exact_android_profile = 1u;
    request.recovery_qualified = 1u;
    request.bootloader_authorized = 1u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_ANDROID_NATIVE);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_AND_REVIEW);
    assert(result.requires_human_review == 1u);
    assert(result.native_install_allowed == 0u);
}

static void test_ios_never_selects_native_rom(void)
{
    dak_delivery_request_v1 request = make_request();
    dak_delivery_result_v1 result;

    request.platform = (uint32_t)DAK_DELIVERY_PLATFORM_IOS;
    request.architecture = (uint32_t)DAK_DELIVERY_ARCH_AARCH64;
    request.android_bundle_available = 1u;
    request.android_digest_verified = 1u;
    request.android_signature_verified = 1u;
    request.exact_android_profile = 1u;
    request.recovery_qualified = 1u;
    request.bootloader_authorized = 1u;
    request.browser_pwa_ready = 1u;

    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_PWA);
    assert(result.native_install_allowed == 0u);
}

static void test_unsupported_platform_and_invalid_flags(void)
{
    dak_delivery_request_v1 request = make_request();
    dak_delivery_result_v1 result;

    request.platform = (uint32_t)DAK_DELIVERY_PLATFORM_OTHER;
    request.architecture = (uint32_t)DAK_DELIVERY_ARCH_OTHER;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.action == (uint32_t)DAK_DELIVERY_ACTION_UNSUPPORTED);

    request.browser_pwa_ready = 1u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_OK);
    assert(result.route == (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_PWA);

    request.browser_pwa_ready = 2u;
    assert(dak_delivery_select_v1(&request, &result) == DAK_DELIVERY_INVALID_ARGUMENT);
    assert(dak_delivery_select_v1(NULL, &result) == DAK_DELIVERY_INVALID_ARGUMENT);
    assert(dak_delivery_select_v1(&request, NULL) == DAK_DELIVERY_INVALID_ARGUMENT);
}

int main(void)
{
    test_desktop_image_is_downloaded_only_until_verified();
    test_android_requires_every_device_gate();
    test_ios_never_selects_native_rom();
    test_unsupported_platform_and_invalid_flags();
    (void)puts("DAK delivery gate tests passed.");
    return 0;
}
