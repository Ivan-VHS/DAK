#ifndef DAK_NATIVE_UI_CONTRACT_H
#define DAK_NATIVE_UI_CONTRACT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_ui_content_state {
    DAK_UI_CONTENT_READY = 0,
    DAK_UI_CONTENT_EMPTY_CATALOG = 1,
    DAK_UI_CONTENT_FILTER_NO_MATCHES = 2,
    DAK_UI_CONTENT_NO_VISIBLE_APPS = 3
} dak_ui_content_state;

/* Resolve the catalogue workbench's empty/content state without UI dependencies. */
dak_ui_content_state dak_ui_resolve_content_state(
    size_t catalog_count,
    size_t visible_count,
    int has_active_filter);

#ifdef __cplusplus
}
#endif

#endif
