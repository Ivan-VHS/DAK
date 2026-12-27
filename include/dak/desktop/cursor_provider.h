#ifndef DAK_DESKTOP_CURSOR_PROVIDER_H
#define DAK_DESKTOP_CURSOR_PROVIDER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CURSOR_PROVIDER_ABI 1u
#define DAK_CURSOR_THEME_COUNT 16u
#define DAK_CURSOR_THEME_ID_MAX 24u
#define DAK_CURSOR_SIZE_MIN 16u
#define DAK_CURSOR_SIZE_MAX 64u
#define DAK_CURSOR_SIZE_DEFAULT 24u

typedef enum dak_cursor_role {
    DAK_CURSOR_ARROW = 0,
    DAK_CURSOR_TEXT = 1,
    DAK_CURSOR_BUSY = 2,
    DAK_CURSOR_LINK = 3,
    DAK_CURSOR_RESIZE_DIAGONAL = 4,
    DAK_CURSOR_PRECISION = 5,
    DAK_CURSOR_FORBIDDEN = 6,
    DAK_CURSOR_MOVE = 7,
    DAK_CURSOR_GRAB = 8,
    DAK_CURSOR_GRABBING = 9,
    DAK_CURSOR_HELP = 10,
    DAK_CURSOR_RESIZE_HORIZONTAL = 11,
    DAK_CURSOR_RESIZE_VERTICAL = 12,
    DAK_CURSOR_PROGRESS = 13,
    DAK_CURSOR_ROLE_COUNT = 14
} dak_cursor_role;

typedef struct dak_cursor_settings {
    char theme_id[DAK_CURSOR_THEME_ID_MAX];
    uint16_t size_px;
} dak_cursor_settings;

typedef enum dak_cursor_provider_status {
    DAK_CURSOR_PROVIDER_OK = 0,
    DAK_CURSOR_PROVIDER_INVALID_ARGUMENT = 1,
    DAK_CURSOR_PROVIDER_INVALID_THEME = 2,
    DAK_CURSOR_PROVIDER_INVALID_SIZE = 3,
    DAK_CURSOR_PROVIDER_IO_ERROR = 4,
    DAK_CURSOR_PROVIDER_INVALID_CONFIG = 5
} dak_cursor_provider_status;

void dak_cursor_provider_defaults(dak_cursor_settings *settings);
dak_cursor_provider_status dak_cursor_provider_validate(const dak_cursor_settings *settings);
const char *dak_cursor_provider_theme_id(size_t index);
const char *dak_cursor_provider_theme_directory(const char *theme_id);
const char *dak_cursor_provider_role_id(dak_cursor_role role);
const char *dak_cursor_provider_xcursor_name(dak_cursor_role role);
int dak_cursor_provider_role_from_wayland_shape(const char *shape_name);
dak_cursor_provider_status dak_cursor_provider_read(const char *path,
                                                     dak_cursor_settings *settings);
dak_cursor_provider_status dak_cursor_provider_write(const char *path,
                                                      const dak_cursor_settings *settings);
const char *dak_cursor_provider_status_name(dak_cursor_provider_status status);

#ifdef __cplusplus
}
#endif
#endif
