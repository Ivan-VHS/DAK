#ifdef NDEBUG
#undef NDEBUG
#endif

#include "kaskad/studio_catalog.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    size_t count = 0u;
    size_t index;
    const ks_section *sections = ks_studio_sections(&count);

    assert(ks_studio_catalog_validate());
    assert(sections != NULL);
    assert(count == (size_t)KS_SECTION_COUNT);
    assert(ks_studio_section_find(KS_SECTION_ALGEBRA) != NULL);
    assert(strcmp(ks_studio_section_find(KS_SECTION_ALGEBRA)->relative_path,
                  "docs/04-algebra-and-topology") == 0);
    assert(strcmp(ks_studio_section_find(KS_SECTION_CROSSWALKS)->relative_path,
                  "docs/05-classical-crosswalk") == 0);
    assert(strcmp(ks_studio_section_find(KS_SECTION_APPLIED_MODELS)->relative_path,
                  "docs/07-applied-models") == 0);
    assert(ks_studio_section_find(KS_SECTION_PROOFS) != NULL);
    assert(strcmp(ks_studio_section_find(KS_SECTION_PROOFS)->relative_path,
                  "docs/03-proofs-and-theorems") == 0);
    assert(ks_studio_section_find((ks_section_id)-1) == NULL);
    assert(ks_studio_relative_path_valid(""));
    assert(ks_studio_relative_path_valid("docs/K3_CANONICAL_SYNTAX.md"));
    assert(ks_studio_relative_path_valid("native\\studio\\src\\main.c"));
    assert(!ks_studio_relative_path_valid("../secret.txt"));
    assert(!ks_studio_relative_path_valid("docs/../../secret.txt"));
    assert(!ks_studio_relative_path_valid("/absolute/path"));
    assert(!ks_studio_relative_path_valid("C:\\secret.txt"));
    assert(!ks_studio_relative_path_valid("docs\\..\\secret.txt"));
    assert(ks_studio_is_source_extension("docs/INDEX.md"));
    assert(ks_studio_is_source_extension("src/main.c"));
    assert(ks_studio_is_source_extension("examples/main.rpr"));
    assert(ks_studio_is_source_extension("CMakeLists.txt"));
    assert(ks_studio_is_source_extension(".github/workflows/ci.yml"));
    assert(ks_studio_is_source_extension("frontend/App.tsx"));
    assert(ks_studio_is_source_extension(".gitignore"));
    assert(!ks_studio_is_source_extension("program.exe"));
    assert(!ks_studio_is_source_extension("archive.zip"));

    for (index = 0u; index < count; ++index) {
        assert(sections[index].label[0] != '\0');
        assert(ks_studio_relative_path_valid(sections[index].relative_path));
    }
    return 0;
}
