#ifndef DAK_SYSTEM_PULSE_HISTORY_H
#define DAK_SYSTEM_PULSE_HISTORY_H

#include "dak/system/pulse.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PULSE_HISTORY_ABI_VERSION 1U
#define DAK_PULSE_HISTORY_MAX_SAMPLES 120U

typedef enum dak_pulse_history_result_v1 {
    DAK_PULSE_HISTORY_OK = 0,
    DAK_PULSE_HISTORY_INVALID_ARGUMENT = 1,
    DAK_PULSE_HISTORY_INVALID_STATE = 2,
    DAK_PULSE_HISTORY_TIME_REGRESSION = 3,
    DAK_PULSE_HISTORY_OUT_OF_RANGE = 4
} dak_pulse_history_result_v1;

/*
 * Compact sample for trend charts. Metric slots follow the stable metric IDs:
 * CPU, memory, storage and swap. A missing slot is absent from metric_mask.
 */
typedef struct dak_pulse_history_sample_v1 {
    uint64_t captured_at_ms;
    uint32_t overall_status;
    uint32_t restart_total;
    uint32_t running_service_count;
    uint32_t degraded_service_count;
    uint32_t stopped_service_count;
    uint32_t stale_service_count;
    uint32_t max_metric_id;
    uint16_t max_metric_permille;
    uint8_t metric_mask;
    uint8_t reserved;
    uint8_t metric_status[DAK_PULSE_MAX_METRICS];
    uint16_t metric_value_permille[DAK_PULSE_MAX_METRICS];
} dak_pulse_history_sample_v1;

/*
 * Fixed-size in-memory ring. The caller chooses a capacity from 1..120.
 * Appending to a full ring overwrites the oldest sample and increments
 * dropped_count; no allocation, I/O, locks or syscalls are performed.
 */
typedef struct dak_pulse_history_v1 {
    uint32_t abi_version;
    uint32_t capacity;
    uint32_t count;
    uint32_t next_write;
    uint64_t dropped_count;
    uint64_t last_captured_at_ms;
    dak_pulse_history_sample_v1 samples[DAK_PULSE_HISTORY_MAX_SAMPLES];
} dak_pulse_history_v1;

dak_pulse_history_result_v1 dak_pulse_history_init(
    dak_pulse_history_v1 *history,
    uint32_t capacity
);

dak_pulse_history_result_v1 dak_pulse_history_append(
    dak_pulse_history_v1 *history,
    const dak_pulse_snapshot_v1 *snapshot
);

/* newest_offset 0 returns the newest sample; larger offsets walk backward. */
dak_pulse_history_result_v1 dak_pulse_history_read(
    const dak_pulse_history_v1 *history,
    uint32_t newest_offset,
    dak_pulse_history_sample_v1 *sample
);

bool dak_pulse_history_validate(const dak_pulse_history_v1 *history);

#ifdef __cplusplus
}
#endif

#endif
