#include "dak/desktop/cursor_provider.h"

#include <stdio.h>
#include <string.h>

typedef struct cursor_theme_entry {
    const char *id;
    const char *directory;
} cursor_theme_entry;

static const cursor_theme_entry themes[DAK_CURSOR_THEME_COUNT] = {
    {"nexus", "DAK-Nexus"},
    {"noir", "DAK-Noir"},
    {"vhs", "DAK-VHS"},
    {"dipset", "DAK-Dipset"},
    {"matrix", "DAK-Matrix"},
    {"neon", "DAK-Neon"},
    {"philly", "DAK-Philly"},
    {"soviet", "DAK-Soviet"},
    {"elbrus", "DAK-Elbrus"},
    {"minimal", "DAK-Minimal"},
    {"cinema", "DAK-Cinema"},
    {"kung-fu", "DAK-Kung-Fu"},
    {"grime", "DAK-Grime"},
    {"drill", "DAK-Drill"},
    {"ukraine", "DAK-Ukraine"},
    {"dak-gold", "DAK-Gold"}
};

static const char *const role_ids[DAK_CURSOR_ROLE_COUNT] = {
    "arrow", "text", "busy", "link", "resize-diagonal", "precision",
    "forbidden", "move", "grab", "grabbing", "help",
    "resize-horizontal", "resize-vertical", "progress"
};

static const char *const xcursor_names[DAK_CURSOR_ROLE_COUNT] = {
    "left_ptr", "xterm", "wait", "hand2", "nwse-resize", "crosshair",
    "not-allowed", "move", "grab", "grabbing", "help",
    "ew-resize", "ns-resize", "progress"
};

void dak_cursor_provider_defaults(dak_cursor_settings *settings)
{
    if (settings == NULL) return;
    memset(settings, 0, sizeof(*settings));
    (void)memcpy(settings->theme_id, "nexus", sizeof("nexus"));
    settings->size_px = (uint16_t)DAK_CURSOR_SIZE_DEFAULT;
}

const char *dak_cursor_provider_theme_id(size_t index)
{
    return index < DAK_CURSOR_THEME_COUNT ? themes[index].id : NULL;
}

const char *dak_cursor_provider_theme_directory(const char *theme_id)
{
    if (theme_id == NULL) return NULL;
    for (size_t index = 0U; index < DAK_CURSOR_THEME_COUNT; ++index) {
        if (strcmp(theme_id, themes[index].id) == 0) return themes[index].directory;
    }
    return NULL;
}

dak_cursor_provider_status dak_cursor_provider_validate(const dak_cursor_settings *settings)
{
    if (settings == NULL) return DAK_CURSOR_PROVIDER_INVALID_ARGUMENT;
    if (dak_cursor_provider_theme_directory(settings->theme_id) == NULL)
        return DAK_CURSOR_PROVIDER_INVALID_THEME;
    if (settings->size_px < DAK_CURSOR_SIZE_MIN || settings->size_px > DAK_CURSOR_SIZE_MAX)
        return DAK_CURSOR_PROVIDER_INVALID_SIZE;
    return DAK_CURSOR_PROVIDER_OK;
}

const char *dak_cursor_provider_role_id(dak_cursor_role role)
{
    if ((unsigned int)role >= (unsigned int)DAK_CURSOR_ROLE_COUNT) return NULL;
    return role_ids[(size_t)role];
}

const char *dak_cursor_provider_xcursor_name(dak_cursor_role role)
{
    if ((unsigned int)role >= (unsigned int)DAK_CURSOR_ROLE_COUNT) return NULL;
    return xcursor_names[(size_t)role];
}

int dak_cursor_provider_role_from_wayland_shape(const char *shape_name)
{
    if (shape_name == NULL) return -1;
    if (strcmp(shape_name, "default") == 0 || strcmp(shape_name, "left_ptr") == 0)
        return DAK_CURSOR_ARROW;
    if (strcmp(shape_name, "text") == 0 || strcmp(shape_name, "xterm") == 0 ||
        strcmp(shape_name, "vertical-text") == 0)
        return DAK_CURSOR_TEXT;
    if (strcmp(shape_name, "wait") == 0 || strcmp(shape_name, "busy") == 0 ||
        strcmp(shape_name, "watch") == 0)
        return DAK_CURSOR_BUSY;
    if (strcmp(shape_name, "pointer") == 0 || strcmp(shape_name, "hand2") == 0 ||
        strcmp(shape_name, "alias") == 0 ||
        strcmp(shape_name, "copy") == 0)
        return DAK_CURSOR_LINK;
    if (strcmp(shape_name, "nwse-resize") == 0 || strcmp(shape_name, "nesw-resize") == 0 ||
        strcmp(shape_name, "ne-resize") == 0 || strcmp(shape_name, "nw-resize") == 0 ||
        strcmp(shape_name, "se-resize") == 0 || strcmp(shape_name, "sw-resize") == 0)
        return DAK_CURSOR_RESIZE_DIAGONAL;
    if (strcmp(shape_name, "crosshair") == 0 || strcmp(shape_name, "cell") == 0)
        return DAK_CURSOR_PRECISION;
    if (strcmp(shape_name, "not-allowed") == 0 || strcmp(shape_name, "no-drop") == 0)
        return DAK_CURSOR_FORBIDDEN;
    if (strcmp(shape_name, "move") == 0 || strcmp(shape_name, "fleur") == 0 ||
        strcmp(shape_name, "all-scroll") == 0 ||
        strcmp(shape_name, "all-resize") == 0)
        return DAK_CURSOR_MOVE;
    if (strcmp(shape_name, "grab") == 0) return DAK_CURSOR_GRAB;
    if (strcmp(shape_name, "grabbing") == 0) return DAK_CURSOR_GRABBING;
    if (strcmp(shape_name, "help") == 0 || strcmp(shape_name, "question_arrow") == 0 ||
        strcmp(shape_name, "context-menu") == 0 ||
        strcmp(shape_name, "dnd-ask") == 0)
        return DAK_CURSOR_HELP;
    if (strcmp(shape_name, "ew-resize") == 0 || strcmp(shape_name, "e-resize") == 0 || strcmp(shape_name, "w-resize") == 0 ||
        strcmp(shape_name, "col-resize") == 0 ||
        strcmp(shape_name, "sb_h_double_arrow") == 0)
        return DAK_CURSOR_RESIZE_HORIZONTAL;
    if (strcmp(shape_name, "ns-resize") == 0 || strcmp(shape_name, "n-resize") == 0 ||
        strcmp(shape_name, "s-resize") == 0 || strcmp(shape_name, "row-resize") == 0 ||
        strcmp(shape_name, "sb_v_double_arrow") == 0)
        return DAK_CURSOR_RESIZE_VERTICAL;
    if (strcmp(shape_name, "progress") == 0) return DAK_CURSOR_PROGRESS;
    if (strcmp(shape_name, "zoom-in") == 0 || strcmp(shape_name, "zoom-out") == 0)
        return DAK_CURSOR_LINK;
    return -1;
}

static int parse_size(const char *text, uint16_t *value)
{
    unsigned int parsed = 0U;
    int consumed = 0;
    if (text == NULL || value == NULL || sscanf(text, "%u%n", &parsed, &consumed) != 1)
        return 0;
    if (text[consumed] != '\0' || parsed < DAK_CURSOR_SIZE_MIN ||
        parsed > DAK_CURSOR_SIZE_MAX) return 0;
    *value = (uint16_t)parsed;
    return 1;
}

dak_cursor_provider_status dak_cursor_provider_read(const char *path,
                                                     dak_cursor_settings *settings)
{
    FILE *file;
    char line[128];
    dak_cursor_settings parsed;
    unsigned int seen_theme = 0U;
    unsigned int seen_size = 0U;
    if (path == NULL || settings == NULL) return DAK_CURSOR_PROVIDER_INVALID_ARGUMENT;
    dak_cursor_provider_defaults(&parsed);
    file = fopen(path, "r");
    if (file == NULL) return DAK_CURSOR_PROVIDER_IO_ERROR;

    while (fgets(line, sizeof(line), file) != NULL) {
        char *newline = strchr(line, '\n');
        if (newline != NULL) *newline = '\0';
        else if (!feof(file)) {
            (void)fclose(file);
            return DAK_CURSOR_PROVIDER_INVALID_CONFIG;
        }
        if (line[0] == '\0' || line[0] == '#') continue;
        if (strncmp(line, "theme=", 6U) == 0) {
            const size_t length = strlen(line + 6U);
            if (seen_theme != 0U || length == 0U || length >= sizeof(parsed.theme_id)) {
                (void)fclose(file);
                return DAK_CURSOR_PROVIDER_INVALID_CONFIG;
            }
            (void)memcpy(parsed.theme_id, line + 6U, length + 1U);
            seen_theme = 1U;
        } else if (strncmp(line, "size=", 5U) == 0) {
            if (seen_size != 0U || !parse_size(line + 5U, &parsed.size_px)) {
                (void)fclose(file);
                return DAK_CURSOR_PROVIDER_INVALID_CONFIG;
            }
            seen_size = 1U;
        } else {
            (void)fclose(file);
            return DAK_CURSOR_PROVIDER_INVALID_CONFIG;
        }
    }
    if (ferror(file) != 0) {
        (void)fclose(file);
        return DAK_CURSOR_PROVIDER_IO_ERROR;
    }
    (void)fclose(file);
    const dak_cursor_provider_status status = dak_cursor_provider_validate(&parsed);
    if (status != DAK_CURSOR_PROVIDER_OK) return status;
    *settings = parsed;
    return DAK_CURSOR_PROVIDER_OK;
}

dak_cursor_provider_status dak_cursor_provider_write(const char *path,
                                                      const dak_cursor_settings *settings)
{
    FILE *file;
    if (path == NULL) return DAK_CURSOR_PROVIDER_INVALID_ARGUMENT;
    const dak_cursor_provider_status status = dak_cursor_provider_validate(settings);
    if (status != DAK_CURSOR_PROVIDER_OK) return status;
    file = fopen(path, "w");
    if (file == NULL) return DAK_CURSOR_PROVIDER_IO_ERROR;
    const int written = fprintf(file, "theme=%s\nsize=%u\n", settings->theme_id,
                                (unsigned int)settings->size_px);
    const int close_status = fclose(file);
    if (written < 0 || close_status != 0) return DAK_CURSOR_PROVIDER_IO_ERROR;
    return DAK_CURSOR_PROVIDER_OK;
}

const char *dak_cursor_provider_status_name(dak_cursor_provider_status status)
{
    switch (status) {
    case DAK_CURSOR_PROVIDER_OK: return "ok";
    case DAK_CURSOR_PROVIDER_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_CURSOR_PROVIDER_INVALID_THEME: return "invalid-theme";
    case DAK_CURSOR_PROVIDER_INVALID_SIZE: return "invalid-size";
    case DAK_CURSOR_PROVIDER_IO_ERROR: return "io-error";
    case DAK_CURSOR_PROVIDER_INVALID_CONFIG: return "invalid-config";
    default: return "unknown";
    }
}
