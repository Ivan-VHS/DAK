#include "dak/delivery/target_policy.h"

#include <assert.h>
#include <stdio.h>

static dak_delivery_device pc_x64(void) {
    dak_delivery_device device = {
        DAK_DELIVERY_DEVICE_PC, DAK_DELIVERY_ARCH_X86_64,
        DAK_DELIVERY_FIRMWARE_UEFI, 0u, true, true, NULL
    };
    return device;
}

static dak_delivery_device android_arm64(void) {
    dak_delivery_device device = {
        DAK_DELIVERY_DEVICE_ANDROID, DAK_DELIVERY_ARCH_ARM64,
        DAK_DELIVERY_FIRMWARE_UNKNOWN, 35u, true, true, NULL
    };
    return device;
}

static void test_desktop_preview_is_not_an_os_installer(void) {
    dak_delivery_device device = pc_x64();
    dak_delivery_decision decision = dak_delivery_evaluate(
        DAK_DELIVERY_PRODUCT_DESKTOP_PREVIEW, &device
    );
    assert(decision.download_surface_available);
    assert(decision.boot_preview_available);
    assert(!decision.installable_surface_available);
    assert(!decision.may_replace_firmware_or_os);

    device.architecture = DAK_DELIVERY_ARCH_ARM64;
    decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_DESKTOP_PREVIEW, &device);
    assert(!decision.download_surface_available);
}

static void test_pwa_requires_secure_service_worker_context(void) {
    dak_delivery_device device = pc_x64();
    dak_delivery_decision decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_PWA, &device);
    assert(decision.installable_surface_available);
    assert(!decision.may_replace_firmware_or_os);

    device.secure_context = false;
    decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_PWA, &device);
    assert(!decision.installable_surface_available);

    device.secure_context = true;
    device.service_worker_supported = false;
    decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_PWA, &device);
    assert(!decision.installable_surface_available);
}

static void test_android_app_checks_api_and_abi(void) {
    dak_delivery_device device = android_arm64();
    dak_delivery_decision decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID, &device);
    assert(decision.download_surface_available);
    assert(decision.installable_surface_available);
    assert(!decision.may_replace_firmware_or_os);

    device.android_api_level = 25u;
    assert(!dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID, &device).installable_surface_available);
    device.android_api_level = 35u;
    device.architecture = DAK_DELIVERY_ARCH_ARMV7;
    assert(!dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID, &device).installable_surface_available);
}

static void test_rom_is_fail_closed_without_qualified_device_profile(void) {
    dak_delivery_device device = android_arm64();
    dak_delivery_decision decision = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_ROM, &device);
    assert(!decision.download_surface_available);
    assert(!decision.installable_surface_available);
    assert(!decision.boot_preview_available);
    assert(!decision.may_replace_firmware_or_os);
}

static void test_ios_has_pwa_but_no_native_os_replacement(void) {
    dak_delivery_device device = {
        DAK_DELIVERY_DEVICE_IOS, DAK_DELIVERY_ARCH_ARM64,
        DAK_DELIVERY_FIRMWARE_UNKNOWN, 0u, true, true, NULL
    };
    dak_delivery_decision pwa = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_PWA, &device);
    dak_delivery_decision apk = dak_delivery_evaluate(DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID, &device);
    assert(pwa.installable_surface_available);
    assert(!apk.installable_surface_available);
    assert(!pwa.may_replace_firmware_or_os);
}

int main(void) {
    test_desktop_preview_is_not_an_os_installer();
    test_pwa_requires_secure_service_worker_context();
    test_android_app_checks_api_and_abi();
    test_rom_is_fail_closed_without_qualified_device_profile();
    test_ios_has_pwa_but_no_native_os_replacement();
    puts("DAK delivery target policy tests passed");
    return 0;
}
