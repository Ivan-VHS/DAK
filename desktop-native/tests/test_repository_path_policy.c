#include "repository_path_policy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int expect_status(const char *path,
                         dak_repository_path_status expected,
                         const char *label)
{
    const dak_repository_path_status actual = dak_repository_path_validate(path);
    if (actual != expected) {
        fprintf(stderr, "%s: expected %s, got %s\n",
                label,
                dak_repository_path_status_name(expected),
                dak_repository_path_status_name(actual));
        return 1;
    }
    return 0;
}

int main(void)
{
    char long_path[4098];
    int failures = 0;

    failures += expect_status("control-center/catalog.json", DAK_REPOSITORY_PATH_VALID, "catalogue");
    failures += expect_status("desktop/demo/index.html", DAK_REPOSITORY_PATH_VALID, "demo preview");
    failures += expect_status("docs/Українська.md", DAK_REPOSITORY_PATH_VALID, "UTF-8 path");
    failures += expect_status(".github/workflows/ci.yml", DAK_REPOSITORY_PATH_VALID, "hidden directory");

    failures += expect_status(NULL, DAK_REPOSITORY_PATH_EMPTY, "null path");
    failures += expect_status("", DAK_REPOSITORY_PATH_EMPTY, "empty path");
    failures += expect_status("../outside", DAK_REPOSITORY_PATH_TRAVERSAL, "parent traversal");
    failures += expect_status("src/../outside", DAK_REPOSITORY_PATH_TRAVERSAL, "nested traversal");
    failures += expect_status(".", DAK_REPOSITORY_PATH_INVALID_SEGMENT, "dot segment");
    failures += expect_status("src//kernel.c", DAK_REPOSITORY_PATH_INVALID_SEGMENT, "empty segment");
    failures += expect_status("src/", DAK_REPOSITORY_PATH_INVALID_SEGMENT, "trailing slash");
    failures += expect_status("/etc/passwd", DAK_REPOSITORY_PATH_ABSOLUTE, "POSIX absolute");
    failures += expect_status("C:/Windows/system.ini", DAK_REPOSITORY_PATH_ABSOLUTE, "drive absolute");
    failures += expect_status("\\\\server\\share", DAK_REPOSITORY_PATH_ABSOLUTE, "UNC absolute");
    failures += expect_status("src\\kernel.c", DAK_REPOSITORY_PATH_INVALID_CHARACTER, "backslash");
    failures += expect_status("src/file:name.c", DAK_REPOSITORY_PATH_INVALID_CHARACTER, "reserved colon");
    failures += expect_status("src/file\nname.c", DAK_REPOSITORY_PATH_INVALID_CHARACTER, "control character");

    memset(long_path, 'x', sizeof(long_path));
    long_path[sizeof(long_path) - 1u] = '\0';
    failures += expect_status(long_path, DAK_REPOSITORY_PATH_TOO_LONG, "overlong path");

    if (failures != 0) {
        fprintf(stderr, "repository path policy: %d failure(s)\n", failures);
        return EXIT_FAILURE;
    }

    puts("repository path policy: PASS");
    return EXIT_SUCCESS;
}
