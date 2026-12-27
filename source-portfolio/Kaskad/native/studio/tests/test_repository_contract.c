#ifdef NDEBUG
#undef NDEBUG
#endif

#include "kaskad/repository.h"

#include <assert.h>

int main(void)
{
    assert(ks_repository_directory_excluded(".git"));
    assert(ks_repository_directory_excluded("build"));
    assert(ks_repository_directory_excluded("node_modules"));
    assert(ks_repository_directory_excluded("__pycache__"));
    assert(!ks_repository_directory_excluded(".github"));
    assert(!ks_repository_directory_excluded(".vhs"));
    assert(!ks_repository_directory_excluded("docs"));
    assert(ks_repository_file_allowed("docs/INDEX.md"));
    assert(ks_repository_file_allowed("src/kaskad_k3/core.py"));
    assert(ks_repository_file_allowed("examples/main.rpr"));
    assert(ks_repository_file_allowed("native/studio/src/main.c"));
    assert(!ks_repository_file_allowed("../README.md"));
    assert(!ks_repository_file_allowed("build/output.exe"));
    assert(!ks_repository_file_allowed("archive.zip"));
    return 0;
}
