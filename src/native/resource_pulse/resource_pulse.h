#ifndef DAK_RESOURCE_PULSE_H
#define DAK_RESOURCE_PULSE_H

#include <stdint.h>

#include "event_journal.h"
#include "fault_guard.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_RESOURCE_PULSE_VERSION 1u
#define DAK_RESOURCE_PULSE_SUBSYSTEM_ID UINT32_C(0x50554c53) /* "PULS" */
#define DAK_RESOURCE_PULSE_SUBJECT_ID UINT64_C(1)

enum {
    DAK_RESOURCE_PULSE_METRIC_CPU = UINT32_C(1) << 0,
    DAK_RESOURCE_PULSE_METRIC_MEMORY = UINT32_C(1) << 1,
    DAK_RESOURCE_PULSE_METRIC_IO = UINT32_C(1) << 2,
    DAK_RESOURCE_PULSE_METRIC_THERMAL = UINT32_C(1) << 3
};

#define DAK_RESOURCE_PULSE_ALL_METRICS ( \
    DAK_RESOURCE_PULSE_METRIC_CPU | DAK_RESOURCE_PULSE_METRIC_MEMORY | \
    DAK_RESOURCE_PULSE_METRIC_IO | DAK_RESOURCE_PULSE_METRIC_THERMAL)

typedef enum dak_resource_pulse_status {
    DAK_RESOURCE_PULSE_OK = 0,
    DAK_RESOURCE_PULSE_INVALID_ARGUMENT = -1,
    DAK_RESOURCE_PULSE_INVALID_STATE = -2,
    DAK_RESOURCE_PULSE_TIME_REGRESSION = -3,
    DAK_RESOURCE_PULSE_SEQUENCE_EXHAUSTED = -4,
    DAK_RESOURCE_PULSE_POLICY_ERROR = -5,
    DAK_RESOURCE_PULSE_JOURNAL_FULL = -6,
    DAK_RESOURCE_PULSE_JOURNAL_ERROR = -7
} dak_resource_pulse_status;

typedef enum dak_resource_health_state {
    DAK_RESOURCE_HEALTH_UNKNOWN = 0,
    DAK_RESOURCE_HEALTH_HEALTHY = 1,
    DAK_RESOURCE_HEALTH_DEGRADED = 2,
    DAK_RESOURCE_HEALTH_CRITICAL = 3
} dak_resource_health_state;

typedef enum dak_resource_metric_state {
    DAK_RESOURCE_METRIC_UNAVAILABLE = 0,
    DAK_RESOURCE_METRIC_NORMAL = 1,
    DAK_RESOURCE_METRIC_WARNING = 2,
    DAK_RESOURCE_METRIC_CRITICAL = 3
} dak_resource_metric_state;

typedef struct dak_resource_pulse_config_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint16_t cpu_warning_permille;
    uint16_t cpu_critical_permille;
    uint16_t memory_warning_basis_points;
    uint16_t memory_critical_basis_points;
    uint16_t io_warning_basis_points;
    uint16_t io_critical_basis_points;
    int32_t thermal_warning_millicelsius;
    int32_t thermal_critical_millicelsius;
    uint32_t reserved;
} dak_resource_pulse_config_v1;

typedef struct dak_resource_pulse_sample_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t observed_at_ticks;
    uint32_t valid_metrics;
    uint32_t reserved;
    uint16_t cpu_load_permille;
    uint16_t reserved_cpu;
    uint64_t memory_total_bytes;
    uint64_t memory_available_bytes;
    uint32_t io_queue_depth;
    uint32_t io_queue_capacity;
    int32_t thermal_millicelsius;
    uint32_t reserved_thermal;
} dak_resource_pulse_sample_v1;

typedef struct dak_resource_pulse_result_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t sequence;
    uint64_t observed_at_ticks;
    uint32_t coverage_mask;
    uint32_t warning_flags;
    uint32_t health_state;
    uint32_t fault_guard_status;
    uint32_t event_journal_status;
    uint8_t cpu_state;
    uint8_t memory_state;
    uint8_t io_state;
    uint8_t thermal_state;
    uint8_t event_recorded;
    uint8_t reserved[3];
    uint64_t recommended_actions;
    uint64_t fault_guard_sequence;
    uint64_t event_sequence;
} dak_resource_pulse_result_v1;

/* Caller-owned state; the journal and guard must outlive this object. */
typedef struct dak_resource_pulse_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_event_journal *journal;
    dak_fault_guard_v1 *fault_guard;
    dak_resource_pulse_config_v1 config;
    uint64_t next_sequence;
    uint64_t last_observed_ticks;
    uint32_t last_warning_flags;
    uint32_t last_coverage_mask;
    uint32_t last_health_state;
    uint8_t has_sample;
    uint8_t reserved[7];
} dak_resource_pulse_v1;

/* Defaults: CPU 80/95%, free memory 15/5%, I/O queue 75/95%, thermal 85/95 C. */
void dak_resource_pulse_default_config(dak_resource_pulse_config_v1 *config);

dak_resource_pulse_status dak_resource_pulse_init(
    dak_resource_pulse_v1 *pulse,
    dak_event_journal *journal,
    dak_fault_guard_v1 *fault_guard,
    const dak_resource_pulse_config_v1 *config
);

/*
 * Consume one provider-measured sample. This routine only classifies, journals
 * and returns advisory actions; it never reads hardware or performs mitigation.
 * Partial samples are supported and explicitly identified by coverage_mask.
 * The instance is single-writer; callers must serialize concurrent observations.
 * A JOURNAL_FULL result still means the sample was accepted; dropped_count on
 * the supplied journal records the lost transition event.
 */
dak_resource_pulse_status dak_resource_pulse_observe(
    dak_resource_pulse_v1 *pulse,
    const dak_resource_pulse_sample_v1 *sample,
    dak_resource_pulse_result_v1 *result
);

const char *dak_resource_pulse_status_name(dak_resource_pulse_status status);
const char *dak_resource_health_state_name(dak_resource_health_state state);

#ifdef __cplusplus
}
#endif

#endif
