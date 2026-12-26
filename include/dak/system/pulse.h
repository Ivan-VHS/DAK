#ifndef DAK_SYSTEM_PULSE_H
#define DAK_SYSTEM_PULSE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PULSE_ABI_VERSION 1U
#define DAK_PULSE_MAX_METRICS 4U
#define DAK_PULSE_MAX_SERVICES 24U
#define DAK_PULSE_USAGE_MAX 1000U

typedef enum dak_pulse_result_v1 {
    DAK_PULSE_OK = 0,
    DAK_PULSE_INVALID_ARGUMENT = 1,
    DAK_PULSE_INVALID_STATE = 2,
    DAK_PULSE_OUT_OF_RANGE = 3,
    DAK_PULSE_TIME_REGRESSION = 4,
    DAK_PULSE_CAPACITY = 5
} dak_pulse_result_v1;

typedef enum dak_pulse_metric_id_v1 {
    DAK_PULSE_METRIC_CPU_LOAD = 1,
    DAK_PULSE_METRIC_MEMORY_PRESSURE = 2,
    DAK_PULSE_METRIC_STORAGE_PRESSURE = 3,
    DAK_PULSE_METRIC_SWAP_PRESSURE = 4
} dak_pulse_metric_id_v1;

typedef enum dak_pulse_status_v1 {
    DAK_PULSE_STATUS_UNKNOWN = 0,
    DAK_PULSE_STATUS_NOMINAL = 1,
    DAK_PULSE_STATUS_WARNING = 2,
    DAK_PULSE_STATUS_CRITICAL = 3
} dak_pulse_status_v1;

typedef enum dak_pulse_service_state_v1 {
    DAK_PULSE_SERVICE_RUNNING = 1,
    DAK_PULSE_SERVICE_DEGRADED = 2,
    DAK_PULSE_SERVICE_STOPPED = 3
} dak_pulse_service_state_v1;

typedef struct dak_pulse_metric_sample_v1 {
    uint32_t metric_id;
    uint16_t value_permille;
    uint16_t warning_permille;
    uint16_t critical_permille;
    uint16_t reserved;
    uint64_t observed_at_ms;
} dak_pulse_metric_sample_v1;

typedef struct dak_pulse_service_sample_v1 {
    uint32_t service_id;
    uint32_t state;
    uint32_t restart_count;
    uint32_t reserved;
    uint64_t heartbeat_at_ms;
} dak_pulse_service_sample_v1;

typedef struct dak_pulse_state_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t stale_after_ms;
    uint32_t metric_count;
    uint32_t service_count;
    dak_pulse_metric_sample_v1 metrics[DAK_PULSE_MAX_METRICS];
    dak_pulse_service_sample_v1 services[DAK_PULSE_MAX_SERVICES];
} dak_pulse_state_v1;

typedef struct dak_pulse_metric_view_v1 {
    uint32_t metric_id;
    uint32_t status;
    uint16_t value_permille;
    uint16_t reserved;
    uint64_t observed_at_ms;
    uint64_t age_ms;
} dak_pulse_metric_view_v1;

typedef struct dak_pulse_service_view_v1 {
    uint32_t service_id;
    uint32_t service_state;
    uint32_t status;
    uint32_t restart_count;
    uint64_t heartbeat_at_ms;
    uint64_t age_ms;
} dak_pulse_service_view_v1;

typedef struct dak_pulse_snapshot_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t captured_at_ms;
    uint32_t overall_status;
    uint32_t metric_count;
    uint32_t service_count;
    uint32_t nominal_metric_count;
    uint32_t warning_metric_count;
    uint32_t critical_metric_count;
    uint32_t stale_metric_count;
    uint32_t running_service_count;
    uint32_t degraded_service_count;
    uint32_t stopped_service_count;
    uint32_t stale_service_count;
    uint32_t restart_total;
    uint32_t max_metric_id;
    uint16_t max_metric_permille;
    uint16_t reserved;
    dak_pulse_metric_view_v1 metrics[DAK_PULSE_MAX_METRICS];
    dak_pulse_service_view_v1 services[DAK_PULSE_MAX_SERVICES];
} dak_pulse_snapshot_v1;

/* Heap-free bounded state: safe to embed in a service or host-test fixture. */
dak_pulse_result_v1 dak_pulse_init(
    dak_pulse_state_v1 *state,
    uint64_t stale_after_ms
);

dak_pulse_result_v1 dak_pulse_record_metric(
    dak_pulse_state_v1 *state,
    uint32_t metric_id,
    uint16_t value_permille,
    uint16_t warning_permille,
    uint16_t critical_permille,
    uint64_t observed_at_ms
);

dak_pulse_result_v1 dak_pulse_record_service(
    dak_pulse_state_v1 *state,
    uint32_t service_id,
    dak_pulse_service_state_v1 service_state,
    uint32_t restart_count,
    uint64_t heartbeat_at_ms
);

dak_pulse_result_v1 dak_pulse_make_snapshot(
    const dak_pulse_state_v1 *state,
    uint64_t now_ms,
    dak_pulse_snapshot_v1 *snapshot
);

bool dak_pulse_state_validate(const dak_pulse_state_v1 *state);
const char *dak_pulse_metric_name(uint32_t metric_id);
const char *dak_pulse_status_name(uint32_t status);
const char *dak_pulse_service_state_name(uint32_t service_state);

#ifdef __cplusplus
}
#endif

#endif
