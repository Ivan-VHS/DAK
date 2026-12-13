#include "native_ui_contract.h"

#include <assert.h>

int main(void)
{
    assert(dak_ui_resolve_content_state(0u, 0u, 0) == DAK_UI_CONTENT_EMPTY_CATALOG);
    assert(dak_ui_resolve_content_state(0u, 0u, 1) == DAK_UI_CONTENT_EMPTY_CATALOG);
    assert(dak_ui_resolve_content_state(4u, 4u, 0) == DAK_UI_CONTENT_READY);
    assert(dak_ui_resolve_content_state(4u, 2u, 1) == DAK_UI_CONTENT_READY);
    assert(dak_ui_resolve_content_state(4u, 0u, 1) == DAK_UI_CONTENT_FILTER_NO_MATCHES);
    assert(dak_ui_resolve_content_state(4u, 0u, 0) == DAK_UI_CONTENT_NO_VISIBLE_APPS);
    return 0;
}
