#ifndef DAK_NATIVE_SESSION_CONTRACT_H
#define DAK_NATIVE_SESSION_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NATIVE_SESSION_ABI_VERSION UINT32_C(1)
#define DAK_NATIVE_SESSION_FLAG_HOST_DISPLAY_VISIBLE UINT32_C(0x00000001)
#define DAK_NATIVE_SESSION_FLAG_HOST_FALLBACK_ALLOWED UINT32_C(0x00000002)

typedef enum dak_native_session_mode {
    DAK_NATIVE_SESSION_MODE_HOST_PREVIEW = 1,
    DAK_NATIVE_SESSION_MODE_DUCK_NATIVE = 2
} dak_native_session_mode;

typedef enum dak_session_provider_owner {
    DAK_SESSION_PROVIDER_UNSPECIFIED = 0,
    DAK_SESSION_PROVIDER_HOST = 1,
    DAK_SESSION_PROVIDER_DAK = 2
} dak_session_provider_owner;

typedef enum dak_native_session_status {
    DAK_NATIVE_SESSION_OK = 0,
    DAK_NATIVE_SESSION_BAD_ARGUMENT = 1,
    DAK_NATIVE_SESSION_BAD_STRUCT_SIZE = 2,
    DAK_NATIVE_SESSION_UNSUPPORTED_ABI = 3,
    DAK_NATIVE_SESSION_BAD_MODE = 4,
    DAK_NATIVE_SESSION_BAD_RUNTIME_DIR = 5,
    DAK_NATIVE_SESSION_BAD_WAYLAND_DISPLAY = 6,
    DAK_NATIVE_SESSION_HOST_DISPLAY_VISIBLE = 7,
    DAK_NATIVE_SESSION_HOST_FALLBACK_ENABLED = 8,
    DAK_NATIVE_SESSION_NON_DAK_DISPLAY_PROVIDER = 9,
    DAK_NATIVE_SESSION_NON_DAK_INPUT_PROVIDER = 10,
    DAK_NATIVE_SESSION_NON_DAK_COMPOSITOR = 11
} dak_native_session_status;

/*
 * This is a user-space launch contract, not a kernel capability token.
 * The trusted session manager supplies provider ownership claims after it
 * admits the corresponding display, input and compositor services.
 */
typedef struct dak_native_session_config {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t mode;
    uint32_t display_owner;
    uint32_t input_owner;
    uint32_t compositor_owner;
    uint32_t flags;
    const char *runtime_dir;
    const char *wayland_display;
} dak_native_session_config;

dak_native_session_status dak_native_session_validate(
    const dak_native_session_config *config
);

const char *dak_native_session_status_name(dak_native_session_status status);

#ifdef __cplusplus
}
#endif

#endif
