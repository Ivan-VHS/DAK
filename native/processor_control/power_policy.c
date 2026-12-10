#include "dak/power_policy.h"

#include <string.h>

#define DAK_POWER_DEFAULT_SAMPLE_AGE_MS UINT32_C(15000)
#define DAK_POWER_DEFAULT_ENTER_BATTERY_PERCENT UINT32_C(30)
#define DAK_POWER_DEFAULT_EXIT_BATTERY_PERCENT UINT32_C(35)
#define DAK_POWER_DEFAULT_CRITICAL_BATTERY_PERCENT UINT32_C(10)
#define DAK_POWER_DEFAULT_THERMAL_ENTER_PERMILLE UINT32_C(850)
#define DAK_POWER_DEFAULT_THERMAL_EXIT_PERMILLE UINT32_C(700)
#define DAK_POWER_DEFAULT_RESOURCE_PRESSURE_PERMILLE UINT32_C(850)
#define DAK_POWER_DEFAULT_DWELL_MS UINT32_C(10000)

static int power_profile_valid(DakProcessorPowerProfile profile) {
    return (unsigned)profile <= (unsigned)DAK_PROCESSOR_POWER_THERMAL_GUARD;
}

static int bytes_are_zero(const uint8_t *bytes, size_t count) {
    for (size_t index = 0U; index < count; ++index) {
        if (bytes[index] != 0U) return 0;
    }
    return 1;
}

void dak_power_policy_config_default(DakPowerPolicyConfig *config) {
    if (config == NULL) return;
    config->max_sample_age_ms = DAK_POWER_DEFAULT_SAMPLE_AGE_MS;
    config->efficiency_enter_battery_percent =
        DAK_POWER_DEFAULT_ENTER_BATTERY_PERCENT;
    config->efficiency_exit_battery_percent =
        DAK_POWER_DEFAULT_EXIT_BATTERY_PERCENT;
    config->critical_battery_percent =
        DAK_POWER_DEFAULT_CRITICAL_BATTERY_PERCENT;
    config->thermal_enter_permille = DAK_POWER_DEFAULT_THERMAL_ENTER_PERMILLE;
    config->thermal_exit_permille = DAK_POWER_DEFAULT_THERMAL_EXIT_PERMILLE;
    config->resource_pressure_permille =
        DAK_POWER_DEFAULT_RESOURCE_PRESSURE_PERMILLE;
    config->minimum_dwell_ms = DAK_POWER_DEFAULT_DWELL_MS;
}

DakProcessorStatus dak_power_policy_config_validate(
    const DakPowerPolicyConfig *config
) {
    if (config == NULL) return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (config->max_sample_age_ms == 0U ||
        config->max_sample_age_ms > DAK_POWER_POLICY_MAX_SAMPLE_AGE_MS ||
        config->critical_battery_percent >=
            config->efficiency_enter_battery_percent ||
        config->efficiency_enter_battery_percent >=
            config->efficiency_exit_battery_percent ||
        config->efficiency_exit_battery_percent > 100U ||
        config->critical_battery_percent > 100U ||
        config->thermal_exit_permille >= config->thermal_enter_permille ||
        config->thermal_enter_permille > 1000U ||
        config->resource_pressure_permille > 1000U ||
        config->minimum_dwell_ms > DAK_POWER_POLICY_MAX_DWELL_MS) {
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    }
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_power_policy_state_init(
    DakPowerPolicyState *state,
    DakProcessorPowerProfile initial_profile,
    uint64_t now_ms
) {
    if (state == NULL || !power_profile_valid(initial_profile))
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    memset(state, 0, sizeof(*state));
    state->profile = initial_profile;
    state->preferred_profile =
        initial_profile == DAK_PROCESSOR_POWER_THERMAL_GUARD
            ? DAK_PROCESSOR_POWER_BALANCED
            : initial_profile;
    state->last_transition_at_ms = now_ms;
    state->last_sample_at_ms = 0U;
    state->initialized = 1U;
    state->has_sample = 0U;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus telemetry_validate(
    const DakPowerPolicyConfig *config,
    const DakPowerTelemetry *sample,
    uint64_t now_ms
) {
    if (sample == NULL ||
        (sample->valid_metrics & ~(uint32_t)DAK_POWER_METRICS_KNOWN) != 0U ||
        (unsigned)sample->power_source > (unsigned)DAK_POWER_SOURCE_BATTERY ||
        sample->performance_override > 1U ||
        !bytes_are_zero(sample->reserved, sizeof(sample->reserved))) {
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    }
    if (sample->captured_at_ms > now_ms ||
        now_ms - sample->captured_at_ms > (uint64_t)config->max_sample_age_ms) {
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    }

    if (((sample->valid_metrics & DAK_POWER_METRIC_CPU_PRESSURE) != 0U &&
         sample->cpu_pressure_permille > 1000U) ||
        ((sample->valid_metrics & DAK_POWER_METRIC_MEMORY_PRESSURE) != 0U &&
         sample->memory_pressure_permille > 1000U) ||
        ((sample->valid_metrics & DAK_POWER_METRIC_THERMAL_PRESSURE) != 0U &&
         sample->thermal_pressure_permille > 1000U) ||
        ((sample->valid_metrics & DAK_POWER_METRIC_IO_PRESSURE) != 0U &&
         sample->io_pressure_permille > 1000U) ||
        ((sample->valid_metrics & DAK_POWER_METRIC_BATTERY_PERCENT) != 0U &&
         sample->battery_percent > 100U)) {
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    }
    return DAK_PROCESSOR_OK;
}

static int metric_is_valid(const DakPowerTelemetry *sample, uint32_t metric) {
    return (sample->valid_metrics & metric) != 0U;
}

static int pressure_is_high(
    const DakPowerTelemetry *sample,
    uint32_t threshold
) {
    return
        (metric_is_valid(sample, DAK_POWER_METRIC_CPU_PRESSURE) &&
         sample->cpu_pressure_permille >= threshold) ||
        (metric_is_valid(sample, DAK_POWER_METRIC_MEMORY_PRESSURE) &&
         sample->memory_pressure_permille >= threshold) ||
        (metric_is_valid(sample, DAK_POWER_METRIC_THERMAL_PRESSURE) &&
         sample->thermal_pressure_permille >= threshold) ||
        (metric_is_valid(sample, DAK_POWER_METRIC_IO_PRESSURE) &&
         sample->io_pressure_permille >= threshold);
}

static void profile_budget(
    DakProcessorPowerProfile profile,
    uint32_t *budget_permille,
    uint32_t *maintenance_interval_ms
) {
    switch (profile) {
    case DAK_PROCESSOR_POWER_PERFORMANCE:
        *budget_permille = 1000U;
        *maintenance_interval_ms = 10000U;
        break;
    case DAK_PROCESSOR_POWER_EFFICIENCY:
        *budget_permille = 400U;
        *maintenance_interval_ms = 60000U;
        break;
    case DAK_PROCESSOR_POWER_QUIET:
        *budget_permille = 600U;
        *maintenance_interval_ms = 30000U;
        break;
    case DAK_PROCESSOR_POWER_THERMAL_GUARD:
        *budget_permille = 200U;
        *maintenance_interval_ms = 60000U;
        break;
    case DAK_PROCESSOR_POWER_BALANCED:
    default:
        *budget_permille = 750U;
        *maintenance_interval_ms = 15000U;
        break;
    }
}

DakProcessorStatus dak_power_policy_evaluate(
    const DakPowerPolicyConfig *config,
    const DakPowerTelemetry *sample,
    uint64_t now_ms,
    DakPowerPolicyState *state,
    DakPowerDecision *decision
) {
    if (state == NULL || decision == NULL)
        return DAK_PROCESSOR_INVALID_ARGUMENT;

    DakProcessorStatus status = dak_power_policy_config_validate(config);
    if (status != DAK_PROCESSOR_OK) return status;
    status = telemetry_validate(config, sample, now_ms);
    if (status != DAK_PROCESSOR_OK) return status;

    if (state->initialized != 1U || state->has_sample > 1U ||
        !power_profile_valid(state->profile) ||
        !power_profile_valid(state->preferred_profile) ||
        state->preferred_profile == DAK_PROCESSOR_POWER_THERMAL_GUARD ||
        !bytes_are_zero(state->reserved, sizeof(state->reserved)) ||
        state->last_transition_at_ms > now_ms ||
        (state->has_sample != 0U && state->last_sample_at_ms > now_ms)) {
        return DAK_PROCESSOR_INVALID_STATE;
    }
    if (state->has_sample != 0U &&
        sample->captured_at_ms <= state->last_sample_at_ms) {
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    }

    const int thermal_valid =
        metric_is_valid(sample, DAK_POWER_METRIC_THERMAL_PRESSURE);
    const int thermal_enter =
        thermal_valid &&
        sample->thermal_pressure_permille >= config->thermal_enter_permille;
    const int thermal_stays_active =
        state->profile == DAK_PROCESSOR_POWER_THERMAL_GUARD &&
        (!thermal_valid ||
         sample->thermal_pressure_permille > config->thermal_exit_permille);

    const int battery_valid =
        metric_is_valid(sample, DAK_POWER_METRIC_BATTERY_PERCENT);
    const int on_battery = sample->power_source == DAK_POWER_SOURCE_BATTERY;
    const int critical_battery =
        on_battery && battery_valid &&
        sample->battery_percent <= config->critical_battery_percent;
    const int battery_enters_efficiency =
        on_battery && battery_valid &&
        sample->battery_percent <= config->efficiency_enter_battery_percent;
    const int battery_stays_efficiency =
        state->profile == DAK_PROCESSOR_POWER_EFFICIENCY &&
        (sample->power_source == DAK_POWER_SOURCE_UNKNOWN ||
         (on_battery &&
          (!battery_valid ||
           sample->battery_percent < config->efficiency_exit_battery_percent)));

    DakProcessorPowerProfile desired = state->preferred_profile;
    if (thermal_enter || thermal_stays_active) {
        desired = DAK_PROCESSOR_POWER_THERMAL_GUARD;
    } else if (critical_battery) {
        desired = DAK_PROCESSOR_POWER_EFFICIENCY;
    } else if (sample->performance_override != 0U) {
        desired = DAK_PROCESSOR_POWER_PERFORMANCE;
    } else if (battery_enters_efficiency || battery_stays_efficiency) {
        desired = DAK_PROCESSOR_POWER_EFFICIENCY;
    }

    const int leaving_thermal_guard =
        state->profile == DAK_PROCESSOR_POWER_THERMAL_GUARD &&
        desired != DAK_PROCESSOR_POWER_THERMAL_GUARD;
    const int entering_thermal_guard =
        desired == DAK_PROCESSOR_POWER_THERMAL_GUARD &&
        state->profile != DAK_PROCESSOR_POWER_THERMAL_GUARD;
    const int user_override = sample->performance_override != 0U;
    const int urgent = entering_thermal_guard || leaving_thermal_guard ||
                       critical_battery || user_override;

    DakPowerPolicyState next_state = *state;
    DakProcessorPowerProfile selected = desired;
    if (desired != state->profile && !urgent &&
        now_ms - state->last_transition_at_ms <
            (uint64_t)config->minimum_dwell_ms) {
        selected = state->profile;
    }
    if (selected != state->profile) {
        next_state.profile = selected;
        next_state.last_transition_at_ms = now_ms;
    }
    next_state.last_sample_at_ms = sample->captured_at_ms;
    next_state.has_sample = 1U;

    DakPowerDecision next_decision;
    memset(&next_decision, 0, sizeof(next_decision));
    next_decision.profile = selected;
    next_decision.observed_metrics = sample->valid_metrics;
    next_decision.max_sample_age_ms = config->max_sample_age_ms;
    next_decision.sample_timestamp_ms = sample->captured_at_ms;
    profile_budget(selected, &next_decision.background_budget_permille,
                   &next_decision.maintenance_interval_ms);

    if (selected == DAK_PROCESSOR_POWER_THERMAL_GUARD)
        next_decision.reason_flags |= DAK_POWER_REASON_THERMAL_GUARD;
    if (selected == DAK_PROCESSOR_POWER_EFFICIENCY && on_battery &&
        (!battery_valid ||
         sample->battery_percent < config->efficiency_exit_battery_percent)) {
        next_decision.reason_flags |= DAK_POWER_REASON_BATTERY_SAVER;
    }
    if (critical_battery)
        next_decision.reason_flags |= DAK_POWER_REASON_CRITICAL_BATTERY;
    if (selected == DAK_PROCESSOR_POWER_PERFORMANCE && user_override)
        next_decision.reason_flags |= DAK_POWER_REASON_USER_OVERRIDE;

    const int high_resource_pressure =
        pressure_is_high(sample, config->resource_pressure_permille);
    if (high_resource_pressure) {
        next_decision.reason_flags |= DAK_POWER_REASON_RESOURCE_PRESSURE;
        if (next_decision.background_budget_permille > 300U)
            next_decision.background_budget_permille = 300U;
        if (next_decision.maintenance_interval_ms < 60000U)
            next_decision.maintenance_interval_ms = 60000U;
    }
    if (critical_battery) {
        next_decision.background_budget_permille = 100U;
        next_decision.maintenance_interval_ms = 120000U;
    }

    *state = next_state;
    *decision = next_decision;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_power_policy_apply(
    const DakProcessorPlatformOps *ops,
    uint32_t cpu_id,
    uint32_t topology_generation,
    uint64_t now_ms,
    const DakPowerDecision *decision
) {
    if (decision == NULL || !power_profile_valid(decision->profile) ||
        decision->background_budget_permille > 1000U ||
        decision->maintenance_interval_ms == 0U ||
        (decision->reason_flags & ~(uint32_t)DAK_POWER_REASONS_KNOWN) != 0U ||
        (decision->observed_metrics & ~(uint32_t)DAK_POWER_METRICS_KNOWN) != 0U) {
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    }
    if (decision->max_sample_age_ms == 0U ||
        decision->max_sample_age_ms > DAK_POWER_POLICY_MAX_SAMPLE_AGE_MS ||
        decision->sample_timestamp_ms > now_ms ||
        now_ms - decision->sample_timestamp_ms >
            (uint64_t)decision->max_sample_age_ms) {
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    }
    return dak_processor_apply_power_profile(
        ops, cpu_id, decision->profile, topology_generation
    );
}
