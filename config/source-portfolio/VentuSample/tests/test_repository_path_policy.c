#include "repository_path_policy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int expect_status(const char *path,
                         ventu_repository_path_status expected,
                         const char *label)
{
    const ventu_repository_path_status actual = ventu_repository_path_validate(path);
    if (actual != expected) {
        fprintf(stderr, "%s: expected %s, got %s\n",
                label,
                ventu_repository_path_status_name(expected),
                ventu_repository_path_status_name(actual));
        return 1;
    }
    return 0;
}

int main(void)
{
    char long_path[4098];
    int failures = 0;

    failures += expect_status("control-center/catalog.json", VENTU_REPOSITORY_PATH_VALID, "catalogue");
    failures += expect_status("src/mainwindow.cpp", VENTU_REPOSITORY_PATH_VALID, "main window");
    failures += expect_status("docs/Українська.md", VENTU_REPOSITORY_PATH_VALID, "UTF-8 path");
    failures += expect_status(".github/workflows/quality.yml", VENTU_REPOSITORY_PATH_VALID, "hidden directory");

    failures += expect_status(NULL, VENTU_REPOSITORY_PATH_EMPTY, "null path");
    failures += expect_status("", VENTU_REPOSITORY_PATH_EMPTY, "empty path");
    failures += expect_status("../outside", VENTU_REPOSITORY_PATH_TRAVERSAL, "parent traversal");
    failures += expect_status("src/../outside", VENTU_REPOSITORY_PATH_TRAVERSAL, "nested traversal");
    failures += expect_status(".", VENTU_REPOSITORY_PATH_INVALID_SEGMENT, "dot segment");
    failures += expect_status("src//main.cpp", VENTU_REPOSITORY_PATH_INVALID_SEGMENT, "empty segment");
    failures += expect_status("src/", VENTU_REPOSITORY_PATH_INVALID_SEGMENT, "trailing slash");
    failures += expect_status("/etc/passwd", VENTU_REPOSITORY_PATH_ABSOLUTE, "POSIX absolute");
    failures += expect_status("C:/Windows/system.ini", VENTU_REPOSITORY_PATH_ABSOLUTE, "drive absolute");
    failures += expect_status("\\\\server\\share", VENTU_REPOSITORY_PATH_ABSOLUTE, "UNC absolute");
    failures += expect_status("src\\mainwindow.cpp", VENTU_REPOSITORY_PATH_INVALID_CHARACTER, "backslash");
    failures += expect_status("src/file:name.cpp", VENTU_REPOSITORY_PATH_INVALID_CHARACTER, "reserved colon");
    failures += expect_status("src/file\nname.cpp", VENTU_REPOSITORY_PATH_INVALID_CHARACTER, "control character");

    memset(long_path, 'x', sizeof(long_path));
    long_path[sizeof(long_path) - 1u] = '\0';
    failures += expect_status(long_path, VENTU_REPOSITORY_PATH_TOO_LONG, "overlong path");

    if (failures != 0) {
        fprintf(stderr, "VentuSample repository path policy: %d failure(s)\n", failures);
        return EXIT_FAILURE;
    }
    puts("VentuSample repository path policy: PASS");
    return EXIT_SUCCESS;
}
