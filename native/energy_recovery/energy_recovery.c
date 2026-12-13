#include "dak/energy_recovery.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static int is_finite_positive(double value) {
    return isfinite(value) && value > 0.0;
}

static int config_valid(const dak_erc_config *config) {
    if (config == NULL) return 0;
    if (!is_finite_positive(config->capacitance_f) ||
        !is_finite_positive(config->capacitor_min_voltage_v) ||
        !is_finite_positive(config->capacitor_max_voltage_v) ||
        !is_finite_positive(config->max_charge_current_a) ||
        !is_finite_positive(config->max_charge_power_w) ||
        !isfinite(config->min_temperature_c) ||
        !isfinite(config->max_temperature_c) ||
        !isfinite(config->regenerative_power_deadband_w) ||
        !isfinite(config->converter_efficiency) ||
        !isfinite(config->voltage_taper_start_ratio) ||
        !is_finite_positive(config->current_ramp_a_per_s) ||
        !is_finite_positive(config->max_sample_interval_s)) {
        return 0;
    }

    if (config->capacitor_max_voltage_v <= config->capacitor_min_voltage_v ||
        config->max_temperature_c <= config->min_temperature_c ||
        config->regenerative_power_deadband_w < 0.0 ||
        config->converter_efficiency <= 0.0 ||
        config->converter_efficiency > 1.0 ||
        config->voltage_taper_start_ratio < 0.0 ||
        config->voltage_taper_start_ratio >= 1.0) {
        return 0;
    }

    const double maximum_voltage_squared =
        config->capacitor_max_voltage_v * config->capacitor_max_voltage_v;
    const double maximum_stored_energy_j =
        0.5 * config->capacitance_f * maximum_voltage_squared;
    const double maximum_power_current_a =
        config->max_charge_power_w / config->capacitor_min_voltage_v;
    const double maximum_ramp_step_a =
        config->current_ramp_a_per_s * config->max_sample_interval_s;
    return isfinite(maximum_voltage_squared) &&
           isfinite(maximum_stored_energy_j) &&
           isfinite(maximum_power_current_a) &&
           isfinite(maximum_ramp_step_a);
}

static dak_erc_status latch_fault(
    dak_erc_controller *controller,
    dak_erc_output *output,
    dak_erc_fault fault,
    dak_erc_status status
) {
    controller->fault_latched = 1U;
    controller->latched_fault = fault;
    controller->last_requested_current_a = 0.0;
    output->mode = DAK_ERC_MODE_FAULT;
    output->fault = fault;
    output->charge_current_request_a = 0.0;
    output->charge_power_request_w = 0.0;
    return status;
}

dak_erc_status dak_erc_controller_init(
    dak_erc_controller *controller,
    const dak_erc_config *config
) {
    if (controller == NULL || config == NULL) return DAK_ERC_INVALID_ARGUMENT;
    if (!config_valid(config)) return DAK_ERC_INVALID_CONFIG;

    memset(controller, 0, sizeof(*controller));
    controller->config = *config;
    controller->latched_fault = DAK_ERC_FAULT_NONE;
    return DAK_ERC_OK;
}

dak_erc_status dak_erc_controller_step(
    dak_erc_controller *controller,
    const dak_erc_sample *sample,
    dak_erc_output *output
) {
    if (controller == NULL || sample == NULL || output == NULL)
        return DAK_ERC_INVALID_ARGUMENT;

    memset(output, 0, sizeof(*output));
    output->mode = DAK_ERC_MODE_DISABLED;
    output->voltage_taper_factor = 0.0;

    if (controller->fault_latched != 0U) {
        output->mode = DAK_ERC_MODE_FAULT;
        output->fault = controller->latched_fault;
        return DAK_ERC_LATCHED_FAULT;
    }

    if (sample->sensors_valid > 1U || sample->operator_enable > 1U ||
        !isfinite(sample->capacitor_voltage_v) ||
        !isfinite(sample->capacitor_temperature_c) ||
        !isfinite(sample->regenerative_power_w) ||
        !isfinite(sample->elapsed_seconds) ||
        sample->capacitor_voltage_v <= 0.0 ||
        sample->regenerative_power_w < 0.0 ||
        sample->elapsed_seconds <= 0.0 ||
        sample->elapsed_seconds > controller->config.max_sample_interval_s) {
        return latch_fault(controller, output, DAK_ERC_FAULT_SAMPLE,
                           DAK_ERC_INVALID_SAMPLE);
    }

    if (sample->sensors_valid == 0U) {
        return latch_fault(controller, output, DAK_ERC_FAULT_SENSOR,
                           DAK_ERC_SENSOR_FAULT);
    }

    if (sample->capacitor_voltage_v > controller->config.capacitor_max_voltage_v) {
        return latch_fault(controller, output, DAK_ERC_FAULT_OVERVOLTAGE,
                           DAK_ERC_OVERVOLTAGE_FAULT);
    }

    if (sample->capacitor_temperature_c < controller->config.min_temperature_c ||
        sample->capacitor_temperature_c > controller->config.max_temperature_c) {
        return latch_fault(controller, output, DAK_ERC_FAULT_TEMPERATURE,
                           DAK_ERC_TEMPERATURE_FAULT);
    }

    const dak_erc_config *config = &controller->config;
    const double voltage = sample->capacitor_voltage_v;
    const double voltage_squared = voltage * voltage;
    const double maximum_voltage_squared =
        config->capacitor_max_voltage_v * config->capacitor_max_voltage_v;

    output->estimated_stored_energy_j =
        0.5 * config->capacitance_f * voltage_squared;
    output->estimated_headroom_energy_j =
        0.5 * config->capacitance_f * (maximum_voltage_squared - voltage_squared);

    if (sample->operator_enable == 0U) {
        controller->last_requested_current_a = 0.0;
        output->mode = DAK_ERC_MODE_DISABLED;
        return DAK_ERC_OK;
    }

    if (sample->regenerative_power_w <= config->regenerative_power_deadband_w ||
        voltage >= config->capacitor_max_voltage_v) {
        controller->last_requested_current_a = 0.0;
        output->mode = DAK_ERC_MODE_IDLE;
        return DAK_ERC_OK;
    }

    double available_charge_power_w =
        sample->regenerative_power_w * config->converter_efficiency;
    if (available_charge_power_w > config->max_charge_power_w)
        available_charge_power_w = config->max_charge_power_w;

    double target_current_a = available_charge_power_w / voltage;
    if (target_current_a > config->max_charge_current_a)
        target_current_a = config->max_charge_current_a;

    const double voltage_span =
        config->capacitor_max_voltage_v - config->capacitor_min_voltage_v;
    double voltage_ratio = (voltage - config->capacitor_min_voltage_v) / voltage_span;
    if (voltage_ratio < 0.0) voltage_ratio = 0.0;
    if (voltage_ratio > 1.0) voltage_ratio = 1.0;

    double taper = 1.0;
    if (voltage_ratio > config->voltage_taper_start_ratio) {
        taper = (1.0 - voltage_ratio) /
                (1.0 - config->voltage_taper_start_ratio);
    }
    if (taper < 0.0) taper = 0.0;
    if (taper > 1.0) taper = 1.0;
    target_current_a *= taper;

    /* Hardware current loops remain responsible for fast cycle-by-cycle control. */
    const double ramp_limit_a =
        config->current_ramp_a_per_s * sample->elapsed_seconds;
    const double maximum_ramped_current_a =
        controller->last_requested_current_a + ramp_limit_a;
    if (target_current_a > maximum_ramped_current_a)
        target_current_a = maximum_ramped_current_a;
    if (target_current_a < 0.0) target_current_a = 0.0;

    controller->last_requested_current_a = target_current_a;
    output->charge_current_request_a = target_current_a;
    output->charge_power_request_w = target_current_a * voltage;
    output->voltage_taper_factor = taper;
    output->mode = target_current_a > 0.0
        ? DAK_ERC_MODE_CAPTURE
        : DAK_ERC_MODE_IDLE;
    return DAK_ERC_OK;
}

dak_erc_status dak_erc_controller_clear_fault(
    dak_erc_controller *controller,
    int operator_acknowledged,
    int hardware_safe
) {
    if (controller == NULL) return DAK_ERC_INVALID_ARGUMENT;
    if (operator_acknowledged != 1 || hardware_safe != 1)
        return DAK_ERC_RESET_DENIED;

    controller->fault_latched = 0U;
    controller->latched_fault = DAK_ERC_FAULT_NONE;
    controller->last_requested_current_a = 0.0;
    return DAK_ERC_OK;
}

const char *dak_erc_status_name(dak_erc_status status) {
    switch (status) {
    case DAK_ERC_OK: return "ok";
    case DAK_ERC_INVALID_ARGUMENT: return "invalid_argument";
    case DAK_ERC_INVALID_CONFIG: return "invalid_config";
    case DAK_ERC_INVALID_SAMPLE: return "invalid_sample";
    case DAK_ERC_SENSOR_FAULT: return "sensor_fault";
    case DAK_ERC_TEMPERATURE_FAULT: return "temperature_fault";
    case DAK_ERC_OVERVOLTAGE_FAULT: return "overvoltage_fault";
    case DAK_ERC_LATCHED_FAULT: return "latched_fault";
    case DAK_ERC_RESET_DENIED: return "reset_denied";
    default: return "unknown_status";
    }
}
