#include "dak/energy_recovery.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static dak_erc_config default_config(void) {
    dak_erc_config config;
    memset(&config, 0, sizeof(config));
    config.capacitance_f = 10.0;
    config.capacitor_min_voltage_v = 20.0;
    config.capacitor_max_voltage_v = 48.0;
    config.max_charge_current_a = 5.0;
    config.max_charge_power_w = 200.0;
    config.min_temperature_c = -10.0;
    config.max_temperature_c = 60.0;
    config.regenerative_power_deadband_w = 2.0;
    config.converter_efficiency = 0.92;
    config.voltage_taper_start_ratio = 0.90;
    config.current_ramp_a_per_s = 1000.0;
    config.max_sample_interval_s = 0.5;
    return config;
}

static dak_erc_sample default_sample(void) {
    dak_erc_sample sample;
    sample.capacitor_voltage_v = 24.0;
    sample.capacitor_temperature_c = 25.0;
    sample.regenerative_power_w = 100.0;
    sample.elapsed_seconds = 0.1;
    sample.sensors_valid = 1U;
    sample.operator_enable = 1U;
    return sample;
}

static void test_capture_uses_regenerative_power_and_efficiency(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    const dak_erc_config config = default_config();
    const dak_erc_sample sample = default_sample();

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(output.mode == DAK_ERC_MODE_CAPTURE);
    assert(fabs(output.charge_current_request_a - (92.0 / 24.0)) < 1e-9);
    assert(fabs(output.charge_power_request_w - 92.0) < 1e-9);
}

static void test_capacitor_energy_and_headroom_are_reported(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    const dak_erc_config config = default_config();
    const dak_erc_sample sample = default_sample();

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(fabs(output.estimated_stored_energy_j - 2880.0) < 1e-9);
    assert(fabs(output.estimated_headroom_energy_j - 8640.0) < 1e-9);
}

static void test_power_and_current_limits_are_enforced(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();
    sample.regenerative_power_w = 10000.0;

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(output.charge_current_request_a <= config.max_charge_current_a);
    assert(output.charge_power_request_w <= config.max_charge_power_w + 1e-9);
}

static void test_voltage_taper_reduces_current_near_limit(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();
    sample.capacitor_voltage_v = 46.6;

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(fabs(output.voltage_taper_factor - 0.5) < 1e-9);
    assert(output.charge_current_request_a < config.max_charge_current_a);
}

static void test_current_ramp_limits_increase(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();
    config.current_ramp_a_per_s = 2.0;
    sample.elapsed_seconds = 0.1;

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(fabs(output.charge_current_request_a - 0.2) < 1e-9);
}

static void test_disabled_and_no_regeneration_do_not_request_current(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    sample.operator_enable = 0U;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(output.mode == DAK_ERC_MODE_DISABLED);
    assert(output.charge_current_request_a == 0.0);

    sample.operator_enable = 1U;
    sample.regenerative_power_w = 1.0;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(output.mode == DAK_ERC_MODE_IDLE);
    assert(output.charge_current_request_a == 0.0);
}

static void test_full_capacitor_does_not_receive_charge_request(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();
    sample.capacitor_voltage_v = config.capacitor_max_voltage_v;

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
    assert(output.mode == DAK_ERC_MODE_IDLE);
    assert(output.charge_current_request_a == 0.0);
    assert(output.estimated_headroom_energy_j == 0.0);
}

static void test_sensor_fault_latches_and_requires_two_part_acknowledgement(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    sample.sensors_valid = 0U;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_SENSOR_FAULT);
    assert(output.mode == DAK_ERC_MODE_FAULT);
    assert(output.charge_current_request_a == 0.0);

    sample.sensors_valid = 1U;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_LATCHED_FAULT);
    assert(dak_erc_controller_clear_fault(&controller, 1, 0) == DAK_ERC_RESET_DENIED);
    assert(dak_erc_controller_clear_fault(&controller, 0, 1) == DAK_ERC_RESET_DENIED);
    assert(dak_erc_controller_clear_fault(&controller, 1, 1) == DAK_ERC_OK);
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OK);
}

static void test_overvoltage_temperature_and_stale_sample_fail_closed(void) {
    dak_erc_controller controller;
    dak_erc_output output;
    dak_erc_config config = default_config();
    dak_erc_sample sample = default_sample();

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    sample.capacitor_voltage_v = config.capacitor_max_voltage_v + 0.1;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_OVERVOLTAGE_FAULT);
    assert(output.charge_current_request_a == 0.0);

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    sample = default_sample();
    sample.capacitor_temperature_c = config.max_temperature_c + 1.0;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_TEMPERATURE_FAULT);

    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_OK);
    sample = default_sample();
    sample.elapsed_seconds = config.max_sample_interval_s + 0.01;
    assert(dak_erc_controller_step(&controller, &sample, &output) == DAK_ERC_INVALID_SAMPLE);
}

static void test_invalid_configuration_is_rejected(void) {
    dak_erc_controller controller;
    dak_erc_config config = default_config();
    config.converter_efficiency = 1.01;
    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_INVALID_CONFIG);

    config = default_config();
    config.capacitance_f = DBL_MAX;
    config.capacitor_max_voltage_v = DBL_MAX;
    assert(dak_erc_controller_init(&controller, &config) == DAK_ERC_INVALID_CONFIG);
}

int main(void) {
    test_capture_uses_regenerative_power_and_efficiency();
    test_capacitor_energy_and_headroom_are_reported();
    test_power_and_current_limits_are_enforced();
    test_voltage_taper_reduces_current_near_limit();
    test_current_ramp_limits_increase();
    test_disabled_and_no_regeneration_do_not_request_current();
    test_full_capacitor_does_not_receive_charge_request();
    test_sensor_fault_latches_and_requires_two_part_acknowledgement();
    test_overvoltage_temperature_and_stale_sample_fail_closed();
    test_invalid_configuration_is_rejected();
    puts("DAK energy recovery: all contract tests passed");
    return 0;
}
