#ifndef DAK_DELIVERY_GATE_H
#define DAK_DELIVERY_GATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DELIVERY_GATE_ABI_VERSION 1u

typedef enum dak_delivery_platform {
    DAK_DELIVERY_PLATFORM_DESKTOP = 1,
    DAK_DELIVERY_PLATFORM_ANDROID = 2,
    DAK_DELIVERY_PLATFORM_IOS = 3,
    DAK_DELIVERY_PLATFORM_OTHER = 4
} dak_delivery_platform;

typedef enum dak_delivery_architecture {
    DAK_DELIVERY_ARCH_X86_64 = 1,
    DAK_DELIVERY_ARCH_AARCH64 = 2,
    DAK_DELIVERY_ARCH_OTHER = 3
} dak_delivery_architecture;

typedef enum dak_delivery_route {
    DAK_DELIVERY_ROUTE_NONE = 0,
    DAK_DELIVERY_ROUTE_DAK_DESKTOP_IMAGE = 1,
    DAK_DELIVERY_ROUTE_ANTHEM_ANDROID_NATIVE = 2,
    DAK_DELIVERY_ROUTE_ANTHEM_PWA = 3
} dak_delivery_route;

typedef enum dak_delivery_action {
    DAK_DELIVERY_ACTION_UNSUPPORTED = 0,
    DAK_DELIVERY_ACTION_ARTIFACT_UNAVAILABLE = 1,
    DAK_DELIVERY_ACTION_DOWNLOAD_ONLY = 2,
    DAK_DELIVERY_ACTION_DOWNLOAD_AND_REVIEW = 3,
    DAK_DELIVERY_ACTION_NATIVE_PROFILE_REQUIRED = 4,
    DAK_DELIVERY_ACTION_PWA_ONLY = 5
} dak_delivery_action;

typedef enum dak_delivery_status {
    DAK_DELIVERY_OK = 0,
    DAK_DELIVERY_INVALID_ARGUMENT = -1
} dak_delivery_status;

typedef struct dak_delivery_request_v1 {
    uint32_t platform;
    uint32_t architecture;
    uint8_t desktop_image_available;
    uint8_t desktop_digest_verified;
    uint8_t desktop_signature_verified;
    uint8_t android_bundle_available;
    uint8_t android_digest_verified;
    uint8_t android_signature_verified;
    uint8_t exact_android_profile;
    uint8_t recovery_qualified;
    uint8_t bootloader_authorized;
    uint8_t browser_pwa_ready;
} dak_delivery_request_v1;

typedef struct dak_delivery_result_v1 {
    uint32_t route;
    uint32_t action;
    uint8_t native_install_allowed;
    uint8_t requires_human_review;
    uint8_t reserved[2];
} dak_delivery_result_v1;

/*
 * Selects a delivery path, not a flashing operation.
 * Native deployment always stops at a human-reviewed handoff.
 */
dak_delivery_status dak_delivery_select_v1(
    const dak_delivery_request_v1 *request,
    dak_delivery_result_v1 *result
);

#ifdef __cplusplus
}
#endif

#endif
