#ifndef DAK_MOBILE_INSPECTOR_H
#define DAK_MOBILE_INSPECTOR_H

#include <dak/status.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_health_level {
    DAK_HEALTH_OPTIMAL = 0,
    DAK_HEALTH_DEGRADED = 1,
    DAK_HEALTH_CRITICAL = 2
} dak_health_level_t;

typedef struct dak_hw_snapshot {
    uint32_t battery_percent;
    uint32_t battery_voltage_mv;
    int32_t soc_temp_deci_c;
    int32_t battery_temp_deci_c;
    uint64_t free_ram_bytes;
    uint64_t total_ram_bytes;
    uint32_t active_tasks;
    uint32_t radio_isolated;
} dak_hw_snapshot_t;

typedef struct dak_health_report {
    dak_health_level_t overall_health;
    uint32_t warning_flags;
    uint32_t ram_usage_permille;
} dak_health_report_t;

#define DAK_WARN_LOW_BATTERY (UINT32_C(1) << 0)
#define DAK_WARN_HIGH_TEMP   (UINT32_C(1) << 1)
#define DAK_WARN_HIGH_RAM    (UINT32_C(1) << 2)
#define DAK_WARN_BAD_VOLTAGE (UINT32_C(1) << 3)

dak_status_t dak_inspect_hardware_readonly(const dak_hw_snapshot_t *snapshot,
                                           dak_health_report_t *out_report);

#ifdef __cplusplus
}
#endif
#endif
