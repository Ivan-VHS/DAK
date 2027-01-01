#include "native_session_contract.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

#define DAK_SESSION_MAX_RUNTIME_DIR 1024U
#define DAK_SESSION_MAX_SOCKET_NAME 127U

static int is_absolute_runtime_dir(const char *path)
{
    size_t length;
    size_t segment_start = 1U;
    size_t index;

    if (path == NULL || path[0] != '/') {
        return 0;
    }

    length = strlen(path);
    if (length < 2U || length > DAK_SESSION_MAX_RUNTIME_DIR) {
        return 0;
    }

    for (index = 1U; index <= length; ++index) {
        if (path[index] == '/' || path[index] == '\0') {
            const size_t segment_length = index - segment_start;
            if ((segment_length == 1U && path[segment_start] == '.') ||
                (segment_length == 2U && path[segment_start] == '.' &&
                 path[segment_start + 1U] == '.')) {
                return 0;
            }
            segment_start = index + 1U;
        }
    }

    return 1;
}

static int is_wayland_socket_name(const char *name)
{
    size_t length;
    size_t index;

    if (name == NULL || name[0] == '\0') {
        return 0;
    }

    length = strlen(name);
    if (length > DAK_SESSION_MAX_SOCKET_NAME ||
        strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return 0;
    }

    for (index = 0U; index < length; ++index) {
        const unsigned char value = (unsigned char)name[index];
        if (!isalnum(value) && value != (unsigned char)'-' &&
            value != (unsigned char)'_' && value != (unsigned char)'.') {
            return 0;
        }
    }

    return 1;
}

dak_native_session_status dak_native_session_validate(
    const dak_native_session_config *config)
{
    if (config == NULL) {
        return DAK_NATIVE_SESSION_BAD_ARGUMENT;
    }
    if (config->struct_size != (uint32_t)sizeof(*config)) {
        return DAK_NATIVE_SESSION_BAD_STRUCT_SIZE;
    }
    if (config->abi_version != DAK_NATIVE_SESSION_ABI_VERSION) {
        return DAK_NATIVE_SESSION_UNSUPPORTED_ABI;
    }
    if (config->mode != (uint32_t)DAK_NATIVE_SESSION_MODE_HOST_PREVIEW &&
        config->mode != (uint32_t)DAK_NATIVE_SESSION_MODE_DUCK_NATIVE) {
        return DAK_NATIVE_SESSION_BAD_MODE;
    }
    if (!is_absolute_runtime_dir(config->runtime_dir)) {
        return DAK_NATIVE_SESSION_BAD_RUNTIME_DIR;
    }
    if (!is_wayland_socket_name(config->wayland_display)) {
        return DAK_NATIVE_SESSION_BAD_WAYLAND_DISPLAY;
    }

    if (config->mode == (uint32_t)DAK_NATIVE_SESSION_MODE_DUCK_NATIVE) {
        if ((config->flags & DAK_NATIVE_SESSION_FLAG_HOST_DISPLAY_VISIBLE) != 0U) {
            return DAK_NATIVE_SESSION_HOST_DISPLAY_VISIBLE;
        }
        if ((config->flags & DAK_NATIVE_SESSION_FLAG_HOST_FALLBACK_ALLOWED) != 0U) {
            return DAK_NATIVE_SESSION_HOST_FALLBACK_ENABLED;
        }
        if (config->display_owner != (uint32_t)DAK_SESSION_PROVIDER_DAK) {
            return DAK_NATIVE_SESSION_NON_DAK_DISPLAY_PROVIDER;
        }
        if (config->input_owner != (uint32_t)DAK_SESSION_PROVIDER_DAK) {
            return DAK_NATIVE_SESSION_NON_DAK_INPUT_PROVIDER;
        }
        if (config->compositor_owner != (uint32_t)DAK_SESSION_PROVIDER_DAK) {
            return DAK_NATIVE_SESSION_NON_DAK_COMPOSITOR;
        }
    }

    return DAK_NATIVE_SESSION_OK;
}

const char *dak_native_session_status_name(dak_native_session_status status)
{
    switch (status) {
        case DAK_NATIVE_SESSION_OK:
            return "ok";
        case DAK_NATIVE_SESSION_BAD_ARGUMENT:
            return "bad-argument";
        case DAK_NATIVE_SESSION_BAD_STRUCT_SIZE:
            return "bad-struct-size";
        case DAK_NATIVE_SESSION_UNSUPPORTED_ABI:
            return "unsupported-abi";
        case DAK_NATIVE_SESSION_BAD_MODE:
            return "bad-mode";
        case DAK_NATIVE_SESSION_BAD_RUNTIME_DIR:
            return "bad-runtime-dir";
        case DAK_NATIVE_SESSION_BAD_WAYLAND_DISPLAY:
            return "bad-wayland-display";
        case DAK_NATIVE_SESSION_HOST_DISPLAY_VISIBLE:
            return "host-display-visible";
        case DAK_NATIVE_SESSION_HOST_FALLBACK_ENABLED:
            return "host-fallback-enabled";
        case DAK_NATIVE_SESSION_NON_DAK_DISPLAY_PROVIDER:
            return "non-dak-display-provider";
        case DAK_NATIVE_SESSION_NON_DAK_INPUT_PROVIDER:
            return "non-dak-input-provider";
        case DAK_NATIVE_SESSION_NON_DAK_COMPOSITOR:
            return "non-dak-compositor";
        default:
            return "unknown";
    }
}
