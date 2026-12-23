#include <dak/delivery_gate.h>

#include <string.h>

static int flag_is_valid(uint8_t value)
{
    return value <= 1u;
}

static int request_is_valid(const dak_delivery_request_v1 *request)
{
    return request != NULL &&
        request->platform >= (uint32_t)DAK_DELIVERY_PLATFORM_DESKTOP &&
        request->platform <= (uint32_t)DAK_DELIVERY_PLATFORM_OTHER &&
        request->architecture >= (uint32_t)DAK_DELIVERY_ARCH_X86_64 &&
        request->architecture <= (uint32_t)DAK_DELIVERY_ARCH_OTHER &&
        flag_is_valid(request->desktop_image_available) &&
        flag_is_valid(request->desktop_digest_verified) &&
        flag_is_valid(request->desktop_signature_verified) &&
        flag_is_valid(request->android_bundle_available) &&
        flag_is_valid(request->android_digest_verified) &&
        flag_is_valid(request->android_signature_verified) &&
        flag_is_valid(request->exact_android_profile) &&
        flag_is_valid(request->recovery_qualified) &&
        flag_is_valid(request->bootloader_authorized) &&
        flag_is_valid(request->browser_pwa_ready);
}

static void select_pwa(
    const dak_delivery_request_v1 *request,
    dak_delivery_result_v1 *result
)
{
    if (request->browser_pwa_ready != 0u) {
        result->route = (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_PWA;
        result->action = (uint32_t)DAK_DELIVERY_ACTION_PWA_ONLY;
    } else {
        result->route = (uint32_t)DAK_DELIVERY_ROUTE_NONE;
        result->action = (uint32_t)DAK_DELIVERY_ACTION_ARTIFACT_UNAVAILABLE;
    }
}

dak_delivery_status dak_delivery_select_v1(
    const dak_delivery_request_v1 *request,
    dak_delivery_result_v1 *result
)
{
    if (result == NULL || !request_is_valid(request)) {
        return DAK_DELIVERY_INVALID_ARGUMENT;
    }

    memset(result, 0, sizeof(*result));

    if (request->platform == (uint32_t)DAK_DELIVERY_PLATFORM_DESKTOP &&
        request->architecture == (uint32_t)DAK_DELIVERY_ARCH_X86_64) {
        if (request->desktop_image_available == 0u) {
            result->route = (uint32_t)DAK_DELIVERY_ROUTE_NONE;
            result->action = (uint32_t)DAK_DELIVERY_ACTION_ARTIFACT_UNAVAILABLE;
            return DAK_DELIVERY_OK;
        }

        result->route = (uint32_t)DAK_DELIVERY_ROUTE_DAK_DESKTOP_IMAGE;
        if (request->desktop_digest_verified == 0u) {
            result->action = (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_ONLY;
        } else if (request->desktop_signature_verified == 0u) {
            result->action = (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_ONLY;
        } else {
            result->action = (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_AND_REVIEW;
            result->requires_human_review = 1u;
        }
        return DAK_DELIVERY_OK;
    }

    if (request->platform == (uint32_t)DAK_DELIVERY_PLATFORM_ANDROID &&
        request->architecture == (uint32_t)DAK_DELIVERY_ARCH_AARCH64) {
        if (request->android_bundle_available != 0u &&
            request->android_digest_verified != 0u &&
            request->android_signature_verified != 0u &&
            request->exact_android_profile != 0u &&
            request->recovery_qualified != 0u &&
            request->bootloader_authorized != 0u) {
            result->route = (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_ANDROID_NATIVE;
            result->action = (uint32_t)DAK_DELIVERY_ACTION_DOWNLOAD_AND_REVIEW;
            result->requires_human_review = 1u;
            return DAK_DELIVERY_OK;
        }

        if (request->android_bundle_available != 0u &&
            request->exact_android_profile == 0u) {
            result->action =
                (uint32_t)DAK_DELIVERY_ACTION_NATIVE_PROFILE_REQUIRED;
            select_pwa(request, result);
            if (result->route != (uint32_t)DAK_DELIVERY_ROUTE_ANTHEM_PWA) {
                result->action =
                    (uint32_t)DAK_DELIVERY_ACTION_NATIVE_PROFILE_REQUIRED;
            }
            return DAK_DELIVERY_OK;
        }

        select_pwa(request, result);
        return DAK_DELIVERY_OK;
    }

    /* iOS and unknown hardware get the web companion only, never a ROM path. */
    select_pwa(request, result);
    if (request->browser_pwa_ready == 0u) {
        result->action = (uint32_t)DAK_DELIVERY_ACTION_UNSUPPORTED;
    }
    return DAK_DELIVERY_OK;
}
