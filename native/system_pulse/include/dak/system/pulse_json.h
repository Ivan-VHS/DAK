#ifndef DAK_SYSTEM_PULSE_JSON_H
#define DAK_SYSTEM_PULSE_JSON_H

#include <stddef.h>

#include "dak/system/pulse.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_JSON_MAX_BYTES 768u

typedef enum dak_system_pulse_json_status {
    DAK_SYSTEM_PULSE_JSON_OK = 0,
    DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT = -2,
    DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL = -3,
    DAK_SYSTEM_PULSE_JSON_FORMAT_ERROR = -4
} dak_system_pulse_json_status;

/*
 * Format a validated System Pulse snapshot as deterministic JSON.
 *
 * This is a user-space/tooling adapter: it uses the C library formatter and
 * performs no kernel, service-manager, device or hardware access. The caller
 * owns all storage. The output includes a trailing newline and NUL byte.
 *
 * On BUFFER_TOO_SMALL, required_size receives the exact capacity needed,
 * including the NUL byte, and output remains unchanged. On invalid input,
 * both output and required_size remain unchanged.
 *
 * snapshot, output and required_size must refer to distinct storage regions.
 */
dak_system_pulse_json_status dak_system_pulse_json_format(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *output,
    size_t output_capacity,
    size_t *required_size
);

const char *dak_system_pulse_json_status_name(
    dak_system_pulse_json_status status
);

#ifdef __cplusplus
}
#endif

#endif
