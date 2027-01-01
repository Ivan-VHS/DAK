#include "../desktop/session/native_session_contract.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_native_session_config valid_native_config(void)
{
    dak_native_session_config config = {
        .struct_size = (uint32_t)sizeof(dak_native_session_config),
        .abi_version = DAK_NATIVE_SESSION_ABI_VERSION,
        .mode = DAK_NATIVE_SESSION_MODE_DUCK_NATIVE,
        .display_owner = DAK_SESSION_PROVIDER_DAK,
        .input_owner = DAK_SESSION_PROVIDER_DAK,
        .compositor_owner = DAK_SESSION_PROVIDER_DAK,
        .flags = 0U,
        .runtime_dir = "/run/dak/session/1000",
        .wayland_display = "wayland-duck-0"
    };
    return config;
}

int main(void)
{
    dak_native_session_config config = valid_native_config();

    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_OK);
    assert(strcmp(dak_native_session_status_name(DAK_NATIVE_SESSION_OK), "ok") == 0);

    assert(dak_native_session_validate(NULL) == DAK_NATIVE_SESSION_BAD_ARGUMENT);

    config.struct_size--;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_STRUCT_SIZE);
    config = valid_native_config();

    config.abi_version++;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_UNSUPPORTED_ABI);
    config = valid_native_config();

    config.mode = 99U;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_MODE);
    config = valid_native_config();

    config.runtime_dir = "run/dak/session";
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_RUNTIME_DIR);
    config = valid_native_config();

    config.runtime_dir = "/run/dak/../host";
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_RUNTIME_DIR);
    config = valid_native_config();

    config.wayland_display = "../wayland-0";
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_WAYLAND_DISPLAY);
    config = valid_native_config();

    config.wayland_display = "wayland/host";
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_BAD_WAYLAND_DISPLAY);
    config = valid_native_config();

    config.flags = DAK_NATIVE_SESSION_FLAG_HOST_DISPLAY_VISIBLE;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_HOST_DISPLAY_VISIBLE);
    config = valid_native_config();

    config.flags = DAK_NATIVE_SESSION_FLAG_HOST_FALLBACK_ALLOWED;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_HOST_FALLBACK_ENABLED);
    config = valid_native_config();

    config.display_owner = DAK_SESSION_PROVIDER_HOST;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_NON_DAK_DISPLAY_PROVIDER);
    config = valid_native_config();

    config.input_owner = DAK_SESSION_PROVIDER_HOST;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_NON_DAK_INPUT_PROVIDER);
    config = valid_native_config();

    config.compositor_owner = DAK_SESSION_PROVIDER_HOST;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_NON_DAK_COMPOSITOR);
    config = valid_native_config();

    config.mode = DAK_NATIVE_SESSION_MODE_HOST_PREVIEW;
    config.display_owner = DAK_SESSION_PROVIDER_HOST;
    config.input_owner = DAK_SESSION_PROVIDER_HOST;
    config.compositor_owner = DAK_SESSION_PROVIDER_HOST;
    config.flags = DAK_NATIVE_SESSION_FLAG_HOST_DISPLAY_VISIBLE |
                   DAK_NATIVE_SESSION_FLAG_HOST_FALLBACK_ALLOWED;
    assert(dak_native_session_validate(&config) == DAK_NATIVE_SESSION_OK);

    puts("DAK native session contract tests passed.");
    return 0;
}
