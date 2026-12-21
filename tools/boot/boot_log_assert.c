#include "boot_log_assert.h"

#include <stdint.h>
#include <string.h>

#define DAK_BOOT_LOG_LINE_BYTES 4096U
#define DAK_BOOT_LOG_MARKER_BYTES 256U

static size_t bounded_length(const char *text, size_t limit) {
    size_t length = 0U;
    if (text == NULL) return limit + 1U;
    while (length < limit && text[length] != '\0') ++length;
    return length;
}

static int policy_valid(const dak_boot_log_policy *policy) {
    if (policy == NULL || policy->required_count == 0U ||
        policy->required_count > DAK_BOOT_LOG_MAX_MARKERS ||
        policy->forbidden_count > DAK_BOOT_LOG_MAX_MARKERS) return 0;

    for (size_t i = 0U; i < policy->required_count; ++i) {
        const size_t length = bounded_length(policy->required[i], DAK_BOOT_LOG_MARKER_BYTES);
        if (length == 0U || length > DAK_BOOT_LOG_MARKER_BYTES) return 0;
    }
    for (size_t i = 0U; i < policy->forbidden_count; ++i) {
        const size_t length = bounded_length(policy->forbidden[i], DAK_BOOT_LOG_MARKER_BYTES);
        if (length == 0U || length > DAK_BOOT_LOG_MARKER_BYTES) return 0;
    }
    return 1;
}

static unsigned char ascii_lower(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int contains_case_insensitive(const char *text, const char *pattern) {
    const size_t text_length = strlen(text);
    const size_t pattern_length = strlen(pattern);
    if (pattern_length == 0U || pattern_length > text_length) return 0;
    for (size_t offset = 0U; offset <= text_length - pattern_length; ++offset) {
        size_t index = 0U;
        while (index < pattern_length &&
               ascii_lower((unsigned char)text[offset + index]) ==
                   ascii_lower((unsigned char)pattern[index])) {
            ++index;
        }
        if (index == pattern_length) return 1;
    }
    return 0;
}

dak_boot_log_status dak_boot_log_validate(
    FILE *log, const dak_boot_log_policy *policy, dak_boot_log_result *result) {
    char line[DAK_BOOT_LOG_LINE_BYTES];
    unsigned char found[DAK_BOOT_LOG_MAX_MARKERS] = {0U};

    if (result != NULL) {
        result->line_count = 0U;
        result->missing_required_index = SIZE_MAX;
        result->forbidden_index = SIZE_MAX;
        result->forbidden_line = 0U;
    }
    if (log == NULL || result == NULL || !policy_valid(policy)) {
        return DAK_BOOT_LOG_INVALID_ARGUMENT;
    }

    while (fgets(line, (int)sizeof(line), log) != NULL) {
        const size_t length = strlen(line);
        ++result->line_count;

        if (length == sizeof(line) - 1U &&
            (length == 0U || line[length - 1U] != '\n')) {
            const int next = fgetc(log);
            if (next != EOF) return DAK_BOOT_LOG_LINE_TOO_LONG;
            if (ferror(log)) return DAK_BOOT_LOG_IO_ERROR;
        }

        for (size_t i = 0U; i < policy->forbidden_count; ++i) {
            if (contains_case_insensitive(line, policy->forbidden[i])) {
                result->forbidden_index = i;
                result->forbidden_line = result->line_count;
                return DAK_BOOT_LOG_FORBIDDEN_FOUND;
            }
        }
        for (size_t i = 0U; i < policy->required_count; ++i) {
            if (found[i] == 0U && strstr(line, policy->required[i]) != NULL) {
                found[i] = 1U;
            }
        }
    }

    if (ferror(log)) return DAK_BOOT_LOG_IO_ERROR;
    for (size_t i = 0U; i < policy->required_count; ++i) {
        if (found[i] == 0U) {
            result->missing_required_index = i;
            return DAK_BOOT_LOG_MISSING_REQUIRED;
        }
    }
    return DAK_BOOT_LOG_OK;
}

const char *dak_boot_log_status_name(dak_boot_log_status status) {
    switch (status) {
    case DAK_BOOT_LOG_OK: return "ok";
    case DAK_BOOT_LOG_MISSING_REQUIRED: return "missing-required-marker";
    case DAK_BOOT_LOG_FORBIDDEN_FOUND: return "forbidden-marker";
    case DAK_BOOT_LOG_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_BOOT_LOG_IO_ERROR: return "io-error";
    case DAK_BOOT_LOG_LINE_TOO_LONG: return "line-too-long";
    }
    return "unknown";
}
