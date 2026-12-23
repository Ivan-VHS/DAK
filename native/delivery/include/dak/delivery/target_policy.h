#ifndef DAK_DELIVERY_TARGET_POLICY_H
#define DAK_DELIVERY_TARGET_POLICY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_delivery_product {
    DAK_DELIVERY_PRODUCT_DESKTOP_PREVIEW = 1,
    DAK_DELIVERY_PRODUCT_ANTHEM_PWA = 2,
    DAK_DELIVERY_PRODUCT_ANTHEM_ANDROID = 3,
    DAK_DELIVERY_PRODUCT_ANTHEM_ROM = 4
} dak_delivery_product;

typedef enum dak_delivery_device_class {
    DAK_DELIVERY_DEVICE_UNKNOWN = 0,
    DAK_DELIVERY_DEVICE_PC = 1,
    DAK_DELIVERY_DEVICE_ANDROID = 2,
    DAK_DELIVERY_DEVICE_IOS = 3,
    DAK_DELIVERY_DEVICE_TABLET_BROWSER = 4
} dak_delivery_device_class;

typedef enum dak_delivery_architecture {
    DAK_DELIVERY_ARCH_UNKNOWN = 0,
    DAK_DELIVERY_ARCH_X86_64 = 1,
    DAK_DELIVERY_ARCH_ARM64 = 2,
    DAK_DELIVERY_ARCH_ARMV7 = 3
} dak_delivery_architecture;

typedef enum dak_delivery_firmware {
    DAK_DELIVERY_FIRMWARE_UNKNOWN = 0,
    DAK_DELIVERY_FIRMWARE_BIOS = 1,
    DAK_DELIVERY_FIRMWARE_UEFI = 2
} dak_delivery_firmware;

typedef struct dak_delivery_device {
    dak_delivery_device_class device_class;
    dak_delivery_architecture architecture;
    dak_delivery_firmware firmware;
    uint32_t android_api_level;
    bool secure_context;
    bool service_worker_supported;
    const char *device_codename;
} dak_delivery_device;

typedef struct dak_delivery_decision {
    bool download_surface_available;
    bool installable_surface_available;
    bool boot_preview_available;
    bool may_replace_firmware_or_os;
    const char *reason;
} dak_delivery_decision;

/* Compatibility decision only; it does not verify a release asset. */
dak_delivery_decision dak_delivery_evaluate(
    dak_delivery_product product,
    const dak_delivery_device *device
);

#ifdef __cplusplus
}
#endif

#endif
