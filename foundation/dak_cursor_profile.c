#include "dak_cursor_profile.h"

#include <stddef.h>
#include <string.h>

static int is_supported_theme(const char *theme_id)
{
    static const char *const supported[] = {
        "mono-signal", "citrus-pulse", "carbon-glass", "neon-circuit",
        "vapor-wave", "frostline", "solar-edge", "chrome-dot",
        "pixel-pilot", "soft-outline", "orbit", "kinetic-dash",
        "paper-ink", "cyber-lime", "scarlet-vector", "deep-violet",
        "aqua-motion", "amber-core", "minimal-ghost", "aurora-grid"
    };
    size_t i;

    if (theme_id == NULL) {
        return 0;
    }
    for (i = 0u; i < sizeof(supported) / sizeof(supported[0]); ++i) {
        if (strcmp(theme_id, supported[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int has_valid_theme_id(const char *value)
{
    size_t i;

    if (value == NULL || value[0] == '\0') {
        return 0;
    }
    for (i = 0u; i < DAK_CURSOR_THEME_ID_CAP; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        if (ch == '\0') {
            return 1;
        }
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') || ch == '-')) {
            return 0;
        }
    }
    return 0;
}

void dak_cursor_profile_defaults(dak_cursor_profile_v1 *profile)
{
    if (profile == NULL) {
        return;
    }

    memset(profile, 0, sizeof(*profile));
    profile->version = DAK_CURSOR_PROFILE_VERSION;
    (void)memcpy(profile->theme_id, "mono-signal", sizeof("mono-signal"));
    profile->size_px = 32u;
    profile->scale_mode = DAK_CURSOR_SCALE_SYSTEM;
    profile->animation_enabled = true;
    profile->animation_speed_percent = 100u;
    profile->high_contrast = true;
    profile->outline_enabled = true;
}

dak_cursor_status dak_cursor_profile_validate(const dak_cursor_profile_v1 *profile)
{
    if (profile == NULL) {
        return DAK_CURSOR_INVALID_ARGUMENT;
    }
    if (profile->version != DAK_CURSOR_PROFILE_VERSION ||
        !has_valid_theme_id(profile->theme_id) ||
        profile->size_px < 16u || profile->size_px > 96u ||
        (profile->size_px % 2u) != 0u ||
        (profile->scale_mode != DAK_CURSOR_SCALE_SYSTEM &&
         profile->scale_mode != DAK_CURSOR_SCALE_FIXED) ||
        profile->animation_speed_percent < 25u ||
        profile->animation_speed_percent > 200u ||
        (profile->animation_speed_percent % 5u) != 0u) {
        return DAK_CURSOR_INVALID_PROFILE;
    }
    if (!is_supported_theme(profile->theme_id)) {
        return DAK_CURSOR_UNSUPPORTED_THEME;
    }
    return DAK_CURSOR_OK;
}

dak_cursor_status dak_cursor_profile_normalize(dak_cursor_profile_v1 *profile)
{
    dak_cursor_status status = dak_cursor_profile_validate(profile);

    if (status != DAK_CURSOR_OK) {
        return status;
    }
    if (profile->reduced_motion) {
        profile->animation_enabled = false;
        profile->trail_enabled = false;
    }
    return DAK_CURSOR_OK;
}

const char *dak_cursor_role_name(dak_cursor_role role)
{
    static const char *const names[DAK_CURSOR_ROLE_COUNT] = {
        "default", "pointer", "text", "crosshair", "move", "wait",
        "progress", "not-allowed", "grab", "grabbing", "resize-ns",
        "resize-ew", "resize-nesw", "resize-nwse", "zoom-in", "zoom-out"
    };

    if ((unsigned int)role >= (unsigned int)DAK_CURSOR_ROLE_COUNT) {
        return "default";
    }
    return names[role];
}
