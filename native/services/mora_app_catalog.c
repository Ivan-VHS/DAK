#include "mora_app_catalog.h"
#include <stddef.h>

enum { MORA_APP_ID_MAX = 64, MORA_APP_PANEL_MAX = 256 };

static size_t bounded_length(const char *value, size_t limit)
{
    size_t length = 0;
    if (value == NULL) return limit + 1u;
    while (length <= limit && value[length] != '\0') ++length;
    return length;
}

static int is_app_id(const char *id, size_t length)
{
    size_t index;
    if (length == 0 || length > MORA_APP_ID_MAX || id[0] < 'a' || id[0] > 'z') return 0;
    for (index = 1; index < length; ++index) {
        const char ch = id[index];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-')) return 0;
    }
    return id[length] == '\0';
}

static int has_prefix(const char *value, const char *prefix, size_t length)
{
    size_t index;
    for (index = 0; index < length; ++index) if (value[index] != prefix[index]) return 0;
    return 1;
}

MoraAppCatalogStatus mora_app_catalog_validate_entry(const char *id, const char *panel)
{
    static const char *const prefixes[] = {
        "mora/app.js#", "ecosystem/mora/app.js#", "desktop/system-apps.js#"
    };
    const size_t id_length = bounded_length(id, MORA_APP_ID_MAX);
    const size_t panel_length = bounded_length(panel, MORA_APP_PANEL_MAX);
    size_t index;

    if (id_length == 0 || id_length > MORA_APP_ID_MAX || !is_app_id(id, id_length))
        return MORA_APP_CATALOG_INVALID_ID;
    if (panel_length == 0 || panel_length > MORA_APP_PANEL_MAX)
        return MORA_APP_CATALOG_INVALID_PANEL;

    for (index = 0; index < sizeof prefixes / sizeof prefixes[0]; ++index) {
        const char *prefix = prefixes[index];
        size_t prefix_length = 0;
        while (prefix[prefix_length] != '\0') ++prefix_length;
        if (panel_length == prefix_length + id_length
            && has_prefix(panel, prefix, prefix_length)
            && has_prefix(panel + prefix_length, id, id_length)
            && panel[panel_length] == '\0') return MORA_APP_CATALOG_OK;
    }
    return MORA_APP_CATALOG_INVALID_PANEL;
}
