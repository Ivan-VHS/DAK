#include <dak/device_delivery.h>

#include <stddef.h>
#include <stdint.h>

static int has_flag(uint32_t flags, uint32_t flag)
{
    return (flags & flag) == flag;
}

static dak_delivery_decision verify_download_prerequisites(
    const dak_device_delivery_request_v1 *request
)
{
    if (!has_flag(request->flags, DAK_DELIVERY_FLAG_ARTIFACT_AVAILABLE)) {
        return DAK_DELIVERY_DECISION_DENY_UNAVAILABLE_ARTIFACT;
    }
    if (!has_flag(request->flags, DAK_DELIVERY_FLAG_SHA256_VERIFIED)) {
        return DAK_DELIVERY_DECISION_DENY_UNVERIFIED_ARTIFACT;
    }
    if (!has_flag(request->flags, DAK_DELIVERY_FLAG_USER_CONFIRMED)) {
        return DAK_DELIVERY_DECISION_DENY_USER_CONFIRMATION;
    }
    return DAK_DELIVERY_DECISION_ALLOW_DOWNLOAD_ONLY;
}

dak_delivery_decision dak_device_delivery_decide(
    const dak_device_delivery_request_v1 *request
)
{
    if (request == NULL ||
        request->struct_size != (uint32_t)sizeof(*request) ||
        request->api_version != DAK_DEVICE_DELIVERY_API_VERSION) {
        return DAK_DELIVERY_DECISION_INVALID_REQUEST;
    }

    if (request->action == DAK_DELIVERY_ACTION_WRITE_BOOT_MEDIA ||
        request->action == DAK_DELIVERY_ACTION_UNLOCK_BOOTLOADER ||
        request->action == DAK_DELIVERY_ACTION_INSTALL_NATIVE_OS) {
        return DAK_DELIVERY_DECISION_DENY_PRIVILEGED_WRITE;
    }

    if (request->product == DAK_DELIVERY_PRODUCT_DAK) {
        if (request->action != DAK_DELIVERY_ACTION_DOWNLOAD_OS_IMAGE ||
            request->device_family != DAK_DELIVERY_FAMILY_DESKTOP_PC ||
            request->architecture != DAK_DELIVERY_ARCH_X86_64 ||
            (request->firmware != DAK_DELIVERY_FIRMWARE_BIOS &&
             request->firmware != DAK_DELIVERY_FIRMWARE_UEFI)) {
            return DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET;
        }
        return verify_download_prerequisites(request);
    }

    if (request->product == DAK_DELIVERY_PRODUCT_ANTHEM) {
        if (request->action == DAK_DELIVERY_ACTION_OPEN_PWA) {
            return has_flag(request->flags, DAK_DELIVERY_FLAG_BROWSER_AVAILABLE)
                ? DAK_DELIVERY_DECISION_ALLOW_PWA
                : DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET;
        }

        if (request->action == DAK_DELIVERY_ACTION_INSTALL_ANDROID_COMPANION) {
            if (request->device_family != DAK_DELIVERY_FAMILY_ANDROID ||
                (request->architecture != DAK_DELIVERY_ARCH_ARM64_V8A &&
                 request->architecture != DAK_DELIVERY_ARCH_X86_64) ||
                request->android_api < 26u) {
                return DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET;
            }
            dak_delivery_decision decision = verify_download_prerequisites(request);
            return decision == DAK_DELIVERY_DECISION_ALLOW_DOWNLOAD_ONLY
                ? DAK_DELIVERY_DECISION_ALLOW_ANDROID_COMPANION
                : decision;
        }
    }

    return DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET;
}
