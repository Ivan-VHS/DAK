#ifdef NDEBUG
#undef NDEBUG
#endif

#include "kaskad/workbench_catalog.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    size_t index;
    const kw_source *sources = kw_catalog_sources(&count);

    assert(kw_catalog_validate());
    assert(sources != NULL);
    assert(count >= 6u);
    assert(kw_catalog_find("research-index") != NULL);
    assert(strcmp(kw_catalog_find("k3-syntax")->path,
                  "docs/K3_CANONICAL_SYNTAX.md") == 0);
    assert(kw_catalog_find("native-function-catalog") != NULL);
    assert(kw_catalog_find("not-a-source") == NULL);
    assert(kw_catalog_find(NULL) == NULL);

    for (index = 0u; index < count; ++index) {
        assert(sources[index].id[0] != '\0');
        assert(sources[index].boundary[0] != '\0');
    }
    return 0;
}
