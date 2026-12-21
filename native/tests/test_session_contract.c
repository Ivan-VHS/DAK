#define _POSIX_C_SOURCE 200809L

#include "../desktop/session/session_contract.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void write_executable(const char *path) {
    const int descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0700);
    const char contents[] = "#!/bin/sh\nexit 0\n";

    assert(descriptor >= 0);
    assert(write(descriptor, contents, sizeof(contents) - 1U) ==
           (ssize_t)(sizeof(contents) - 1U));
    assert(close(descriptor) == 0);
    assert(chmod(path, 0700) == 0);
}

int main(void) {
    char fixture[] = "/tmp/duckos-session-test-XXXXXX";
    char compositor[512];
    char browser[512];
    char mora_root[512];
    char index_path[512];
    char detail[256];
    duckos_session_config config;
    duckos_session_status result;
    char *directory = mkdtemp(fixture);

    assert(directory != NULL);
    assert(snprintf(compositor, sizeof(compositor), "%s/compositor", directory) > 0);
    assert(snprintf(browser, sizeof(browser), "%s/browser", directory) > 0);
    assert(snprintf(mora_root, sizeof(mora_root), "%s/mora", directory) > 0);
    assert(snprintf(index_path, sizeof(index_path), "%s/index.html", mora_root) > 0);
    assert(mkdir(mora_root, 0700) == 0);

    write_executable(compositor);
    write_executable(browser);
    {
        const int descriptor = open(index_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        const char page[] = "<!doctype html><title>Mora</title>";
        assert(descriptor >= 0);
        assert(write(descriptor, page, sizeof(page) - 1U) ==
               (ssize_t)(sizeof(page) - 1U));
        assert(close(descriptor) == 0);
    }

    config.display = ":0";
    config.compositor_path = compositor;
    config.browser_path = browser;
    config.mora_root = mora_root;
    result = duckos_session_validate(&config, detail, sizeof(detail));
    assert(result == DUCKOS_SESSION_OK);
    assert(strstr(detail, "present") != NULL);

    config.display = "u";
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_DISPLAY);
    config.display = "localhost:10.0";
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_DISPLAY);
    config.display = "unix/:1.0";
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_OK);

    config.display = ":0";
    config.compositor_path = "/does/not/exist";
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_COMPOSITOR);

    config.compositor_path = compositor;
    config.browser_path = "/does/not/exist";
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_BROWSER);

    config.browser_path = browser;
    config.mora_root = directory;
    assert(duckos_session_validate(&config, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_MORA_ROOT);

    assert(duckos_session_validate(NULL, detail, sizeof(detail)) ==
           DUCKOS_SESSION_BAD_ARGUMENT);

    assert(unlink(index_path) == 0);
    assert(unlink(compositor) == 0);
    assert(unlink(browser) == 0);
    assert(rmdir(mora_root) == 0);
    assert(rmdir(directory) == 0);
    puts("DuckOS session contract tests passed.");
    return 0;
}
