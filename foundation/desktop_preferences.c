#include "desktop_preferences.h"

void dak_desktop_preferences_default(dak_desktop_preferences_v1 *preferences)
{
    if (preferences == 0) return;
    preferences->version = DAK_DESKTOP_PREFERENCES_VERSION;
    preferences->flags = 0u;
    preferences->accent = (uint32_t)DAK_DESKTOP_ACCENT_IMPERIAL_GOLD;
}

int dak_desktop_preferences_validate(const dak_desktop_preferences_v1 *preferences)
{
    const uint32_t known_flags = (uint32_t)DAK_DESKTOP_PREF_REDUCED_MOTION;
    if (preferences == 0 ||
        preferences->version != DAK_DESKTOP_PREFERENCES_VERSION ||
        (preferences->flags & ~known_flags) != 0u ||
        preferences->accent > (uint32_t)DAK_DESKTOP_ACCENT_WHITE) return 0;
    return 1;
}
