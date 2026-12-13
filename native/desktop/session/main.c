#define _POSIX_C_SOURCE 200809L

#include "session_contract.h"

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define SYSTEMCTL_PATH "/usr/bin/systemctl"
#define DEFAULT_COMPOSITOR "/usr/bin/duckos-mora-x11"
#define DEFAULT_BROWSER "/usr/bin/firefox-esr"
#define DEFAULT_MORA_ROOT "/usr/share/duckos/mora"
#define START_TIMEOUT_SECONDS 30

static volatile sig_atomic_t session_running = 1;

static void request_stop(int signal_number) {
    (void)signal_number;
    session_running = 0;
}

static const char *environment_or_default(const char *name, const char *fallback) {
    const char *value = getenv(name);
    return value && value[0] != '\0' ? value : fallback;
}

static int run_command(char *const arguments[]) {
    pid_t child = fork();
    int status = 0;

    if (child < 0) {
        perror("DuckOS session: fork");
        return -1;
    }
    if (child == 0) {
        execv(arguments[0], arguments);
        perror("DuckOS session: exec systemctl");
        _exit(127);
    }

    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("DuckOS session: waitpid");
            return -1;
        }
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return -1;
}

static int systemctl_user(const char *verb, const char *unit) {
    char *arguments[] = {
        (char *)SYSTEMCTL_PATH,
        (char *)"--user",
        (char *)verb,
        (char *)"--quiet",
        (char *)unit,
        NULL
    };
    return run_command(arguments);
}

static int import_session_environment(void) {
    char *arguments[12];
    size_t count = 0U;

    arguments[count++] = (char *)SYSTEMCTL_PATH;
    arguments[count++] = (char *)"--user";
    arguments[count++] = (char *)"import-environment";
    arguments[count++] = (char *)"DISPLAY";
    arguments[count++] = (char *)"XDG_RUNTIME_DIR";
    arguments[count++] = (char *)"XDG_SESSION_TYPE";
    arguments[count++] = (char *)"XDG_CURRENT_DESKTOP";
    if (getenv("XAUTHORITY")) {
        arguments[count++] = (char *)"XAUTHORITY";
    }
    arguments[count] = NULL;
    return run_command(arguments);
}

static void pause_briefly(void) {
    const struct timespec delay = {.tv_sec = 0, .tv_nsec = 500000000L};
    while (nanosleep(&delay, NULL) < 0 && errno == EINTR && session_running) {
        /* Recheck the stop flag after a signal. */
    }
}

static bool all_units_active(void) {
    return systemctl_user("is-active", "duckos-mora-web.service") == 0 &&
           systemctl_user("is-active", "duckos-mora-compositor.service") == 0 &&
           systemctl_user("is-active", "duckos-mora-browser.service") == 0;
}

static bool any_unit_failed(void) {
    return systemctl_user("is-failed", "duckos-mora-web.service") == 0 ||
           systemctl_user("is-failed", "duckos-mora-compositor.service") == 0 ||
           systemctl_user("is-failed", "duckos-mora-browser.service") == 0;
}

static int stop_session_target(void) {
    char *arguments[] = {
        (char *)SYSTEMCTL_PATH,
        (char *)"--user",
        (char *)"stop",
        (char *)"duckos-session.target",
        NULL
    };
    return run_command(arguments);
}

static int run_graphical_session(void) {
    char *show_environment[] = {
        (char *)SYSTEMCTL_PATH, (char *)"--user", (char *)"show-environment", NULL
    };
    char *reset_failed[] = {
        (char *)SYSTEMCTL_PATH, (char *)"--user", (char *)"reset-failed",
        (char *)"duckos-mora-web.service",
        (char *)"duckos-mora-compositor.service",
        (char *)"duckos-mora-browser.service", NULL
    };
    char *start_target[] = {
        (char *)SYSTEMCTL_PATH, (char *)"--user", (char *)"start",
        (char *)"duckos-session.target", NULL
    };
    unsigned int elapsed;

    if (getenv("DISPLAY") == NULL || getenv("DISPLAY")[0] == '\0') {
        fprintf(stderr, "DuckOS session: DISPLAY was not provided by the display manager\n");
        return 1;
    }
    if (setenv("XDG_SESSION_TYPE", "x11", 1) != 0 ||
        setenv("XDG_CURRENT_DESKTOP", "DuckOS", 1) != 0 ||
        setenv("XDG_SESSION_DESKTOP", "duckos", 1) != 0 ||
        setenv("DESKTOP_SESSION", "duckos", 1) != 0) {
        perror("DuckOS session: setenv");
        return 1;
    }

    if (run_command(show_environment) != 0) {
        fprintf(stderr,
                "DuckOS session: the per-user systemd manager is unavailable; "
                "check pam_systemd and logind\n");
        return 1;
    }
    if (import_session_environment() != 0) {
        fprintf(stderr, "DuckOS session: could not import the X11 environment into systemd --user\n");
        return 1;
    }
    (void)run_command(reset_failed);
    if (run_command(start_target) != 0) {
        fprintf(stderr, "DuckOS session: systemd could not start duckos-session.target\n");
        (void)stop_session_target();
        return 1;
    }

    for (elapsed = 0U; elapsed < START_TIMEOUT_SECONDS * 2U && session_running; elapsed++) {
        if (all_units_active()) {
            puts("DuckOS Mora graphical session is active.");
            break;
        }
        if (any_unit_failed()) {
            fprintf(stderr, "DuckOS session: a required Mora service entered the failed state\n");
            (void)stop_session_target();
            return 1;
        }
        pause_briefly();
    }

    if (!session_running || !all_units_active()) {
        fprintf(stderr, "DuckOS session: graphical services did not become ready within %u seconds\n",
                START_TIMEOUT_SECONDS);
        (void)stop_session_target();
        return 1;
    }

    while (session_running && all_units_active()) {
        pause_briefly();
    }

    (void)stop_session_target();
    puts("DuckOS Mora graphical session stopped.");
    return 0;
}

int main(int argc, char **argv) {
    duckos_session_config config = {
        .display = getenv("DISPLAY"),
        .compositor_path = environment_or_default("DUCKOS_COMPOSITOR", DEFAULT_COMPOSITOR),
        .browser_path = environment_or_default("DUCKOS_BROWSER", DEFAULT_BROWSER),
        .mora_root = environment_or_default("DUCKOS_MORA_ROOT", DEFAULT_MORA_ROOT)
    };
    char detail[256];
    duckos_session_status result;

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("DuckOS Mora session supervisor 1.0.0");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--check") == 0) {
        result = duckos_session_validate(&config, detail, sizeof(detail));
        if (result != DUCKOS_SESSION_OK) {
            fprintf(stderr, "DuckOS session preflight (%s): %s\n",
                    duckos_session_status_name(result), detail);
            return 1;
        }
        printf("DuckOS session preflight passed: %s\n", detail);
        return 0;
    }
    if (argc != 1) {
        fprintf(stderr, "Usage: %s [--check|--version]\n", argv[0]);
        return 2;
    }
    if (geteuid() == 0) {
        fprintf(stderr, "DuckOS session: refusing to start the desktop as root\n");
        return 1;
    }

    result = duckos_session_validate(&config, detail, sizeof(detail));
    if (result != DUCKOS_SESSION_OK) {
        fprintf(stderr, "DuckOS session preflight (%s): %s\n",
                duckos_session_status_name(result), detail);
        return 1;
    }

    (void)signal(SIGINT, request_stop);
    (void)signal(SIGTERM, request_stop);
    return run_graphical_session();
}
