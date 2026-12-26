#ifndef DAK_SYSTEM_PULSE_JSON_H
#define DAK_SYSTEM_PULSE_JSON_H

#include <stddef.h>

#include "dak/system/pulse.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_JSON_VERSION 1u

typedef enum dak_system_pulse_json_status {
    DAK_SYSTEM_PULSE_JSON_OK = 0,
    DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT = -2,
    DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL = -3
} dak_system_pulse_json_status;

/*
 * Encode a validated System Pulse snapshot as deterministic compact JSON.
 *
 * `required_capacity` is mandatory and receives the buffer size including
 * the trailing NUL. A sizing-only call uses buffer == NULL and capacity == 0;
 * it returns BUFFER_TOO_SMALL with the required capacity. A short buffer is
 * never modified. The encoder performs no allocation, I/O, locking or syscalls.
 */
dak_system_pulse_json_status dak_system_pulse_json_encode_v1(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t capacity,
    size_t *required_capacity
);

const char *dak_system_pulse_json_status_name(
    dak_system_pulse_json_status status
);

#ifdef __cplusplus
}
#endif

#endif
