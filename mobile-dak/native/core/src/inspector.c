#include <dak/inspector.h>

static uint32_t dak_ratio_permille(uint64_t used, uint64_t total)
{
    uint64_t remainder = 0u;
    uint32_t result = 0u;
    uint32_t i;

    if (total == 0u || used >= total) {
        return total == 0u ? 0u : 1000u;
    }
    /* Exact floor(used * 1000 / total), with no overflowing multiplication. */
    for (i = 0u; i < 1000u; ++i) {
        if (remainder >= total - used) {
            remainder -= total - used;
            result += 1u;
        } else {
            remainder += used;
        }
    }
    return result;
}

dak_status_t dak_inspect_hardware_readonly(const dak_hw_snapshot_t *snapshot,
                                           dak_health_report_t *out_report)
{
    dak_health_report_t report = {DAK_HEALTH_OPTIMAL, 0u, 0u};

    if (snapshot == NULL || out_report == NULL) {
        return DAK_ERR_NULL;
    }
    if (snapshot->battery_percent > 100u || snapshot->total_ram_bytes == 0u ||
        snapshot->free_ram_bytes > snapshot->total_ram_bytes ||
        snapshot->radio_isolated > 1u) {
        return DAK_ERR_RANGE;
    }

    if (snapshot->battery_percent <= 15u) {
        report.warning_flags |= DAK_WARN_LOW_BATTERY;
        report.overall_health = DAK_HEALTH_DEGRADED;
    }
    if (snapshot->battery_percent <= 5u) {
        report.overall_health = DAK_HEALTH_CRITICAL;
    }
    if (snapshot->battery_voltage_mv < 3200u || snapshot->battery_voltage_mv > 4500u) {
        report.warning_flags |= DAK_WARN_BAD_VOLTAGE;
        report.overall_health = DAK_HEALTH_CRITICAL;
    }
    if (snapshot->soc_temp_deci_c >= 700 || snapshot->battery_temp_deci_c >= 450) {
        report.warning_flags |= DAK_WARN_HIGH_TEMP;
        if (report.overall_health < DAK_HEALTH_DEGRADED) {
            report.overall_health = DAK_HEALTH_DEGRADED;
        }
    }
    if (snapshot->soc_temp_deci_c >= 850 || snapshot->battery_temp_deci_c >= 550) {
        report.overall_health = DAK_HEALTH_CRITICAL;
    }

    report.ram_usage_permille = dak_ratio_permille(
        snapshot->total_ram_bytes - snapshot->free_ram_bytes,
        snapshot->total_ram_bytes);
    if (report.ram_usage_permille >= 850u) {
        report.warning_flags |= DAK_WARN_HIGH_RAM;
        if (report.overall_health < DAK_HEALTH_DEGRADED) {
            report.overall_health = DAK_HEALTH_DEGRADED;
        }
    }

    *out_report = report;
    return DAK_OK;
}
