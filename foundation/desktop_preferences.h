#ifndef DAK_DESKTOP_PREFERENCES_H
#define DAK_DESKTOP_PREFERENCES_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_DESKTOP_PREFERENCES_VERSION 1u
enum { DAK_DESKTOP_PREF_REDUCED_MOTION = 1u << 0 };
typedef enum dak_desktop_accent { DAK_DESKTOP_ACCENT_IMPERIAL_GOLD = 0, DAK_DESKTOP_ACCENT_SOFT_GOLD = 1, DAK_DESKTOP_ACCENT_WHITE = 2 } dak_desktop_accent;
typedef struct dak_desktop_preferences_v1 { uint32_t version; uint32_t flags; uint32_t accent; } dak_desktop_preferences_v1;
void dak_desktop_preferences_default(dak_desktop_preferences_v1 *preferences);
int dak_desktop_preferences_validate(const dak_desktop_preferences_v1 *preferences);
#ifdef __cplusplus
}
#endif
#endif
