#include "kaskad/repository.h"
#include "kaskad/studio_catalog.h"

#include <stddef.h>
#include <string.h>

static int ascii_equal_folded(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        unsigned char a = (unsigned char)*left++;
        unsigned char b = (unsigned char)*right++;
        if (a >= (unsigned char)'A' && a <= (unsigned char)'Z') {
            a = (unsigned char)(a - (unsigned char)'A' + (unsigned char)'a');
        }
        if (b >= (unsigned char)'A' && b <= (unsigned char)'Z') {
            b = (unsigned char)(b - (unsigned char)'A' + (unsigned char)'a');
        }
        if (a != b) return 0;
    }
    return *left == '\0' && *right == '\0';
}

int ks_repository_directory_excluded(const char *name)
{
    static const char *const excluded[] = {
        ".git", "build", "node_modules", "__pycache__", ".venv",
        "venv", ".cache", ".idea", ".vs", "dist", "out",
        "target", "coverage", "site-packages", ".pytest_cache",
        ".mypy_cache", ".ruff_cache"
    };
    size_t index;
    if (name == NULL || name[0] == '\0') return 1;
    for (index = 0u; index < sizeof(excluded) / sizeof(excluded[0]); ++index) {
        if (ascii_equal_folded(name, excluded[index])) return 1;
    }
    return 0;
}

int ks_repository_file_allowed(const char *relative_path)
{
    if (!ks_studio_relative_path_valid(relative_path)) return 0;
    return ks_studio_is_source_extension(relative_path);
}
