#include "dak/system_fabric.h"

#include <limits.h>
#include <string.h>

static int add_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (out == NULL || a > UINT64_MAX - b) return 0;
    *out = a + b;
    return 1;
}

static int mul_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (out == NULL || (b != 0U && a > UINT64_MAX / b)) return 0;
    *out = a * b;
    return 1;
}

static int add_i64(int64_t a, int64_t b, int64_t *out) {
    if (out == NULL || (b > 0 && a > INT64_MAX - b) ||
        (b < 0 && a < INT64_MIN - b)) return 0;
    *out = a + b;
    return 1;
}

DakFabricStatus dak_fabric_cpu_reverse_step(
    const DakFabricCpuState *current, const DakFabricCpuState *previous,
    int cpu_quiescent, int rollback_capability, DakFabricCpuState *restored) {
    if (current == NULL || previous == NULL || restored == NULL)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (current->cpu_id != previous->cpu_id || current->generation == 0U ||
        previous->generation == UINT64_MAX ||
        previous->generation + UINT64_C(1) != current->generation)
        return DAK_FABRIC_INVALID_STATE;
    if (cpu_quiescent == 0 || rollback_capability == 0)
        return DAK_FABRIC_ACCESS_DENIED;
    *restored = *previous;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_cold_difference(
    const DakFabricThermalSample *before, const DakFabricThermalSample *after,
    DakFabricThermalDelta *delta) {
    if (before == NULL || after == NULL || delta == NULL)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (after->timestamp_ns <= before->timestamp_ns)
        return DAK_FABRIC_INVALID_STATE;
    delta->elapsed_ns = after->timestamp_ns - before->timestamp_ns;
    delta->cpu_delta_millicelsius = (int64_t)after->cpu_millicelsius - before->cpu_millicelsius;
    delta->gpu_delta_millicelsius = (int64_t)after->gpu_millicelsius - before->gpu_millicelsius;
    delta->board_delta_millicelsius = (int64_t)after->board_millicelsius - before->board_millicelsius;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_plan_exponent(
    uint64_t base, uint32_t exponent, uint64_t local_estimate_ns,
    uint64_t cloud_estimate_ns, uint64_t network_latency_ns,
    int cloud_available, DakFabricExponentPlan *plan) {
    if (plan == NULL || exponent > 63U || cloud_available < 0 || cloud_available > 1)
        return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t value = UINT64_C(1);
    for (uint32_t i = 0U; i < exponent; ++i)
        if (!mul_u64(value, base, &value)) return DAK_FABRIC_OVERFLOW;
    uint64_t remote_cost = 0U;
    if (!add_u64(cloud_estimate_ns, network_latency_ns, &remote_cost))
        return DAK_FABRIC_OVERFLOW;
    plan->value = value;
    plan->local_estimate_ns = local_estimate_ns;
    plan->cloud_estimate_ns = cloud_estimate_ns;
    plan->network_latency_ns = network_latency_ns;
    plan->cloud_available = (uint8_t)cloud_available;
    plan->recommend_cloud = (uint8_t)(cloud_available != 0 && remote_cost < local_estimate_ns);
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_estimate_copper_cooling(
    int32_t ambient_millicelsius, int32_t temperature_limit_millicelsius,
    uint32_t package_power_milliwatts,
    uint32_t copper_thermal_resistance_millicelsius_per_watt,
    DakFabricCopperThermalEstimate *estimate) {
    if (estimate == NULL || temperature_limit_millicelsius <= ambient_millicelsius ||
        copper_thermal_resistance_millicelsius_per_watt == 0U ||
        copper_thermal_resistance_millicelsius_per_watt > UINT32_C(1000000))
        return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t product = 0U;
    if (!mul_u64(package_power_milliwatts,
                 copper_thermal_resistance_millicelsius_per_watt, &product))
        return DAK_FABRIC_OVERFLOW;
    const uint64_t rise = product / UINT64_C(1000);
    if (rise > (uint64_t)INT32_MAX || ambient_millicelsius > INT32_MAX - (int32_t)rise)
        return DAK_FABRIC_OVERFLOW;
    const int32_t predicted = ambient_millicelsius + (int32_t)rise;
    estimate->ambient_millicelsius = ambient_millicelsius;
    estimate->temperature_limit_millicelsius = temperature_limit_millicelsius;
    estimate->package_power_milliwatts = package_power_milliwatts;
    estimate->copper_thermal_resistance_millicelsius_per_watt =
        copper_thermal_resistance_millicelsius_per_watt;
    estimate->estimated_temperature_millicelsius = predicted;
    estimate->thermal_headroom_millicelsius = predicted >= temperature_limit_millicelsius
        ? 0U : (uint32_t)((int64_t)temperature_limit_millicelsius - (int64_t)predicted);
    return predicted >= temperature_limit_millicelsius
        ? DAK_FABRIC_OVER_BUDGET : DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_analyze_pcb_load(
    uint32_t current_milliamps, uint32_t resistance_microohms,
    uint32_t loss_limit_milliwatts, DakFabricPcbLoad *load) {
    if (load == NULL || current_milliamps == 0U || resistance_microohms == 0U ||
        loss_limit_milliwatts == 0U || current_milliamps > UINT32_C(1000000))
        return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t current2 = 0U, product = 0U;
    if (!mul_u64(current_milliamps, current_milliamps, &current2) ||
        !mul_u64(current2, resistance_microohms, &product))
        return DAK_FABRIC_OVERFLOW;
    const uint64_t loss = product / UINT64_C(1000000000);
    load->current_milliamps = current_milliamps;
    load->resistance_microohms = resistance_microohms;
    load->loss_limit_milliwatts = loss_limit_milliwatts;
    load->estimated_loss_milliwatts = loss;
    load->within_limit = (uint8_t)(loss <= loss_limit_milliwatts);
    return load->within_limit != 0U ? DAK_FABRIC_OK : DAK_FABRIC_OVER_BUDGET;
}

DakFabricStatus dak_fabric_sum_peripheral_power(
    const DakFabricPeripheralPower *devices, size_t device_count,
    uint64_t system_power_budget_milliwatts, DakFabricPowerSummary *summary) {
    if (summary == NULL || devices == NULL || device_count == 0U ||
        device_count > DAK_FABRIC_MAX_DEVICES || system_power_budget_milliwatts == 0U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t total = 0U;
    for (size_t i = 0U; i < device_count; ++i) {
        if (devices[i].device_id == 0U) return DAK_FABRIC_INVALID_ARGUMENT;
        for (size_t j = 0U; j < i; ++j)
            if (devices[i].device_id == devices[j].device_id) return DAK_FABRIC_INVALID_STATE;
        if (!add_u64(total, devices[i].measured_power_milliwatts, &total))
            return DAK_FABRIC_OVERFLOW;
    }
    summary->total_power_milliwatts = total;
    summary->budget_headroom_milliwatts = total >= system_power_budget_milliwatts
        ? 0U : system_power_budget_milliwatts - total;
    summary->device_count = (uint32_t)device_count;
    summary->within_budget = (uint8_t)(total <= system_power_budget_milliwatts);
    return summary->within_budget != 0U ? DAK_FABRIC_OK : DAK_FABRIC_OVER_BUDGET;
}

DakFabricStatus dak_fabric_decide_boost(DakFabricBoostDecision *decision) {
    if (decision == NULL || decision->requested_extra_milliwatts == 0U ||
        decision->maximum_extra_milliwatts == 0U ||
        decision->minimum_thermal_headroom_millicelsius == 0U ||
        decision->driver_supports_boost > 1U || decision->os_policy_allows_boost > 1U ||
        decision->hardware_fault > 1U) return DAK_FABRIC_INVALID_ARGUMENT;
    decision->granted_extra_milliwatts = 0U;
    if (decision->hardware_fault != 0U || decision->driver_supports_boost == 0U ||
        decision->os_policy_allows_boost == 0U ||
        decision->thermal_headroom_millicelsius < decision->minimum_thermal_headroom_millicelsius ||
        decision->power_headroom_milliwatts == 0U) return DAK_FABRIC_ACCESS_DENIED;
    uint64_t grant = decision->requested_extra_milliwatts;
    if (grant > decision->maximum_extra_milliwatts) grant = decision->maximum_extra_milliwatts;
    if (grant > decision->power_headroom_milliwatts) grant = decision->power_headroom_milliwatts;
    if (grant == 0U || grant > UINT32_MAX) return DAK_FABRIC_OVERFLOW;
    decision->granted_extra_milliwatts = (uint32_t)grant;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_common_hardware_capabilities(
    const uint64_t *device_capabilities, size_t device_count, uint64_t *common_capabilities) {
    if (device_capabilities == NULL || common_capabilities == NULL || device_count == 0U ||
        device_count > DAK_FABRIC_MAX_DEVICES) return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t common = UINT64_MAX;
    for (size_t i = 0U; i < device_count; ++i) common &= device_capabilities[i];
    *common_capabilities = common;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_equal_system_share(
    uint64_t total_units, const uint32_t *weights, size_t participant_count, uint64_t *grants) {
    if (weights == NULL || grants == NULL || participant_count == 0U ||
        participant_count > DAK_FABRIC_MAX_PARTICIPANTS) return DAK_FABRIC_INVALID_ARGUMENT;
    uint64_t sum = 0U;
    for (size_t i = 0U; i < participant_count; ++i) {
        if (weights[i] == 0U || weights[i] > UINT32_C(1000000) ||
            !add_u64(sum, weights[i], &sum) || sum > UINT64_C(1000000))
            return DAK_FABRIC_INVALID_ARGUMENT;
    }
    const uint64_t q = total_units / sum, r = total_units % sum;
    uint64_t allocated = 0U;
    for (size_t i = 0U; i < participant_count; ++i) {
        uint64_t base = 0U, rem = 0U;
        if (!mul_u64(q, weights[i], &base) || !mul_u64(r, weights[i], &rem))
            return DAK_FABRIC_OVERFLOW;
        const uint64_t share = base + rem / sum;
        if (!add_u64(allocated, share, &allocated)) return DAK_FABRIC_OVERFLOW;
        grants[i] = share;
    }
    uint64_t remaining = total_units - allocated;
    for (size_t i = 0U; remaining != 0U && i < participant_count; ++i) {
        ++grants[i];
        --remaining;
    }
    return remaining == 0U ? DAK_FABRIC_OK : DAK_FABRIC_INVALID_STATE;
}

void dak_fabric_debug_log_init(DakFabricDebugLog *log) {
    if (log == NULL) return;
    (void)memset(log, 0, sizeof(*log));
    log->next_sequence = UINT64_C(1);
}

DakFabricStatus dak_fabric_debug_log_push(DakFabricDebugLog *log, const DakFabricDebugEvent *event) {
    if (log == NULL || event == NULL || event->timestamp_ns == 0U ||
        event->cpu_id >= DAK_FABRIC_MAX_PARTICIPANTS || event->severity > 7U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (log->next_sequence == UINT64_MAX) return DAK_FABRIC_OVERFLOW;
    DakFabricDebugEvent stored = *event;
    stored.sequence = log->next_sequence;
    log->events[log->next_index] = stored;
    log->next_index = (log->next_index + 1U) % DAK_FABRIC_MAX_DEBUG_EVENTS;
    if (log->count < DAK_FABRIC_MAX_DEBUG_EVENTS) ++log->count;
    ++log->next_sequence;
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_debug_log_read(
    const DakFabricDebugLog *log, uint64_t after_sequence,
    DakFabricDebugEvent *events, size_t event_capacity, size_t *events_written) {
    if (log == NULL || events_written == NULL || (event_capacity != 0U && events == NULL))
        return DAK_FABRIC_INVALID_ARGUMENT;
    *events_written = 0U;
    if (log->count == 0U) return DAK_FABRIC_OK;
    const uint64_t oldest_seq = log->next_sequence - (uint64_t)log->count;
    const size_t oldest = (log->next_index + DAK_FABRIC_MAX_DEBUG_EVENTS - log->count) %
                          DAK_FABRIC_MAX_DEBUG_EVENTS;
    for (size_t i = 0U; i < log->count; ++i) {
        const DakFabricDebugEvent *event = &log->events[(oldest + i) % DAK_FABRIC_MAX_DEBUG_EVENTS];
        if (event->sequence <= after_sequence || event->sequence < oldest_seq) continue;
        if (*events_written == event_capacity) return DAK_FABRIC_OUTPUT_TOO_SMALL;
        events[*events_written] = *event;
        ++(*events_written);
    }
    return DAK_FABRIC_OK;
}

DakFabricStatus dak_fabric_accumulate_functions(
    const DakFabricFunctionTerm *terms, size_t term_count, int64_t *result) {
    if (result == NULL || (term_count != 0U && terms == NULL) || term_count > 4096U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    int64_t total = 0;
    for (size_t i = 0U; i < term_count; ++i) {
        const uint32_t weight = terms[i].weight;
        if (weight > UINT32_C(1000000)) return DAK_FABRIC_INVALID_ARGUMENT;
        if (weight == 0U) continue;
        const int64_t value = terms[i].value;
        if (value > 0 && value > INT64_MAX / (int64_t)weight) return DAK_FABRIC_OVERFLOW;
        if (value < 0 && value < INT64_MIN / (int64_t)weight) return DAK_FABRIC_OVERFLOW;
        const int64_t weighted = value * (int64_t)weight;
        if (!add_i64(total, weighted, &total)) return DAK_FABRIC_OVERFLOW;
    }
    *result = total;
    return DAK_FABRIC_OK;
}

static uint64_t threshold_ceil(uint64_t total, uint16_t basis_points) {
    const uint64_t whole = (total / UINT64_C(10000)) * basis_points;
    const uint64_t part = ((total % UINT64_C(10000)) * basis_points + UINT64_C(9999)) /
                          UINT64_C(10000);
    return whole + part;
}

DakFabricStatus dak_fabric_accumulate_monopoly(
    DakFabricMonopolyState *state, uint64_t owner_id,
    uint64_t additional_held_time_ns, uint64_t additional_waiting_time_ns,
    uint64_t minimum_hold_time_ns, uint16_t monopoly_threshold_basis_points) {
    if (state == NULL || owner_id == 0U || minimum_hold_time_ns == 0U ||
        monopoly_threshold_basis_points == 0U || monopoly_threshold_basis_points > 10000U)
        return DAK_FABRIC_INVALID_ARGUMENT;
    if (state->owner_id != 0U && state->owner_id != owner_id) return DAK_FABRIC_INVALID_STATE;
    uint64_t held = 0U, waiting = 0U, total = 0U;
    if (!add_u64(state->held_time_ns, additional_held_time_ns, &held) ||
        !add_u64(state->waiting_time_ns, additional_waiting_time_ns, &waiting) ||
        !add_u64(held, waiting, &total)) return DAK_FABRIC_OVERFLOW;
    uint64_t contentions = state->contended_acquisitions;
    if (additional_waiting_time_ns != 0U && !add_u64(contentions, 1U, &contentions))
        return DAK_FABRIC_OVERFLOW;
    state->owner_id = owner_id;
    state->held_time_ns = held;
    state->waiting_time_ns = waiting;
    state->contended_acquisitions = contentions;
    state->monopolized = (uint8_t)(waiting != 0U && held >= minimum_hold_time_ns &&
        held >= threshold_ceil(total, monopoly_threshold_basis_points));
    return DAK_FABRIC_OK;
}

const char *dak_fabric_status_name(DakFabricStatus status) {
    switch (status) {
    case DAK_FABRIC_OK: return "ok";
    case DAK_FABRIC_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_FABRIC_INVALID_STATE: return "invalid-state";
    case DAK_FABRIC_ACCESS_DENIED: return "access-denied";
    case DAK_FABRIC_UNSUPPORTED: return "unsupported";
    case DAK_FABRIC_OVERFLOW: return "overflow";
    case DAK_FABRIC_OVER_BUDGET: return "over-budget";
    case DAK_FABRIC_OUTPUT_TOO_SMALL: return "output-too-small";
    default: return "unknown";
    }
}
