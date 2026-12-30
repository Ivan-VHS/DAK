#ifndef DAK_SYSTEM_PULSE_HISTORY_H
#define DAK_SYSTEM_PULSE_HISTORY_H

#include "dak/system/pulse.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_PULSE_HISTORY_ABI_VERSION 1u
#define DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES 120u

typedef enum dak_system_pulse_history_status {
    DAK_SYSTEM_PULSE_HISTORY_OK = 0,
    DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_PULSE_HISTORY_INVALID_STATE = -2,
    DAK_SYSTEM_PULSE_HISTORY_TIME_REGRESSION = -3,
    DAK_SYSTEM_PULSE_HISTORY_OUT_OF_RANGE = -4
} dak_system_pulse_history_status;

typedef struct dak_system_pulse_history_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t capacity;
    uint32_t count;
    uint32_t next_write;
    uint32_t reserved;
    uint64_t dropped_count;
    uint64_t last_observed_ticks;
    dak_system_pulse_snapshot_v1 samples[DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES];
} dak_system_pulse_history_v1;

/*
 * Fixed-capacity, caller-owned ring of validated readiness snapshots.
 * Capacity must be 1..120. The caller owns synchronization and sampling.
 */
dak_system_pulse_history_status dak_system_pulse_history_init(
    dak_system_pulse_history_v1 *history,
    uint32_t capacity
);

dak_system_pulse_history_status dak_system_pulse_history_append(
    dak_system_pulse_history_v1 *history,
    const dak_system_pulse_snapshot_v1 *snapshot
);

/* newest_offset 0 returns the newest snapshot; larger offsets walk backward. */
dak_system_pulse_history_status dak_system_pulse_history_read(
    const dak_system_pulse_history_v1 *history,
    uint32_t newest_offset,
    dak_system_pulse_snapshot_v1 *snapshot
);

bool dak_system_pulse_history_validate(
    const dak_system_pulse_history_v1 *history
);

#ifdef __cplusplus
}
#endif

#endif
