#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivh/function_access.h"

#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];
    char output[16384];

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
    assert(fa_registry_action_available("cpu-profile") == 1);
    assert(fa_registry_action_available("processor-studio-run") == 1);
    assert(fa_registry_action_available("neuro-suite-contract-check") == 1);
    assert(fa_registry_action_available("neuro-suite-demo-infer") == 1);
    assert(fa_registry_action_available("ivh-id-that-does-not-exist") == 0);
    assert(fa_registry_execute("ivh-id-that-does-not-exist", "", output,
                               sizeof(output)) == FA_ACTION_NOT_FOUND);
    assert(strstr(output, "Unknown function ID") != NULL);
    assert(fa_registry_execute("cpu-suite-pro-78", "", output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "CPU Suite Pro: 78 registered descriptors") != NULL);
    assert(fa_registry_execute("processor-benchmark", "", output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "Checksum:") != NULL);
    {
        const fa_action_result result = fa_registry_execute(
            "processor-studio-catalog", "", output, sizeof(output));
        if (result != FA_ACTION_OK) {
            (void)fprintf(stderr, "Processor Studio catalog returned %s: %s\\n",
                fa_action_result_name(result), output);
        }
        assert(result == FA_ACTION_OK);
    }
    assert(strstr(output, "Processor Studio: 20 native logical domains") != NULL);
    assert(fa_registry_execute("processor-studio-run", "", output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "transaction: committed") != NULL);
    assert(fa_registry_execute("neuro-suite-contract-check", "", output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "All six default framework contracts validated") != NULL);
    assert(fa_registry_execute("neuro-suite-demo-infer", "", output, sizeof(output)) == FA_ACTION_OK);
    assert(strstr(output, "1.250000") != NULL);
    return 0;
}
