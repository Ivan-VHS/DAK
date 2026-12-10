#ifndef DAK_ENERGY_RECOVERY_H
#define DAK_ENERGY_RECOVERY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ERC_API_VERSION 1U

typedef enum {
    DAK_ERC_OK = 0,
    DAK_ERC_INVALID_ARGUMENT = -1,
    DAK_ERC_INVALID_CONFIG = -2,
    DAK_ERC_INVALID_SAMPLE = -3,
    DAK_ERC_SENSOR_FAULT = -4,
    DAK_ERC_TEMPERATURE_FAULT = -5,
    DAK_ERC_OVERVOLTAGE_FAULT = -6,
    DAK_ERC_LATCHED_FAULT = -7,
    DAK_ERC_RESET_DENIED = -8
} dak_erc_status;

typedef enum {
    DAK_ERC_MODE_DISABLED = 0,
    DAK_ERC_MODE_IDLE = 1,
    DAK_ERC_MODE_CAPTURE = 2,
    DAK_ERC_MODE_FAULT = 3
} dak_erc_mode;

typedef enum {
    DAK_ERC_FAULT_NONE = 0,
    DAK_ERC_FAULT_SENSOR = 1,
    DAK_ERC_FAULT_SAMPLE = 2,
    DAK_ERC_FAULT_TEMPERATURE = 3,
    DAK_ERC_FAULT_OVERVOLTAGE = 4
} dak_erc_fault;

typedef struct {
    double capacitance_f;
    double capacitor_min_voltage_v;
    double capacitor_max_voltage_v;
    double max_charge_current_a;
    double max_charge_power_w;
    double min_temperature_c;
    double max_temperature_c;
    double regenerative_power_deadband_w;
    double converter_efficiency;
    double voltage_taper_start_ratio;
    double current_ramp_a_per_s;
    double max_sample_interval_s;
} dak_erc_config;

typedef struct {
    double capacitor_voltage_v;
    double capacitor_temperature_c;
    /* Positive power means a regenerative source is returning energy to the DC link. */
    double regenerative_power_w;
    double elapsed_seconds;
    uint8_t sensors_valid;
    uint8_t operator_enable;
} dak_erc_sample;

typedef struct {
    dak_erc_config config;
    double last_requested_current_a;
    dak_erc_fault latched_fault;
    uint8_t fault_latched;
} dak_erc_controller;

typedef struct {
    dak_erc_mode mode;
    dak_erc_fault fault;
    double charge_current_request_a;
    double charge_power_request_w;
    double estimated_stored_energy_j;
    double estimated_headroom_energy_j;
    double voltage_taper_factor;
} dak_erc_output;

/* Host-testable supervisor. It performs no I/O and never drives PWM or GPIO. */
dak_erc_status dak_erc_controller_init(
    dak_erc_controller *controller,
    const dak_erc_config *config
);

dak_erc_status dak_erc_controller_step(
    dak_erc_controller *controller,
    const dak_erc_sample *sample,
    dak_erc_output *output
);

/* Clearing requires explicit operator acknowledgement and a hardware-safe proof. */
dak_erc_status dak_erc_controller_clear_fault(
    dak_erc_controller *controller,
    int operator_acknowledged,
    int hardware_safe
);

const char *dak_erc_status_name(dak_erc_status status);

#ifdef __cplusplus
}
#endif

#endif
