#ifndef DAK_BOOT_LOG_ASSERT_H
#define DAK_BOOT_LOG_ASSERT_H

#include <stddef.h>
#include <stdio.h>

#define DAK_BOOT_LOG_MAX_MARKERS 16U

typedef enum {
    DAK_BOOT_LOG_OK = 0,
    DAK_BOOT_LOG_MISSING_REQUIRED,
    DAK_BOOT_LOG_FORBIDDEN_FOUND,
    DAK_BOOT_LOG_INVALID_ARGUMENT,
    DAK_BOOT_LOG_IO_ERROR,
    DAK_BOOT_LOG_LINE_TOO_LONG
} dak_boot_log_status;

typedef struct {
    const char *required[DAK_BOOT_LOG_MAX_MARKERS];
    size_t required_count;
    const char *forbidden[DAK_BOOT_LOG_MAX_MARKERS];
    size_t forbidden_count;
} dak_boot_log_policy;

typedef struct {
    size_t line_count;
    size_t missing_required_index;
    size_t forbidden_index;
    size_t forbidden_line;
} dak_boot_log_result;

/* Reads a bounded serial log. Missing success markers are pending, not success. */
dak_boot_log_status dak_boot_log_validate(
    FILE *log, const dak_boot_log_policy *policy, dak_boot_log_result *result);

const char *dak_boot_log_status_name(dak_boot_log_status status);

#endif
