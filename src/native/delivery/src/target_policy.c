#include "dak/delivery/target_policy.h"

#include <stddef.h>

static dak_delivery_decision denied(const char *reason) {
    dak_delivery_decision result = {false, false, false, false, reason};
    return result;
}

dak_delivery_decision dak_delivery_evaluate(
    dak_delivery_product product,
    const dak_delivery_device *device
) {
    if (device == NULL) {
        return denied("device profile is missing");
    }

    switch (product) {
    case DAK_DELIVERY_PRODUCT_DESKTOP_PREVIEW:
        if (device->device_class != DAK_DELIVERY_DEVICE_PC ||
            device->architecture != DAK_DELIVERY_ARCH_X86_64) {
            return denied("the current DAK boot-preview image is limited to x86_64 PCs");
        }
        if (device->firmware != DAK_DELIVERY_FIRMWARE_BIOS &&
            device->firmware != DAK_DELIVERY_FIRMWARE_UEFI) {
            return denied("BIOS or UEFI firmware must be identified before boot testing");
        }
        {
            dak_delivery_decision result = {
                true, false, true, false,
                "preview boot media only; no daily-driver OS installation is qualified"
            };
            return result;
        }

    case DAK_DELIVERY_PRODUCT_ANTHEM_PWA:
        if (!device->secure_context || !device->service_worker_supported) {
            return denied("PWA requires HTTPS or localhost and service-worker support");
        }
        {
            dak_delivery_decision result = {
                true, true, false, false,
                "browser shell only; the device operating system and firmware remain unchanged"
            };
            return result;
        }

    case DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID:
        if (device->device_class != DAK_DELIVERY_DEVICE_ANDROID) {
            return denied("the APK is an Android application, not an iOS or desktop package");
        }
        if (device->android_api_level < 26u) {
            return denied("Android API level 26 or newer is required");
        }
        if (device->architecture != DAK_DELIVERY_ARCH_ARM64 &&
            device->architecture != DAK_DELIVERY_ARCH_X86_64) {
            return denied("the current Android build declares arm64-v8a and x86_64 ABIs only");
        }
        {
            dak_delivery_decision result = {
                true, true, false, false,
                "Android companion app only; this APK does not replace Android or flash firmware"
            };
            return result;
        }

    case DAK_DELIVERY_PRODUCT_ANTHEM_ROM:
        return denied("no qualified phone codename profile or boot-chain evidence is published");

    default:
        return denied("unknown delivery product");
    }
}
