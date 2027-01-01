#ifndef DAK_NATIVE_DIAGNOSTICS_REDACT_H
#define DAK_NATIVE_DIAGNOSTICS_REDACT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DIAGNOSTICS_ENV_MAX_BYTES 65536U
#define DAK_DIAGNOSTICS_ENV_MAX_ENTRIES 1024U
#define DAK_DIAGNOSTICS_ENV_MAX_KEY_BYTES 128U

typedef enum DakDiagnosticsRedactStatus {
    DAK_DIAGNOSTICS_REDACT_OK = 0,
    DAK_DIAGNOSTICS_REDACT_INVALID_ARGUMENT = -1,
    DAK_DIAGNOSTICS_REDACT_INPUT_LIMIT = -2,
    DAK_DIAGNOSTICS_REDACT_MALFORMED_INPUT = -3,
    DAK_DIAGNOSTICS_REDACT_OUTPUT_TOO_SMALL = -4
} DakDiagnosticsRedactStatus;

/*
 * Convert a NUL-separated environment block to KEY=[REDACTED] lines.
 * No values are copied, regardless of variable name. The input and output
 * buffers must not overlap. output_bytes excludes the final NUL byte.
 */
DakDiagnosticsRedactStatus dak_diagnostics_redact_environment_v1(
    const void *environment,
    size_t environment_bytes,
    char *output,
    size_t output_capacity,
    size_t *output_bytes
);

#ifdef __cplusplus
}
#endif

#endif