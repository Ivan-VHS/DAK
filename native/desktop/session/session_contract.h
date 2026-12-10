#ifndef DUCKOS_SESSION_CONTRACT_H
#define DUCKOS_SESSION_CONTRACT_H

#include <stddef.h>

typedef enum duckos_session_status {
    DUCKOS_SESSION_OK = 0,
    DUCKOS_SESSION_BAD_ARGUMENT = 1,
    DUCKOS_SESSION_BAD_DISPLAY = 2,
    DUCKOS_SESSION_BAD_COMPOSITOR = 3,
    DUCKOS_SESSION_BAD_BROWSER = 4,
    DUCKOS_SESSION_BAD_MORA_ROOT = 5
} duckos_session_status;

typedef struct duckos_session_config {
    const char *display;
    const char *compositor_path;
    const char *browser_path;
    const char *mora_root;
} duckos_session_config;

duckos_session_status duckos_session_validate(
    const duckos_session_config *config,
    char *detail,
    size_t detail_capacity
);

const char *duckos_session_status_name(duckos_session_status status);

#endif
