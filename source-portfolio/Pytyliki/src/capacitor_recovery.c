#include "capacitor_recovery.h"
#include <math.h>
#include <string.h>

static int nonnegative_finite(double x) { return isfinite(x) && x >= 0.0; }
static double minimum(double a, double b) { return a < b ? a : b; }

static int config_valid(const pytyliki_capacitor_config *c)
{
    return c != NULL && isfinite(c->capacitance_f) && c->capacitance_f > 0.0 &&
        nonnegative_finite(c->minimum_voltage_v) && isfinite(c->initial_voltage_v) &&
        c->initial_voltage_v >= c->minimum_voltage_v && isfinite(c->maximum_voltage_v) &&
        c->maximum_voltage_v > c->minimum_voltage_v &&
        c->initial_voltage_v <= c->maximum_voltage_v &&
        nonnegative_finite(c->equivalent_series_resistance_ohm) &&
        isfinite(c->maximum_charge_current_a) && c->maximum_charge_current_a > 0.0 &&
        isfinite(c->maximum_discharge_current_a) && c->maximum_discharge_current_a > 0.0 &&
        isfinite(c->converter_efficiency) && c->converter_efficiency > 0.0 &&
        c->converter_efficiency <= 1.0 && isfinite(c->reverse_enter_current_a) &&
        c->reverse_enter_current_a > 0.0 &&
        nonnegative_finite(c->reverse_exit_current_a) &&
        c->reverse_exit_current_a < c->reverse_enter_current_a;
}
static int sample_valid(const pytyliki_capacitor_sample *s)
{
    return s != NULL && s->flow >= PYTYLIKI_CAPACITOR_SOURCE_CHARGE &&
        s->flow <= PYTYLIKI_CAPACITOR_REGENERATIVE_CHARGE &&
        isfinite(s->bus_voltage_v) && s->bus_voltage_v > 0.0 &&
        nonnegative_finite(s->current_a) && isfinite(s->dt_seconds) && s->dt_seconds > 0.0;
}
static int state_finite(const pytyliki_capacitor_state *s)
{
    return isfinite(s->voltage_v) && isfinite(s->stored_energy_j) &&
        nonnegative_finite(s->stored_energy_j) &&
        nonnegative_finite(s->accepted_source_energy_j) &&
        nonnegative_finite(s->recovered_regenerative_energy_j) &&
        nonnegative_finite(s->delivered_load_energy_j) &&
        nonnegative_finite(s->rejected_source_energy_j) &&
        nonnegative_finite(s->rejected_regenerative_energy_j) &&
        nonnegative_finite(s->converter_loss_j) && nonnegative_finite(s->esr_loss_j);
}
static int state_valid(const pytyliki_capacitor_config *c,
                       const pytyliki_capacitor_state *s)
{
    double expected, tolerance;
    if (!state_finite(s) || s->voltage_v < c->minimum_voltage_v ||
        s->voltage_v > c->maximum_voltage_v ||
        (s->reverse_mode_active != 0 && s->reverse_mode_active != 1)) return 0;
    expected = 0.5 * c->capacitance_f * s->voltage_v * s->voltage_v;
    if (!isfinite(expected)) return 0;
    tolerance = fmax(1.0, expected) * 1e-10;
    return fabs(s->stored_energy_j - expected) <= tolerance;
}

static pytyliki_capacitor_status charge_step(
    const pytyliki_capacitor_config *c, pytyliki_capacitor_state *s,
    const pytyliki_capacitor_sample *p, pytyliki_capacitor_result *r)
{
    const double requested = p->bus_voltage_v * p->current_a * p->dt_seconds;
    const double dt = p->dt_seconds, cap = c->capacitance_f;
    const double resistance = c->equivalent_series_resistance_ohm;
    const double v0 = s->voltage_v;
    const double a = dt * (resistance + dt / (2.0 * cap));
    const double b = v0 * dt, available = requested * c->converter_efficiency;
    const double disc = b * b + 4.0 * a * available;
    double by_energy, by_voltage, current, delta, esr, terminal, accepted, loss, energy, voltage;
    if (!isfinite(requested) || !isfinite(a) || !isfinite(b) ||
        !isfinite(available) || !isfinite(disc) || disc < 0.0)
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    r->bus_energy_requested_j = requested;
    if (available <= 0.0 || v0 >= c->maximum_voltage_v) {
        r->bus_energy_rejected_j = requested;
        return PYTYLIKI_CAPACITOR_OK;
    }
    by_energy = 2.0 * available / (b + sqrt(disc));
    by_voltage = cap * (c->maximum_voltage_v - v0) / dt;
    current = minimum(minimum(by_energy, c->maximum_charge_current_a), by_voltage);
    delta = v0 * current * dt + current * current * dt * dt / (2.0 * cap);
    esr = current * current * resistance * dt;
    terminal = delta + esr;
    accepted = terminal / c->converter_efficiency;
    if (accepted > requested) { accepted = requested; terminal = accepted * c->converter_efficiency; }
    loss = accepted - terminal;
    energy = s->stored_energy_j + delta;
    if (!isfinite(by_energy) || !isfinite(by_voltage) || !isfinite(current) ||
        !isfinite(delta) || !isfinite(esr) || !isfinite(terminal) ||
        !isfinite(accepted) || !isfinite(loss) || !isfinite(energy) || energy < 0.0)
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    voltage = sqrt(2.0 * energy / cap);
    if (!isfinite(voltage) || voltage > c->maximum_voltage_v * (1.0 + 1e-10))
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    if (voltage > c->maximum_voltage_v) {
        voltage = c->maximum_voltage_v; energy = 0.5 * cap * voltage * voltage;
    }
    s->voltage_v = voltage; s->stored_energy_j = energy;
    s->converter_loss_j += loss; s->esr_loss_j += esr;
    r->bus_energy_accepted_j = accepted; r->bus_energy_rejected_j = requested - accepted;
    r->capacitor_current_a = current; r->converter_loss_j = loss; r->esr_loss_j = esr;
    return state_finite(s) ? PYTYLIKI_CAPACITOR_OK : PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
}

static pytyliki_capacitor_status discharge_step(
    const pytyliki_capacitor_config *c, pytyliki_capacitor_state *s,
    const pytyliki_capacitor_sample *p, pytyliki_capacitor_result *r)
{
    const double requested = p->bus_voltage_v * p->current_a * p->dt_seconds;
    const double dt = p->dt_seconds, cap = c->capacitance_f;
    const double resistance = c->equivalent_series_resistance_ohm;
    const double v0 = s->voltage_v;
    const double a = dt * (resistance + dt / (2.0 * cap));
    const double b = v0 * dt, target = requested / c->converter_efficiency;
    double by_voltage, by_model, limit, maximum, disc, current, delta, esr;
    double terminal, delivered, loss, energy, voltage;
    if (!isfinite(requested) || !isfinite(a) || !isfinite(b) || !isfinite(target))
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    r->bus_energy_requested_j = requested;
    if (requested <= 0.0 || v0 <= c->minimum_voltage_v) {
        r->load_energy_unserved_j = requested; return PYTYLIKI_CAPACITOR_OK;
    }
    by_voltage = cap * (v0 - c->minimum_voltage_v) / dt;
    by_model = a > 0.0 ? b / (2.0 * a) : 0.0;
    limit = minimum(minimum(c->maximum_discharge_current_a, by_voltage), by_model);
    if (limit <= 0.0) { r->load_energy_unserved_j = requested; return PYTYLIKI_CAPACITOR_OK; }
    maximum = b * limit - a * limit * limit;
    if (target <= maximum) {
        disc = b * b - 4.0 * a * target;
        if (!isfinite(disc) || disc < 0.0) return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
        current = 2.0 * target / (b + sqrt(disc));
    } else current = limit;
    delta = v0 * current * dt - current * current * dt * dt / (2.0 * cap);
    esr = current * current * resistance * dt;
    terminal = delta - esr;
    if (terminal < 0.0 && terminal > -1e-12) terminal = 0.0;
    if (terminal < 0.0) return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    delivered = terminal * c->converter_efficiency;
    energy = s->stored_energy_j - delta;
    if (energy < 0.0 && energy > -1e-12) energy = 0.0;
    if (!isfinite(current) || !isfinite(delta) || !isfinite(esr) ||
        !isfinite(terminal) || !isfinite(delivered) || !isfinite(energy) || energy < 0.0)
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    voltage = sqrt(2.0 * energy / cap);
    if (!isfinite(voltage) || voltage < c->minimum_voltage_v * (1.0 - 1e-10))
        return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    if (voltage < c->minimum_voltage_v) {
        voltage = c->minimum_voltage_v; energy = 0.5 * cap * voltage * voltage;
    }
    loss = terminal - delivered;
    s->voltage_v = voltage; s->stored_energy_j = energy;
    s->delivered_load_energy_j += delivered;
    s->converter_loss_j += loss; s->esr_loss_j += esr;
    r->load_energy_delivered_j = delivered;
    r->load_energy_unserved_j = requested - delivered;
    r->capacitor_current_a = current; r->converter_loss_j = loss; r->esr_loss_j = esr;
    return state_finite(s) ? PYTYLIKI_CAPACITOR_OK : PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
}

pytyliki_capacitor_status pytyliki_capacitor_recovery_init(
    const pytyliki_capacitor_config *c, pytyliki_capacitor_state *s)
{
    pytyliki_capacitor_state initial;
    if (c == NULL || s == NULL) return PYTYLIKI_CAPACITOR_INVALID_ARGUMENT;
    if (!config_valid(c)) return PYTYLIKI_CAPACITOR_INVALID_CONFIG;
    memset(&initial, 0, sizeof(initial));
    initial.voltage_v = c->initial_voltage_v;
    initial.stored_energy_j = 0.5 * c->capacitance_f *
                              c->initial_voltage_v * c->initial_voltage_v;
    if (!isfinite(initial.stored_energy_j)) return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    *s = initial;
    return PYTYLIKI_CAPACITOR_OK;
}

pytyliki_capacitor_status pytyliki_capacitor_recovery_step(
    const pytyliki_capacitor_config *c, pytyliki_capacitor_state *s,
    const pytyliki_capacitor_sample *p, pytyliki_capacitor_result *r)
{
    pytyliki_capacitor_state next;
    pytyliki_capacitor_result out;
    pytyliki_capacitor_status status;
    if (c == NULL || s == NULL || p == NULL || r == NULL)
        return PYTYLIKI_CAPACITOR_INVALID_ARGUMENT;
    if (!config_valid(c)) return PYTYLIKI_CAPACITOR_INVALID_CONFIG;
    if (!sample_valid(p)) return PYTYLIKI_CAPACITOR_INVALID_ARGUMENT;
    if (!state_valid(c, s)) return PYTYLIKI_CAPACITOR_INVALID_STATE;
    if (s->step_count == UINT64_MAX) return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    next = *s; memset(&out, 0, sizeof(out));
    out.stored_energy_before_j = s->stored_energy_j;
    out.voltage_before_v = s->voltage_v;
    switch (p->flow) {
    case PYTYLIKI_CAPACITOR_SOURCE_CHARGE:
        next.reverse_mode_active = 0;
        status = charge_step(c, &next, p, &out);
        if (status != PYTYLIKI_CAPACITOR_OK) return status;
        next.accepted_source_energy_j += out.bus_energy_accepted_j;
        next.rejected_source_energy_j += out.bus_energy_rejected_j;
        break;
    case PYTYLIKI_CAPACITOR_LOAD_DISCHARGE:
        next.reverse_mode_active = 0;
        status = discharge_step(c, &next, p, &out);
        if (status != PYTYLIKI_CAPACITOR_OK) return status;
        break;
    case PYTYLIKI_CAPACITOR_REGENERATIVE_CHARGE:
        if (next.reverse_mode_active) {
            if (p->current_a <= c->reverse_exit_current_a) next.reverse_mode_active = 0;
        } else if (p->current_a >= c->reverse_enter_current_a) next.reverse_mode_active = 1;
        if (next.reverse_mode_active) {
            status = charge_step(c, &next, p, &out);
            if (status != PYTYLIKI_CAPACITOR_OK) return status;
            next.recovered_regenerative_energy_j += out.bus_energy_accepted_j;
        } else {
            out.bus_energy_requested_j = p->bus_voltage_v * p->current_a * p->dt_seconds;
            out.bus_energy_rejected_j = out.bus_energy_requested_j;
        }
        next.rejected_regenerative_energy_j += out.bus_energy_rejected_j;
        break;
    default: return PYTYLIKI_CAPACITOR_INVALID_ARGUMENT;
    }
    next.step_count += 1u;
    out.stored_energy_after_j = next.stored_energy_j;
    out.voltage_after_v = next.voltage_v;
    out.reverse_mode_active = next.reverse_mode_active;
    if (!state_finite(&next) || !isfinite(out.bus_energy_requested_j) ||
        !isfinite(out.bus_energy_accepted_j) || !isfinite(out.bus_energy_rejected_j) ||
        !isfinite(out.load_energy_delivered_j) || !isfinite(out.load_energy_unserved_j) ||
        !isfinite(out.stored_energy_after_j) || !isfinite(out.voltage_after_v) ||
        !isfinite(out.capacitor_current_a) || !isfinite(out.converter_loss_j) ||
        !isfinite(out.esr_loss_j)) return PYTYLIKI_CAPACITOR_NUMERIC_RANGE;
    *s = next; *r = out;
    return PYTYLIKI_CAPACITOR_OK;
}
const char *pytyliki_capacitor_status_name(pytyliki_capacitor_status status)
{
    switch (status) {
    case PYTYLIKI_CAPACITOR_OK: return "ok";
    case PYTYLIKI_CAPACITOR_INVALID_ARGUMENT: return "invalid_argument";
    case PYTYLIKI_CAPACITOR_INVALID_CONFIG: return "invalid_config";
    case PYTYLIKI_CAPACITOR_INVALID_STATE: return "invalid_state";
    case PYTYLIKI_CAPACITOR_NUMERIC_RANGE: return "numeric_range";
    default: return "unknown_status";
    }
}
