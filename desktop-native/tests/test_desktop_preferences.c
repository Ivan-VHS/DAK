#include "desktop_preferences.h"
#include <stdio.h>

int main(void)
{
    dak_desktop_preferences_v1 preferences;
    dak_desktop_preferences_default(&preferences);
    if (!dak_desktop_preferences_validate(&preferences)) return 1;
    if (preferences.version != DAK_DESKTOP_PREFERENCES_VERSION) return 2;
    if (preferences.accent != DAK_DESKTOP_ACCENT_IMPERIAL_GOLD) return 3;
    preferences.flags = DAK_DESKTOP_PREF_REDUCED_MOTION;
    if (!dak_desktop_preferences_validate(&preferences)) return 4;
    preferences.accent = (uint32_t)DAK_DESKTOP_ACCENT_WHITE + 1u;
    if (dak_desktop_preferences_validate(&preferences)) return 5;
    dak_desktop_preferences_default(&preferences);
    preferences.flags |= 1u << 31;
    if (dak_desktop_preferences_validate(&preferences)) return 6;
    dak_desktop_preferences_default(&preferences);
    preferences.version++;
    if (dak_desktop_preferences_validate(&preferences)) return 7;
    if (dak_desktop_preferences_validate(0)) return 8;
    puts("DAK_DESKTOP_PREFERENCES:PASS");
    return 0;
}
