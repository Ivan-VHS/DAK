#ifndef DAK_SYSTEM_PULSE_JSON_H
#define DAK_SYSTEM_PULSE_JSON_H

#include <stddef.h>
#include <stdint.h>

#include "dak/system/pulse.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_JSON_ABI_VERSION 1u
#define DAK_SYSTEM_PULSE_JSON_MAX_BYTES 768u
#define DAK_SYSTEM_PULSE_JSON_SCHEMA "dak.system.pulse.snapshot.v1"

typedef enum dak_system_pulse_json_status {
    DAK_SYSTEM_PULSE_JSON_OK = 0,
    DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT = -2,
    DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL = -3,
    DAK_SYSTEM_PULSE_JSON_INTERNAL_LIMIT = -4
} dak_system_pulse_json_status;

/*
 * Encode one validated System Pulse snapshot into its stable JSON wire shape.
 *
 * The output is NUL-terminated. On any error, buffer and written are unchanged.
 * No allocation, I/O, locale state or external JSON library is used.
 */
dak_system_pulse_json_status dak_system_pulse_json_encode(
    const dak_system_pulse_snapshot_v1 *snapshot,
    char *buffer,
    size_t capacity,
    size_t *written
);

const char *dak_system_pulse_json_status_name(
    dak_system_pulse_json_status status
);

#ifdef __cplusplus
}
#endif

#endif
