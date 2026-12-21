#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivh/function_access.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];
    char output[512];

    assert(fa_registry_validate());
    assert(items != NULL);
    assert(count > 0u);
    assert(fa_registry_find(items[0].id) == &items[0]);
    assert(fa_registry_find(NULL) == NULL);
    assert(fa_registry_find("ivh-id-that-does-not-exist") == NULL);
    assert(fa_registry_find_matches("", matches, 8u) == count);
    assert(fa_registry_find_matches("this-string-should-not-match", matches, 8u) == 0u);
    assert(strcmp(fa_status_name(FA_STATUS_C_NATIVE), "c-native") == 0);
    assert(strcmp(fa_route_name(FA_ROUTE_NONE), "none") == 0);
    assert(fa_registry_action_available("app-sector-validate") == 1);
    assert(fa_registry_action_available("ivh-id-that-does-not-exist") == 0);
    assert(fa_registry_execute("ivh-id-that-does-not-exist", "", output,
                               sizeof(output)) == FA_ACTION_NOT_FOUND);
    assert(strstr(output, "Unknown function ID") != NULL);

    assert(fa_registry_execute("app-sector-validate",
        "1|1|1|3|0|512|512|1|0101010101010101010101010101010101010101010101010101010101010101|1|1024",
        output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "validation: valid") != NULL);
    assert(fa_registry_execute("app-sector-validate",
        "1|1|1|3|0|512|512|1|bad-digest|1|1024",
        output, sizeof(output)) == FA_ACTION_INVALID_ARGUMENT);
    assert(strstr(output, "digest_hex_64") != NULL);
    return 0;
}
