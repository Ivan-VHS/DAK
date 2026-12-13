#ifndef DAK_POWER_POLICY_H
#define DAK_POWER_POLICY_H

#include <stdint.h>

#include "dak/processor_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_POWER_POLICY_MAX_SAMPLE_AGE_MS UINT32_C(60000)
#define DAK_POWER_POLICY_MAX_DWELL_MS UINT32_C(600000)

enum {
    DAK_POWER_METRIC_CPU_PRESSURE = UINT32_C(1) << 0,
    DAK_POWER_METRIC_MEMORY_PRESSURE = UINT32_C(1) << 1,
    DAK_POWER_METRIC_THERMAL_PRESSURE = UINT32_C(1) << 2,
    DAK_POWER_METRIC_IO_PRESSURE = UINT32_C(1) << 3,
    DAK_POWER_METRIC_BATTERY_PERCENT = UINT32_C(1) << 4
};

#define DAK_POWER_METRICS_KNOWN \
    (DAK_POWER_METRIC_CPU_PRESSURE | DAK_POWER_METRIC_MEMORY_PRESSURE | \
     DAK_POWER_METRIC_THERMAL_PRESSURE | DAK_POWER_METRIC_IO_PRESSURE | \
     DAK_POWER_METRIC_BATTERY_PERCENT)

enum {
    DAK_POWER_REASON_THERMAL_GUARD = UINT32_C(1) << 0,
    DAK_POWER_REASON_BATTERY_SAVER = UINT32_C(1) << 1,
    DAK_POWER_REASON_CRITICAL_BATTERY = UINT32_C(1) << 2,
    DAK_POWER_REASON_USER_OVERRIDE = UINT32_C(1) << 3,
    DAK_POWER_REASON_RESOURCE_PRESSURE = UINT32_C(1) << 4
};

#define DAK_POWER_REASONS_KNOWN \
    (DAK_POWER_REASON_THERMAL_GUARD | DAK_POWER_REASON_BATTERY_SAVER | \
     DAK_POWER_REASON_CRITICAL_BATTERY | DAK_POWER_REASON_USER_OVERRIDE | \
     DAK_POWER_REASON_RESOURCE_PRESSURE)

typedef enum {
    DAK_POWER_SOURCE_UNKNOWN = 0,
    DAK_POWER_SOURCE_AC = 1,
    DAK_POWER_SOURCE_BATTERY = 2
} DakPowerSource;

typedef struct {
    uint64_t captured_at_ms;
    uint32_t valid_metrics;
    uint32_t cpu_pressure_permille;
    uint32_t memory_pressure_permille;
    uint32_t thermal_pressure_permille;
    uint32_t io_pressure_permille;
    uint32_t battery_percent;
    DakPowerSource power_source;
    uint8_t performance_override;
    uint8_t reserved[3];
} DakPowerTelemetry;

typedef struct {
    uint32_t max_sample_age_ms;
    uint32_t efficiency_enter_battery_percent;
    uint32_t efficiency_exit_battery_percent;
    uint32_t critical_battery_percent;
    uint32_t thermal_enter_permille;
    uint32_t thermal_exit_permille;
    uint32_t resource_pressure_permille;
    uint32_t minimum_dwell_ms;
} DakPowerPolicyConfig;

typedef struct {
    DakProcessorPowerProfile profile;
    DakProcessorPowerProfile preferred_profile;
    uint64_t last_transition_at_ms;
    uint64_t last_sample_at_ms;
    uint8_t initialized;
    uint8_t has_sample;
    uint8_t reserved[6];
} DakPowerPolicyState;

typedef struct {
    DakProcessorPowerProfile profile;
    uint32_t background_budget_permille;
    uint32_t maintenance_interval_ms;
    uint32_t reason_flags;
    uint32_t observed_metrics;
    uint32_t max_sample_age_ms;
    uint64_t sample_timestamp_ms;
} DakPowerDecision;

void dak_power_policy_config_default(DakPowerPolicyConfig *config);

DakProcessorStatus dak_power_policy_config_validate(
    const DakPowerPolicyConfig *config
);

DakProcessorStatus dak_power_policy_state_init(
    DakPowerPolicyState *state,
    DakProcessorPowerProfile initial_profile,
    uint64_t now_ms
);

DakProcessorStatus dak_power_policy_evaluate(
    const DakPowerPolicyConfig *config,
    const DakPowerTelemetry *sample,
    uint64_t now_ms,
    DakPowerPolicyState *state,
    DakPowerDecision *decision
);

DakProcessorStatus dak_power_policy_apply(
    const DakProcessorPlatformOps *ops,
    uint32_t cpu_id,
    uint32_t topology_generation,
    uint64_t now_ms,
    const DakPowerDecision *decision
);

#ifdef __cplusplus
}
#endif

#endif
