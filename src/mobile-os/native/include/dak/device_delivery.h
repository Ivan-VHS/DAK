#ifndef DAK_DEVICE_DELIVERY_H
#define DAK_DEVICE_DELIVERY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DEVICE_DELIVERY_API_VERSION 1u

typedef enum dak_delivery_product {
    DAK_DELIVERY_PRODUCT_DAK = 1,
    DAK_DELIVERY_PRODUCT_ANTHEM = 2
} dak_delivery_product;

typedef enum dak_delivery_device_family {
    DAK_DELIVERY_FAMILY_DESKTOP_PC = 1,
    DAK_DELIVERY_FAMILY_ANDROID = 2,
    DAK_DELIVERY_FAMILY_IOS = 3,
    DAK_DELIVERY_FAMILY_BROWSER_ONLY = 4
} dak_delivery_device_family;

typedef enum dak_delivery_architecture {
    DAK_DELIVERY_ARCH_X86_64 = 1,
    DAK_DELIVERY_ARCH_ARM64 = 2,
    DAK_DELIVERY_ARCH_ARM64_V8A = 3,
    DAK_DELIVERY_ARCH_OTHER = 4
} dak_delivery_architecture;

typedef enum dak_delivery_firmware {
    DAK_DELIVERY_FIRMWARE_NONE = 0,
    DAK_DELIVERY_FIRMWARE_BIOS = 1,
    DAK_DELIVERY_FIRMWARE_UEFI = 2
} dak_delivery_firmware;

typedef enum dak_delivery_action {
    DAK_DELIVERY_ACTION_DOWNLOAD_OS_IMAGE = 1,
    DAK_DELIVERY_ACTION_OPEN_PWA = 2,
    DAK_DELIVERY_ACTION_INSTALL_ANDROID_COMPANION = 3,
    DAK_DELIVERY_ACTION_INSTALL_NATIVE_OS = 4,
    DAK_DELIVERY_ACTION_WRITE_BOOT_MEDIA = 5,
    DAK_DELIVERY_ACTION_UNLOCK_BOOTLOADER = 6
} dak_delivery_action;

typedef enum dak_delivery_flag {
    DAK_DELIVERY_FLAG_ARTIFACT_AVAILABLE = 1u << 0,
    DAK_DELIVERY_FLAG_SHA256_VERIFIED = 1u << 1,
    DAK_DELIVERY_FLAG_USER_CONFIRMED = 1u << 2,
    DAK_DELIVERY_FLAG_BROWSER_AVAILABLE = 1u << 3
} dak_delivery_flag;

typedef struct dak_device_delivery_request_v1 {
    uint32_t struct_size;
    uint32_t api_version;
    uint32_t product;
    uint32_t device_family;
    uint32_t architecture;
    uint32_t firmware;
    uint32_t action;
    uint32_t android_api;
    uint32_t flags;
} dak_device_delivery_request_v1;

typedef enum dak_delivery_decision {
    DAK_DELIVERY_DECISION_INVALID_REQUEST = 0,
    DAK_DELIVERY_DECISION_ALLOW_DOWNLOAD_ONLY = 1,
    DAK_DELIVERY_DECISION_ALLOW_PWA = 2,
    DAK_DELIVERY_DECISION_ALLOW_ANDROID_COMPANION = 3,
    DAK_DELIVERY_DECISION_DENY_UNSUPPORTED_TARGET = 4,
    DAK_DELIVERY_DECISION_DENY_UNAVAILABLE_ARTIFACT = 5,
    DAK_DELIVERY_DECISION_DENY_UNVERIFIED_ARTIFACT = 6,
    DAK_DELIVERY_DECISION_DENY_USER_CONFIRMATION = 7,
    DAK_DELIVERY_DECISION_DENY_PRIVILEGED_WRITE = 8
} dak_delivery_decision;

/*
 * Pure admission policy only. It does not download, install, elevate, flash,
 * unlock bootloaders, write boot media or interact with device hardware.
 */
dak_delivery_decision dak_device_delivery_decide(
    const dak_device_delivery_request_v1 *request
);

#ifdef __cplusplus
}
#endif

#endif
