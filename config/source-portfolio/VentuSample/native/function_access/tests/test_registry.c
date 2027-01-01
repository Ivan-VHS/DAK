#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivh/function_access.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];
    char output[1024];

    (void)remove("function-access-generated.wav");
    (void)remove("function-access-processed.wav");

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
    assert(fa_registry_action_available("wav-inspect") == 1);
    assert(fa_registry_action_available("tone-generate") == 1);
    assert(fa_registry_action_available("wav-process") == 1);
    assert(fa_registry_action_available("ivh-id-that-does-not-exist") == 0);
    assert(fa_registry_execute("ivh-id-that-does-not-exist", "", output,
                               sizeof(output)) == FA_ACTION_NOT_FOUND);
    assert(strstr(output, "Unknown function ID") != NULL);

    assert(fa_registry_execute("tone-generate",
        "function-access-generated.wav|22050|2|440|0.05",
        output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "Native C tone generated") != NULL);
    assert(fa_registry_execute("wav-inspect", "function-access-generated.wav",
        output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "WAV inspection completed") != NULL);
    assert(fa_registry_execute("wav-process",
        "function-access-generated.wav|function-access-processed.wav|gain|-6",
        output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "offline WAV processing completed") != NULL);
    assert(fa_registry_execute("tone-generate",
        "function-access-generated.wav|22050|2|440|0.05",
        output, sizeof(output)) == FA_ACTION_FAILED);
    assert(fa_registry_execute("wav-process",
        "function-access-generated.wav|function-access-generated.wav|gain|-6",
        output, sizeof(output)) == FA_ACTION_INVALID_ARGUMENT);
    (void)remove("function-access-generated.wav");
    (void)remove("function-access-processed.wav");
    return 0;
}
