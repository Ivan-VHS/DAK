#ifndef PYTYLIKI_CAPACITOR_RECOVERY_H
#define PYTYLIKI_CAPACITOR_RECOVERY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PYTYLIKI_CAPACITOR_RECOVERY_ABI_VERSION 1u
typedef enum {
    PYTYLIKI_CAPACITOR_OK = 0,
    PYTYLIKI_CAPACITOR_INVALID_ARGUMENT,
    PYTYLIKI_CAPACITOR_INVALID_CONFIG,
    PYTYLIKI_CAPACITOR_INVALID_STATE,
    PYTYLIKI_CAPACITOR_NUMERIC_RANGE
} pytyliki_capacitor_status;
typedef enum {
    PYTYLIKI_CAPACITOR_SOURCE_CHARGE = 0,
    PYTYLIKI_CAPACITOR_LOAD_DISCHARGE,
    PYTYLIKI_CAPACITOR_REGENERATIVE_CHARGE
} pytyliki_capacitor_flow;
typedef struct {
    double capacitance_f, minimum_voltage_v, initial_voltage_v, maximum_voltage_v;
    double equivalent_series_resistance_ohm;
    double maximum_charge_current_a, maximum_discharge_current_a;
    double converter_efficiency, reverse_enter_current_a, reverse_exit_current_a;
} pytyliki_capacitor_config;
typedef struct {
    double voltage_v, stored_energy_j, accepted_source_energy_j;
    double recovered_regenerative_energy_j, delivered_load_energy_j;
    double rejected_source_energy_j, rejected_regenerative_energy_j;
    double converter_loss_j, esr_loss_j;
    uint64_t step_count;
    int reverse_mode_active;
} pytyliki_capacitor_state;
typedef struct {
    pytyliki_capacitor_flow flow;
    double bus_voltage_v, current_a, dt_seconds;
} pytyliki_capacitor_sample;
typedef struct {
    double bus_energy_requested_j, bus_energy_accepted_j, bus_energy_rejected_j;
    double load_energy_delivered_j, load_energy_unserved_j;
    double stored_energy_before_j, stored_energy_after_j;
    double voltage_before_v, voltage_after_v, capacitor_current_a;
    double converter_loss_j, esr_loss_j;
    int reverse_mode_active;
} pytyliki_capacitor_result;
/* Caller limits are model bounds, not component qualification ratings. */
pytyliki_capacitor_status pytyliki_capacitor_recovery_init(
    const pytyliki_capacitor_config *config, pytyliki_capacitor_state *state);
/* current_a is a non-negative magnitude; flow carries direction.
 * On error, state and result remain unchanged. This is not a hardware driver. */
pytyliki_capacitor_status pytyliki_capacitor_recovery_step(
    const pytyliki_capacitor_config *config, pytyliki_capacitor_state *state,
    const pytyliki_capacitor_sample *sample, pytyliki_capacitor_result *result);
const char *pytyliki_capacitor_status_name(pytyliki_capacitor_status status);
#ifdef __cplusplus
}
#endif
#endif
