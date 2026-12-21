#include "power_governor.h"

#include <string.h>

#define DAK_POWER_KNOWN_FLAGS (DAK_POWER_TEMP_VALID | DAK_POWER_BATTERY_VALID | DAK_POWER_CPU_LOAD_VALID)

dak_power_status dak_power_governor_decide(
    const dak_power_input_v1 *input,
    dak_power_decision_v1 *out_decision
) {
    int has_temperature;
    int has_battery;
    int has_cpu_load;
    int any_telemetry;

    if (input == NULL || out_decision == NULL ||
        input->struct_size < sizeof(*input))
        return DAK_POWER_INVALID_ARGUMENT;
    if (input->version != DAK_POWER_GOVERNOR_ABI_VERSION)
        return DAK_POWER_UNSUPPORTED_VERSION;
    if ((input->valid_flags & ~DAK_POWER_KNOWN_FLAGS) != 0u ||
        input->deadline_critical > 1u)
        return DAK_POWER_INVALID_TELEMETRY;

    has_temperature = (input->valid_flags & DAK_POWER_TEMP_VALID) != 0u;
    has_battery = (input->valid_flags & DAK_POWER_BATTERY_VALID) != 0u;
    has_cpu_load = (input->valid_flags & DAK_POWER_CPU_LOAD_VALID) != 0u;

    if ((has_temperature && (input->temperature_centi_c < -4000 ||
                             input->temperature_centi_c > 15000)) ||
        (has_battery && input->battery_permille > 1000u) ||
        (has_cpu_load && input->cpu_load_basis_points > 10000u))
        return DAK_POWER_INVALID_TELEMETRY;

    memset(out_decision, 0, sizeof *out_decision);
    out_decision->struct_size = (uint32_t)sizeof *out_decision;
    out_decision->version = DAK_POWER_GOVERNOR_ABI_VERSION;
    out_decision->telemetry_complete =
        (uint8_t)(has_temperature && has_battery && has_cpu_load);

    any_telemetry = has_temperature || has_battery || has_cpu_load;
    if (!any_telemetry) {
        out_decision->mode = DAK_POWER_UNKNOWN;
        return DAK_POWER_OK;
    }

    /* Thermal policy stays authoritative over battery/deadline hints. */
    if (has_temperature && input->temperature_centi_c >= 9000) {
        out_decision->mode = DAK_POWER_THERMAL_HOLD;
        out_decision->defer_background = 1u;
        out_decision->keep_critical_runnable = 1u;
        return DAK_POWER_OK;
    }

    if (input->deadline_critical != 0u) {
        out_decision->mode = DAK_POWER_CRITICAL_WORK;
        out_decision->keep_critical_runnable = 1u;
        return DAK_POWER_OK;
    }

    if (has_temperature && input->temperature_centi_c >= 8000) {
        out_decision->mode = DAK_POWER_DEFER_BACKGROUND;
        out_decision->defer_background = 1u;
        return DAK_POWER_OK;
    }

    if (has_battery && input->battery_permille <= 100u) {
        out_decision->mode = DAK_POWER_CONSERVE;
        out_decision->defer_background = 1u;
        return DAK_POWER_OK;
    }

    out_decision->mode = DAK_POWER_BALANCED;
    return DAK_POWER_OK;
}
