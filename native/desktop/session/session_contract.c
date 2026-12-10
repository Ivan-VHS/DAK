#define _POSIX_C_SOURCE 200809L

#include "session_contract.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void set_detail(char *detail, size_t capacity, const char *message) {
    if (detail && capacity > 0U) {
        (void)snprintf(detail, capacity, "%s", message);
    }
}

static bool is_local_display(const char *display) {
    const char *cursor = display;

    if (!cursor || cursor[0] == '\0') {
        return false;
    }
    if (cursor[0] == 'u' && cursor[1] == 'n' && cursor[2] == 'i' &&
        cursor[3] == 'x' && cursor[4] == '/') {
        cursor += 5;
    }
    if (*cursor != ':') {
        return false;
    }
    cursor++;
    if (!isdigit((unsigned char)*cursor)) {
        return false;
    }
    while (isdigit((unsigned char)*cursor)) {
        cursor++;
    }
    if (*cursor == '.') {
        cursor++;
        if (!isdigit((unsigned char)*cursor)) {
            return false;
        }
        while (isdigit((unsigned char)*cursor)) {
            cursor++;
        }
    }
    return *cursor == '\0';
}

static bool is_executable_file(const char *path) {
    struct stat info;

    return path && path[0] == '/' && stat(path, &info) == 0 &&
           S_ISREG(info.st_mode) && access(path, X_OK) == 0;
}

static bool is_mora_root(const char *path) {
    char index_path[4096];
    struct stat root_info;
    struct stat index_info;
    int written;

    if (!path || path[0] != '/' || stat(path, &root_info) != 0 ||
        !S_ISDIR(root_info.st_mode) || access(path, R_OK | X_OK) != 0) {
        return false;
    }

    written = snprintf(index_path, sizeof(index_path), "%s/index.html", path);
    if (written < 0 || (size_t)written >= sizeof(index_path)) {
        return false;
    }
    return stat(index_path, &index_info) == 0 && S_ISREG(index_info.st_mode) &&
           access(index_path, R_OK) == 0;
}

duckos_session_status duckos_session_validate(
    const duckos_session_config *config,
    char *detail,
    size_t detail_capacity
) {
    if (!config) {
        set_detail(detail, detail_capacity, "session configuration is missing");
        return DUCKOS_SESSION_BAD_ARGUMENT;
    }
    if (!is_local_display(config->display)) {
        set_detail(detail, detail_capacity,
                   "DISPLAY must identify a local X11 display such as :0 or unix/:0");
        return DUCKOS_SESSION_BAD_DISPLAY;
    }
    if (!is_executable_file(config->compositor_path)) {
        set_detail(detail, detail_capacity,
                   "the DuckOS X11 compositor is missing or not executable");
        return DUCKOS_SESSION_BAD_COMPOSITOR;
    }
    if (!is_executable_file(config->browser_path)) {
        set_detail(detail, detail_capacity,
                   "Firefox ESR is missing or not executable");
        return DUCKOS_SESSION_BAD_BROWSER;
    }
    if (!is_mora_root(config->mora_root)) {
        set_detail(detail, detail_capacity,
                   "the Mora web root must contain a readable index.html");
        return DUCKOS_SESSION_BAD_MORA_ROOT;
    }

    set_detail(detail, detail_capacity, "all graphical session prerequisites are present");
    return DUCKOS_SESSION_OK;
}

const char *duckos_session_status_name(duckos_session_status status) {
    switch (status) {
        case DUCKOS_SESSION_OK:
            return "ok";
        case DUCKOS_SESSION_BAD_ARGUMENT:
            return "bad-argument";
        case DUCKOS_SESSION_BAD_DISPLAY:
            return "bad-display";
        case DUCKOS_SESSION_BAD_COMPOSITOR:
            return "bad-compositor";
        case DUCKOS_SESSION_BAD_BROWSER:
            return "bad-browser";
        case DUCKOS_SESSION_BAD_MORA_ROOT:
            return "bad-mora-root";
        default:
            return "unknown";
    }
}
