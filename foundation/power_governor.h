#ifndef DAK_POWER_GOVERNOR_H
#define DAK_POWER_GOVERNOR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_POWER_GOVERNOR_ABI_VERSION 1u

enum dak_power_input_flags {
    DAK_POWER_TEMP_VALID = 1u << 0,
    DAK_POWER_BATTERY_VALID = 1u << 1,
    DAK_POWER_CPU_LOAD_VALID = 1u << 2
};

typedef enum dak_power_mode {
    DAK_POWER_UNKNOWN = 0,
    DAK_POWER_BALANCED = 1,
    DAK_POWER_CONSERVE = 2,
    DAK_POWER_DEFER_BACKGROUND = 3,
    DAK_POWER_THERMAL_HOLD = 4,
    DAK_POWER_CRITICAL_WORK = 5
} dak_power_mode;

typedef enum dak_power_status {
    DAK_POWER_OK = 0,
    DAK_POWER_INVALID_ARGUMENT = -1,
    DAK_POWER_UNSUPPORTED_VERSION = -2,
    DAK_POWER_INVALID_TELEMETRY = -3
} dak_power_status;

typedef struct dak_power_input_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t valid_flags;
    int32_t temperature_centi_c;
    uint16_t battery_permille;
    uint16_t cpu_load_basis_points;
    uint8_t deadline_critical;
    uint8_t reserved[7];
} dak_power_input_v1;

typedef struct dak_power_decision_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t mode;
    uint8_t defer_background;
    uint8_t keep_critical_runnable;
    uint8_t telemetry_complete;
    uint8_t reserved[5];
} dak_power_decision_v1;

/* Pure advisory policy. It never probes sensors or actuates clocks, voltage or PMICs. */
dak_power_status dak_power_governor_decide(
    const dak_power_input_v1 *input,
    dak_power_decision_v1 *out_decision
);

#ifdef __cplusplus
}
#endif
#endif
