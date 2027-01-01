#include "capacitor_recovery.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static pytyliki_capacitor_config cfg(void)
{
    pytyliki_capacitor_config c = {1.0, 1.0, 2.0, 4.0, 0.0, 10.0, 10.0, 0.9, 0.5, 0.2};
    return c;
}
static int near(double a, double b, double eps) { return fabs(a-b) <= eps; }
static void test_regen_energy_balance_and_double(void)
{
    pytyliki_capacitor_config c = cfg();
    pytyliki_capacitor_state s;
    pytyliki_capacitor_sample p = {
        PYTYLIKI_CAPACITOR_REGENERATIVE_CHARGE, 5.0, 1.0,
        (2.0 / c.converter_efficiency) / 5.0
    };
    pytyliki_capacitor_result r;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_OK);
    assert(near(s.stored_energy_j, 2.0, 1e-12));
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(r.reverse_mode_active == 1 && near(s.stored_energy_j, 4.0, 1e-9));
    assert(near(s.stored_energy_j-r.stored_energy_before_j,
                r.bus_energy_accepted_j-r.converter_loss_j-r.esr_loss_j, 1e-9));
}
static void test_reverse_current_hysteresis(void)
{
    pytyliki_capacitor_config c = cfg();
    pytyliki_capacitor_state s;
    pytyliki_capacitor_sample p = {
        PYTYLIKI_CAPACITOR_REGENERATIVE_CHARGE, 5.0, 0.4, 0.01
    };
    pytyliki_capacitor_result r;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_OK);
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(!r.reverse_mode_active && near(r.bus_energy_rejected_j, 0.02, 1e-12));
    p.current_a = 0.7;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(r.reverse_mode_active);
    p.current_a = 0.3;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(r.reverse_mode_active);
    p.current_a = 0.19;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(!r.reverse_mode_active);
}
static void test_voltage_ceil_and_load_floor(void)
{
    pytyliki_capacitor_config c = cfg();
    pytyliki_capacitor_state s;
    pytyliki_capacitor_sample p = {PYTYLIKI_CAPACITOR_SOURCE_CHARGE, 10.0, 100.0, 1.0};
    pytyliki_capacitor_result r;
    c.initial_voltage_v = 3.9; c.maximum_voltage_v = 4.0; c.maximum_charge_current_a = 100.0;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_OK);
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(s.voltage_v <= c.maximum_voltage_v && near(s.voltage_v, 4.0, 1e-10));
    assert(r.bus_energy_rejected_j > 900.0);
    c.initial_voltage_v = 3.0; c.minimum_voltage_v = 2.0;
    c.equivalent_series_resistance_ohm = 0.1;
    c.maximum_discharge_current_a = 100.0; c.converter_efficiency = 0.8;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_OK);
    p.flow = PYTYLIKI_CAPACITOR_LOAD_DISCHARGE; p.bus_voltage_v = 12.0;
    p.current_a = 100.0; p.dt_seconds = 1.0;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(near(s.voltage_v, 2.0, 1e-10) && near(r.capacitor_current_a, 1.0, 1e-10));
    assert(r.load_energy_delivered_j > 0.0 && r.load_energy_unserved_j > r.load_energy_delivered_j);
    assert(near(r.stored_energy_before_j-r.stored_energy_after_j,
                r.load_energy_delivered_j+r.converter_loss_j+r.esr_loss_j, 1e-9));
}
static void test_source_and_transactional_rejection(void)
{
    pytyliki_capacitor_config c = cfg();
    pytyliki_capacitor_state s, before;
    pytyliki_capacitor_sample p = {PYTYLIKI_CAPACITOR_SOURCE_CHARGE, 12.0, 1.0, 0.1};
    pytyliki_capacitor_result r, old_r;
    c.capacitance_f = 2.0; c.initial_voltage_v = 1.0; c.minimum_voltage_v = 0.0;
    c.equivalent_series_resistance_ohm = 0.2; c.converter_efficiency = 0.8;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_OK);
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_OK);
    assert(near(r.stored_energy_after_j-r.stored_energy_before_j,
                r.bus_energy_accepted_j-r.converter_loss_j-r.esr_loss_j, 1e-9));
    before = s; memset(&r, 0x5a, sizeof(r)); old_r = r; p.dt_seconds = 0.0;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_INVALID_ARGUMENT);
    assert(memcmp(&s, &before, sizeof(s)) == 0 && memcmp(&r, &old_r, sizeof(r)) == 0);
    p.dt_seconds = 1e308; p.bus_voltage_v = 1e308; p.current_a = 1e308;
    assert(pytyliki_capacitor_recovery_step(&c, &s, &p, &r) == PYTYLIKI_CAPACITOR_NUMERIC_RANGE);
    assert(memcmp(&s, &before, sizeof(s)) == 0 && memcmp(&r, &old_r, sizeof(r)) == 0);
}
int main(void)
{
    pytyliki_capacitor_config c = cfg();
    pytyliki_capacitor_state s;
    c.maximum_voltage_v = 1.5;
    assert(pytyliki_capacitor_recovery_init(&c, &s) == PYTYLIKI_CAPACITOR_INVALID_CONFIG);
    test_regen_energy_balance_and_double();
    test_reverse_current_hysteresis();
    test_voltage_ceil_and_load_floor();
    test_source_and_transactional_rejection();
    puts("Pytyliki capacitor reverse-current recovery tests passed.");
    return 0;
}
