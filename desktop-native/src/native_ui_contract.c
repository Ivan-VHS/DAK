#include "native_ui_contract.h"

dak_ui_content_state dak_ui_resolve_content_state(
    size_t catalog_count,
    size_t visible_count,
    int has_active_filter)
{
    if (catalog_count == 0u) {
        return DAK_UI_CONTENT_EMPTY_CATALOG;
    }
    if (visible_count != 0u) {
        return DAK_UI_CONTENT_READY;
    }
    return has_active_filter != 0
        ? DAK_UI_CONTENT_FILTER_NO_MATCHES
        : DAK_UI_CONTENT_NO_VISIBLE_APPS;
}
