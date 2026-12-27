#ifndef DAK_CURSOR_PROFILE_H
#define DAK_CURSOR_PROFILE_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_CURSOR_PROFILE_VERSION 1u
#define DAK_CURSOR_THEME_ID_CAP 48u
typedef enum dak_cursor_status {
 DAK_CURSOR_OK = 0, DAK_CURSOR_INVALID_ARGUMENT, DAK_CURSOR_INVALID_PROFILE, DAK_CURSOR_UNSUPPORTED_THEME
} dak_cursor_status;
typedef enum dak_cursor_role {
 DAK_CURSOR_ROLE_DEFAULT = 0, DAK_CURSOR_ROLE_POINTER, DAK_CURSOR_ROLE_TEXT, DAK_CURSOR_ROLE_CROSSHAIR,
 DAK_CURSOR_ROLE_MOVE, DAK_CURSOR_ROLE_WAIT, DAK_CURSOR_ROLE_PROGRESS, DAK_CURSOR_ROLE_NOT_ALLOWED,
 DAK_CURSOR_ROLE_GRAB, DAK_CURSOR_ROLE_GRABBING, DAK_CURSOR_ROLE_RESIZE_NS, DAK_CURSOR_ROLE_RESIZE_EW,
 DAK_CURSOR_ROLE_RESIZE_NESW, DAK_CURSOR_ROLE_RESIZE_NWSE, DAK_CURSOR_ROLE_ZOOM_IN,
 DAK_CURSOR_ROLE_ZOOM_OUT, DAK_CURSOR_ROLE_COUNT
} dak_cursor_role;
typedef enum dak_cursor_scale_mode { DAK_CURSOR_SCALE_SYSTEM = 0, DAK_CURSOR_SCALE_FIXED = 1 } dak_cursor_scale_mode;
typedef struct dak_cursor_profile_v1 {
 uint32_t version; char theme_id[DAK_CURSOR_THEME_ID_CAP]; uint16_t size_px; dak_cursor_scale_mode scale_mode;
 bool animation_enabled; uint16_t animation_speed_percent; bool reduced_motion; bool high_contrast;
 bool outline_enabled; bool trail_enabled;
} dak_cursor_profile_v1;
void dak_cursor_profile_defaults(dak_cursor_profile_v1 *profile);
dak_cursor_status dak_cursor_profile_validate(const dak_cursor_profile_v1 *profile);
dak_cursor_status dak_cursor_profile_normalize(dak_cursor_profile_v1 *profile);
const char *dak_cursor_role_name(dak_cursor_role role);
#ifdef __cplusplus
}
#endif
#endif
