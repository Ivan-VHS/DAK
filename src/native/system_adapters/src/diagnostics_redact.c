#include "dak/native/diagnostics_redact.h"

#include <stdint.h>
#include <string.h>

static int key_first(unsigned char value) {
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           value == (unsigned char)'_';
}

static int key_rest(unsigned char value) {
    return key_first(value) ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9');
}

static int ranges_overlap(const void *left, size_t left_bytes,
                          const void *right, size_t right_bytes) {
    uintptr_t left_start = (uintptr_t)left;
    uintptr_t right_start = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_bytes == 0U || right_bytes == 0U) return 0;
    if (left_bytes > (size_t)(UINTPTR_MAX - left_start) ||
        right_bytes > (size_t)(UINTPTR_MAX - right_start)) return 1;
    left_end = left_start + (uintptr_t)left_bytes;
    right_end = right_start + (uintptr_t)right_bytes;
    return left_start < right_end && right_start < left_end;
}

static DakDiagnosticsRedactStatus inspect_environment(
    const unsigned char *environment,
    size_t environment_bytes,
    size_t *required_bytes
) {
    size_t cursor = 0U;
    size_t required = 0U;
    size_t entries = 0U;

    if (required_bytes == NULL) return DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT;
    *required_bytes = 0U;
    if (environment_bytes > DAK_DIAGNOSTICS_ENV_MAX_BYTES) {
        return DAK_DIAGNOSTICS_REDACT_INPUT_LIMIT;
    }
    if (environment_bytes != 0U && environment == NULL) {
        return DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT;
    }

    while (cursor < environment_bytes) {
        const size_t start = cursor;
        const unsigned char *terminator;
        const unsigned char *record;
        size_t record_bytes;
        size_t key_bytes;
        size_t line_bytes;

        terminator = (const unsigned char *)memchr(
            environment + cursor, 0, environment_bytes - cursor);
        if (terminator == NULL) return DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT;
        cursor = (size_t)(terminator - environment);
        record = environment + start;
        record_bytes = cursor - start;
        ++cursor;

        if (record_bytes == 0U) {
            if (cursor == environment_bytes) break;
            return DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT;
        }
        if (++entries > DAK_DIAGNOSTICS_ENV_MAX_ENTRIES) {
            return DAK_DIAGNOSTICS_REDACT_INPUT_LIMIT;
        }

        terminator = (const unsigned char *)memchr(record, '=', record_bytes);
        if (terminator == NULL) return DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT;
        key_bytes = (size_t)(terminator - record);
        if (key_bytes == 0U || key_bytes > DAK_DIAGNOSTICS_ENV_MAX_KEY_BYTES ||
            !key_first(record[0])) {
            return DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT;
        }
        for (size_t i = 1U; i < key_bytes; ++i) {
            if (!key_rest(record[i])) return DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT;
        }

        line_bytes = key_bytes + sizeof("=[REDACTED]\n") - 1U;
        if (required > SIZE_MAX - line_bytes) {
            return DAK_DIAGNOSTICS_REDACT_INPUT_LIMIT;
        }
        required += line_bytes;
    }

    *required_bytes = required;
    return DAK_DIAGNOSTICS_REDACT_OK;
}

DakDiagnosticsRedactStatus dak_diagnostics_redact_environment_v1(
    const void *environment,
    size_t environment_bytes,
    char *output,
    size_t output_capacity,
    size_t *output_bytes
) {
    static const char redacted[] = "=[REDACTED]\n";
    const unsigned char *input = (const unsigned char *)environment;
    size_t required = 0U;
    size_t cursor = 0U;
    size_t written = 0U;
    DakDiagnosticsRedactStatus status;

    if (output_bytes == NULL) return DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT;
    *output_bytes = 0U;
    if (output_capacity != 0U && output == NULL) {
        return DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT;
    }
    if (ranges_overlap(environment, environment_bytes, output, output_capacity)) {
        return DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT;
    }

    status = inspect_environment(input, environment_bytes, &required);
    if (status != DAK_DIAGNOSTICS_REDACT_OK) {
        if (output != NULL && output_capacity != 0U) output[0] = '\0';
        return status;
    }
    *output_bytes = required;
    if (required == SIZE_MAX || output_capacity < required + 1U) {
        if (output != NULL && output_capacity != 0U) output[0] = '\0';
        return DAK_DIAGNOSTICS_REDACT_OUTPUT_TOO_SMALL;
    }

    while (cursor < environment_bytes) {
        const unsigned char *record = input + cursor;
        const unsigned char *terminator = (const unsigned char *)memchr(
            record, 0, environment_bytes - cursor);
        size_t record_bytes = (size_t)(terminator - record);
        const unsigned char *equals = (const unsigned char *)memchr(
            record, '=', record_bytes);
        size_t key_bytes = (size_t)(equals - record);

        if (record_bytes == 0U) break;
        memcpy(output + written, record, key_bytes);
        written += key_bytes;
        memcpy(output + written, redacted, sizeof(redacted) - 1U);
        written += sizeof(redacted) - 1U;
        cursor += record_bytes + 1U;
    }
    output[written] = '\0';
    *output_bytes = written;
    return DAK_DIAGNOSTICS_REDACT_OK;
}