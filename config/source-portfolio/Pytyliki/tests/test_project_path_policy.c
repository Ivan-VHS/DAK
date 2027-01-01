#include "project_path_policy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int expect_status(const char *path,
                         pl_project_path_status expected,
                         const char *label)
{
    const pl_project_path_status actual = pl_project_path_validate(path);
    if (actual != expected) {
        fprintf(stderr, "%s: expected %s, received %s\n",
                label,
                pl_project_path_status_name(expected),
                pl_project_path_status_name(actual));
        return 1;
    }
    return 0;
}

int main(void)
{
    char long_path[4098];
    int failures = 0;

    failures += expect_status("src/cli.c", PL_PROJECT_PATH_VALID, "source file");
    failures += expect_status("control-center/catalog.json", PL_PROJECT_PATH_VALID, "catalog file");
    failures += expect_status(".github/workflows/ci.yml", PL_PROJECT_PATH_VALID, "hidden directory");
    failures += expect_status("docs/Українська.md", PL_PROJECT_PATH_VALID, "UTF-8 path");

    failures += expect_status(NULL, PL_PROJECT_PATH_EMPTY, "null path");
    failures += expect_status("", PL_PROJECT_PATH_EMPTY, "empty path");
    failures += expect_status("../outside.txt", PL_PROJECT_PATH_TRAVERSAL, "parent traversal");
    failures += expect_status("src/../outside.txt", PL_PROJECT_PATH_TRAVERSAL, "nested traversal");
    failures += expect_status(".", PL_PROJECT_PATH_INVALID_SEGMENT, "dot segment");
    failures += expect_status("./src/cli.c", PL_PROJECT_PATH_INVALID_SEGMENT, "leading dot segment");
    failures += expect_status("src//cli.c", PL_PROJECT_PATH_INVALID_SEGMENT, "empty segment");
    failures += expect_status("src/", PL_PROJECT_PATH_INVALID_SEGMENT, "trailing separator");
    failures += expect_status("/etc/passwd", PL_PROJECT_PATH_ABSOLUTE, "POSIX absolute path");
    failures += expect_status("C:/Windows/system.ini", PL_PROJECT_PATH_ABSOLUTE, "drive absolute path");
    failures += expect_status("\\\\server\\share", PL_PROJECT_PATH_ABSOLUTE, "UNC path");
    failures += expect_status("src\\cli.c", PL_PROJECT_PATH_INVALID_CHARACTER, "backslash separator");
    failures += expect_status("src/file:name.c", PL_PROJECT_PATH_INVALID_CHARACTER, "reserved colon");
    failures += expect_status("src/file\nname.c", PL_PROJECT_PATH_INVALID_CHARACTER, "control character");

    memset(long_path, 'a', sizeof(long_path));
    long_path[sizeof(long_path) - 1u] = '\0';
    failures += expect_status(long_path, PL_PROJECT_PATH_TOO_LONG, "oversized path");

    if (failures != 0) {
        fprintf(stderr, "project path policy: %d failure(s)\n", failures);
        return EXIT_FAILURE;
    }

    puts("project path policy: PASS");
    return EXIT_SUCCESS;
}
