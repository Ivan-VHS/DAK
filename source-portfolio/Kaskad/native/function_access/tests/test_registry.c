#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivh/function_access.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static FILE *open_fixture(const char *path)
{
#ifdef _MSC_VER
    FILE *file = NULL;
    if (fopen_s(&file, path, "wb") != 0) return NULL;
    return file;
#else
    return fopen(path, "wb");
#endif
}

int main(void)
{
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *matches[8];
    char output[4096];
    const char *fixture = "kaskad-function-access-fixture.md";
    FILE *file;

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
    assert(fa_registry_action_available("document-search") == 1);
    assert(fa_registry_action_available("ivh-id-that-does-not-exist") == 0);
    assert(fa_registry_execute("ivh-id-that-does-not-exist", "", output,
                               sizeof(output)) == FA_ACTION_NOT_FOUND);
    assert(strstr(output, "Unknown function ID") != NULL);

    file = open_fixture(fixture);
    assert(file != NULL);
    assert(fputs("Claim K3-101 requires a proof.\n"
                 "This second line contains no matching claim.\n"
                 "Theorem K3-102 has an independent review.\n", file) >= 0);
    assert(fclose(file) == 0);
    {
        char request[1024];
        (void)snprintf(request, sizeof(request), "%s\ntheorem", fixture);
        assert(fa_registry_execute("document-search", request,
            output, sizeof(output)) == FA_ACTION_OK);
    }
    assert(strstr(output, "Matches: 1") != NULL);
    assert(strstr(output, "Theorem K3-102") != NULL);
    assert(fa_registry_execute("document-search", fixture,
        output, sizeof(output)) == FA_ACTION_INVALID_ARGUMENT);
    (void)remove(fixture);
    return 0;
}
