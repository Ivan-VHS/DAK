#include "boot_log_assert.h"

#include <stdio.h>
#include <string.h>

static void usage(const char *program) {
    fprintf(stderr,
        "Usage: %s --log FILE --require MARKER [--require MARKER ...] "
        "[--forbid PATTERN ...]\n", program);
}

int main(int argc, char **argv) {
    const char *log_path = NULL;
    dak_boot_log_policy policy = {0};
    dak_boot_log_result result;
    FILE *log;
    dak_boot_log_status status;

    for (int index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--log") == 0 && index + 1 < argc) {
            log_path = argv[++index];
        } else if (strcmp(argv[index], "--require") == 0 && index + 1 < argc) {
            if (policy.required_count >= DAK_BOOT_LOG_MAX_MARKERS) {
                fprintf(stderr, "too many required markers\n");
                return 3;
            }
            policy.required[policy.required_count++] = argv[++index];
        } else if (strcmp(argv[index], "--forbid") == 0 && index + 1 < argc) {
            if (policy.forbidden_count >= DAK_BOOT_LOG_MAX_MARKERS) {
                fprintf(stderr, "too many forbidden patterns\n");
                return 3;
            }
            policy.forbidden[policy.forbidden_count++] = argv[++index];
        } else {
            usage(argv[0]);
            return 3;
        }
    }

    if (log_path == NULL || policy.required_count == 0U) {
        usage(argv[0]);
        return 3;
    }
    log = fopen(log_path, "rb");
    if (log == NULL) {
        perror(log_path);
        return 3;
    }
    status = dak_boot_log_validate(log, &policy, &result);
    if (fclose(log) != 0 && status == DAK_BOOT_LOG_OK) {
        perror("closing serial log");
        return 3;
    }

    if (status == DAK_BOOT_LOG_OK) {
        printf("PASS: %zu serial lines; %zu required markers; no forbidden patterns\n",
               result.line_count, policy.required_count);
        return 0;
    }
    if (status == DAK_BOOT_LOG_MISSING_REQUIRED) {
        fprintf(stderr, "PENDING: required marker not present: %s\n",
                policy.required[result.missing_required_index]);
        return 1;
    }
    if (status == DAK_BOOT_LOG_FORBIDDEN_FOUND) {
        fprintf(stderr, "FAIL: forbidden pattern '%s' on serial line %zu\n",
                policy.forbidden[result.forbidden_index], result.forbidden_line);
        return 2;
    }
    fprintf(stderr, "FAIL: serial validation: %s\n", dak_boot_log_status_name(status));
    return 3;
}
