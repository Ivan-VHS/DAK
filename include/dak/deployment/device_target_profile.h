#ifndef DAK_DEVICE_TARGET_PROFILE_H
#define DAK_DEVICE_TARGET_PROFILE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DEVICE_TARGET_PROFILE_ABI_VERSION UINT32_C(1)

typedef enum dak_device_target_status_v1 {
    DAK_DEVICE_TARGET_OK = 0,
    DAK_DEVICE_TARGET_INVALID_ARGUMENT = 1,
    DAK_DEVICE_TARGET_UNKNOWN_ID = 2,
    DAK_DEVICE_TARGET_UNSUPPORTED_PROFILE = 3
} dak_device_target_status_v1;

/*
 * Validate a requested delivery profile without mutating the host.
 *
 * target_id:
 *   dak-stage1-iso       -> pc / x86_64 / api_level 0
 *   dak-anthem-pwa       -> browser, ios-browser, android-browser or
 *                           desktop-browser / any / api_level 0
 *   dak-anthem-android   -> android / arm64-v8a or x86_64 / api_level >= 26
 *
 * This is a catalogue compatibility check, not hardware qualification,
 * firmware authorization, bootloader control or an installation operation.
 */
dak_device_target_status_v1 dak_device_target_profile_validate_v1(
    const char *target_id,
    const char *platform,
    const char *architecture,
    uint32_t api_level
);

#ifdef __cplusplus
}
#endif

#endif
