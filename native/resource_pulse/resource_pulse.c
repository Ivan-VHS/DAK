#include "resource_pulse.h"

#include <stddef.h>
#include <string.h>

#define DAK_RESOURCE_PULSE_MAX_THERMAL_MILLICELSIUS 250000
#define DAK_RESOURCE_PULSE_MIN_THERMAL_MILLICELSIUS (-100000)
#define DAK_RESOURCE_PULSE_EVENT_BASE UINT16_C(0x5100)

static int config_valid(const dak_resource_pulse_config_v1 *config) {
    return config != NULL &&
        config->struct_size == sizeof(*config) &&
        config->version == DAK_RESOURCE_PULSE_VERSION &&
        config->cpu_warning_permille > 0u &&
        config->cpu_warning_permille < config->cpu_critical_permille &&
        config->cpu_critical_permille <= 1000u &&
        config->memory_critical_basis_points > 0u &&
        config->memory_critical_basis_points < config->memory_warning_basis_points &&
        config->memory_warning_basis_points <= 10000u &&
        config->io_warning_basis_points > 0u &&
        config->io_warning_basis_points < config->io_critical_basis_points &&
        config->io_critical_basis_points <= 10000u &&
        config->thermal_warning_millicelsius > DAK_RESOURCE_PULSE_MIN_THERMAL_MILLICELSIUS &&
        config->thermal_warning_millicelsius < config->thermal_critical_millicelsius &&
        config->thermal_critical_millicelsius <= DAK_RESOURCE_PULSE_MAX_THERMAL_MILLICELSIUS &&
        config->reserved == 0u;
}

static int sample_valid(const dak_resource_pulse_sample_v1 *sample) {
    if (sample == NULL ||
        sample->struct_size != sizeof(*sample) ||
        sample->version != DAK_RESOURCE_PULSE_VERSION ||
        sample->observed_at_ticks == 0u ||
        sample->valid_metrics == 0u ||
        (sample->valid_metrics & ~((uint32_t)DAK_RESOURCE_PULSE_ALL_METRICS)) != 0u ||
        sample->reserved != 0u || sample->reserved_cpu != 0u ||
        sample->reserved_thermal != 0u) {
        return 0;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_CPU) != 0u &&
        sample->cpu_load_permille > 1000u) {
        return 0;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_MEMORY) != 0u &&
        (sample->memory_total_bytes == 0u ||
         sample->memory_available_bytes > sample->memory_total_bytes)) {
        return 0;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_IO) != 0u &&
        (sample->io_queue_capacity == 0u ||
         sample->io_queue_depth > sample->io_queue_capacity)) {
        return 0;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_THERMAL) != 0u &&
        (sample->thermal_millicelsius < DAK_RESOURCE_PULSE_MIN_THERMAL_MILLICELSIUS ||
         sample->thermal_millicelsius > DAK_RESOURCE_PULSE_MAX_THERMAL_MILLICELSIUS)) {
        return 0;
    }
    return 1;
}

/* Computes floor(total * basis_points / 10000) without overflowing uint64_t. */
static uint64_t fraction_floor(uint64_t total, uint32_t basis_points) {
    const uint64_t whole = total / UINT64_C(10000);
    const uint64_t remainder = total % UINT64_C(10000);
    return whole * basis_points + (remainder * basis_points) / UINT64_C(10000);
}

static uint8_t classify_high(uint32_t value, uint32_t warning, uint32_t critical) {
    if (value >= critical) return (uint8_t)DAK_RESOURCE_METRIC_CRITICAL;
    if (value >= warning) return (uint8_t)DAK_RESOURCE_METRIC_WARNING;
    return (uint8_t)DAK_RESOURCE_METRIC_NORMAL;
}

static uint8_t classify_low(uint64_t value, uint64_t warning, uint64_t critical) {
    if (value <= critical) return (uint8_t)DAK_RESOURCE_METRIC_CRITICAL;
    if (value <= warning) return (uint8_t)DAK_RESOURCE_METRIC_WARNING;
    return (uint8_t)DAK_RESOURCE_METRIC_NORMAL;
}

static void result_init(dak_resource_pulse_result_v1 *result) {
    memset(result, 0, sizeof(*result));
    result->struct_size = (uint32_t)sizeof(*result);
    result->version = DAK_RESOURCE_PULSE_VERSION;
    result->health_state = (uint32_t)DAK_RESOURCE_HEALTH_UNKNOWN;
    result->fault_guard_status = (uint32_t)DAK_FAULT_GUARD_OK;
    result->event_journal_status = (uint32_t)DAK_EVENT_JOURNAL_OK;
}

static int pulse_state_valid(const dak_resource_pulse_v1 *pulse) {
    if (pulse == NULL || pulse->struct_size != sizeof(*pulse) ||
        pulse->version != DAK_RESOURCE_PULSE_VERSION || pulse->journal == NULL ||
        pulse->fault_guard == NULL || pulse->next_sequence == 0u ||
        pulse->has_sample > 1u ||
        pulse->last_health_state > (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL ||
        (pulse->last_coverage_mask & ~((uint32_t)DAK_RESOURCE_PULSE_ALL_METRICS)) != 0u ||
        !config_valid(&pulse->config)) {
        return 0;
    }
    for (size_t index = 0u; index < sizeof(pulse->reserved); ++index) {
        if (pulse->reserved[index] != 0u) return 0;
    }
    if (pulse->has_sample == 0u &&
        (pulse->last_observed_ticks != 0u || pulse->last_warning_flags != 0u ||
         pulse->last_coverage_mask != 0u ||
         pulse->last_health_state != (uint32_t)DAK_RESOURCE_HEALTH_UNKNOWN)) {
        return 0;
    }
    if (pulse->has_sample != 0u &&
        (pulse->last_observed_ticks == 0u || pulse->last_coverage_mask == 0u)) return 0;
    return 1;
}

void dak_resource_pulse_default_config(dak_resource_pulse_config_v1 *config) {
    if (config == NULL) return;
    memset(config, 0, sizeof(*config));
    config->struct_size = (uint32_t)sizeof(*config);
    config->version = DAK_RESOURCE_PULSE_VERSION;
    config->cpu_warning_permille = 800u;
    config->cpu_critical_permille = 950u;
    config->memory_warning_basis_points = 1500u;
    config->memory_critical_basis_points = 500u;
    config->io_warning_basis_points = 7500u;
    config->io_critical_basis_points = 9500u;
    config->thermal_warning_millicelsius = 85000;
    config->thermal_critical_millicelsius = 95000;
}

dak_resource_pulse_status dak_resource_pulse_init(
    dak_resource_pulse_v1 *pulse,
    dak_event_journal *journal,
    dak_fault_guard_v1 *fault_guard,
    const dak_resource_pulse_config_v1 *config) {
    if (pulse == NULL || journal == NULL || fault_guard == NULL || !config_valid(config)) {
        return DAK_RESOURCE_PULSE_INVALID_ARGUMENT;
    }
    memset(pulse, 0, sizeof(*pulse));
    pulse->struct_size = (uint32_t)sizeof(*pulse);
    pulse->version = DAK_RESOURCE_PULSE_VERSION;
    pulse->journal = journal;
    pulse->fault_guard = fault_guard;
    pulse->config = *config;
    pulse->next_sequence = 1u;
    pulse->last_health_state = (uint32_t)DAK_RESOURCE_HEALTH_UNKNOWN;
    return DAK_RESOURCE_PULSE_OK;
}

static uint32_t classify_sample(
    const dak_resource_pulse_v1 *pulse,
    const dak_resource_pulse_sample_v1 *sample,
    dak_resource_pulse_result_v1 *result) {
    const dak_resource_pulse_config_v1 *config = &pulse->config;
    uint32_t warnings = 0u;
    uint32_t worst = (uint32_t)DAK_RESOURCE_HEALTH_HEALTHY;

    result->coverage_mask = sample->valid_metrics;
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_CPU) != 0u) {
        result->cpu_state = classify_high(sample->cpu_load_permille,
            config->cpu_warning_permille, config->cpu_critical_permille);
        if (result->cpu_state >= DAK_RESOURCE_METRIC_WARNING) {
            warnings |= DAK_FAULT_WARNING_CPU_SATURATED;
        }
        if (result->cpu_state == DAK_RESOURCE_METRIC_CRITICAL) worst = (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL;
        else if (result->cpu_state == DAK_RESOURCE_METRIC_WARNING && worst < (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED) worst = (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_MEMORY) != 0u) {
        const uint64_t warning_bytes = fraction_floor(sample->memory_total_bytes,
            config->memory_warning_basis_points);
        const uint64_t critical_bytes = fraction_floor(sample->memory_total_bytes,
            config->memory_critical_basis_points);
        result->memory_state = classify_low(sample->memory_available_bytes,
            warning_bytes, critical_bytes);
        if (result->memory_state >= DAK_RESOURCE_METRIC_WARNING) warnings |= DAK_FAULT_WARNING_MEMORY_LOW;
        if (result->memory_state == DAK_RESOURCE_METRIC_CRITICAL) warnings |= DAK_FAULT_WARNING_MEMORY_CRITICAL;
        if (result->memory_state == DAK_RESOURCE_METRIC_CRITICAL) worst = (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL;
        else if (result->memory_state == DAK_RESOURCE_METRIC_WARNING && worst < (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED) worst = (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_IO) != 0u) {
        const uint64_t depth = sample->io_queue_depth;
        const uint64_t capacity = sample->io_queue_capacity;
        const uint64_t scaled_depth = depth * UINT64_C(10000);
        const uint64_t warning_limit = capacity * config->io_warning_basis_points;
        const uint64_t critical_limit = capacity * config->io_critical_basis_points;
        if (scaled_depth >= critical_limit) result->io_state = (uint8_t)DAK_RESOURCE_METRIC_CRITICAL;
        else if (scaled_depth >= warning_limit) result->io_state = (uint8_t)DAK_RESOURCE_METRIC_WARNING;
        else result->io_state = (uint8_t)DAK_RESOURCE_METRIC_NORMAL;
        if (result->io_state >= DAK_RESOURCE_METRIC_WARNING) warnings |= DAK_FAULT_WARNING_IO_SATURATED;
        if (result->io_state == DAK_RESOURCE_METRIC_CRITICAL) worst = (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL;
        else if (result->io_state == DAK_RESOURCE_METRIC_WARNING && worst < (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED) worst = (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED;
    }
    if ((sample->valid_metrics & DAK_RESOURCE_PULSE_METRIC_THERMAL) != 0u) {
        if (sample->thermal_millicelsius >= config->thermal_critical_millicelsius) {
            result->thermal_state = (uint8_t)DAK_RESOURCE_METRIC_CRITICAL;
        } else if (sample->thermal_millicelsius >= config->thermal_warning_millicelsius) {
            result->thermal_state = (uint8_t)DAK_RESOURCE_METRIC_WARNING;
        } else {
            result->thermal_state = (uint8_t)DAK_RESOURCE_METRIC_NORMAL;
        }
        if (result->thermal_state >= DAK_RESOURCE_METRIC_WARNING) warnings |= DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT;
        if (result->thermal_state == DAK_RESOURCE_METRIC_CRITICAL) worst = (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL;
        else if (result->thermal_state == DAK_RESOURCE_METRIC_WARNING && worst < (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED) worst = (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED;
    }
    result->warning_flags = warnings;
    /* A partial provider view cannot be labelled globally healthy. */
    if (sample->valid_metrics != DAK_RESOURCE_PULSE_ALL_METRICS &&
        worst == (uint32_t)DAK_RESOURCE_HEALTH_HEALTHY) {
        return (uint32_t)DAK_RESOURCE_HEALTH_UNKNOWN;
    }
    return worst;
}

static dak_event_input make_health_event(uint64_t ticks, uint32_t state,
                                         int coverage_changed) {
    dak_event_input event;
    const char *message;
    memset(&event, 0, sizeof(event));
    event.monotonic_ticks = ticks;
    event.subsystem = DAK_RESOURCE_PULSE_SUBSYSTEM_ID;
    if (coverage_changed && state == (uint32_t)DAK_RESOURCE_HEALTH_UNKNOWN) {
        event.code = UINT16_C(0x5110);
        event.severity = DAK_EVENT_INFO;
        message = "resource pulse: coverage changed";
    } else if (state == (uint32_t)DAK_RESOURCE_HEALTH_CRITICAL) {
        event.code = (uint16_t)(DAK_RESOURCE_PULSE_EVENT_BASE + state);
        event.severity = DAK_EVENT_ERROR;
        message = "resource pulse: critical";
    } else if (state == (uint32_t)DAK_RESOURCE_HEALTH_DEGRADED) {
        event.code = (uint16_t)(DAK_RESOURCE_PULSE_EVENT_BASE + state);
        event.severity = DAK_EVENT_WARNING;
        message = "resource pulse: degraded";
    } else if (state == (uint32_t)DAK_RESOURCE_HEALTH_HEALTHY) {
        event.code = (uint16_t)(DAK_RESOURCE_PULSE_EVENT_BASE + state);
        event.severity = DAK_EVENT_INFO;
        message = "resource pulse: healthy";
    } else {
        event.code = (uint16_t)(DAK_RESOURCE_PULSE_EVENT_BASE + state);
        event.severity = DAK_EVENT_INFO;
        message = "resource pulse: coverage incomplete";
    }
    (void)strncpy(event.message, message, sizeof(event.message) - 1u);
    event.message[sizeof(event.message) - 1u] = '\0';
    return event;
}

dak_resource_pulse_status dak_resource_pulse_observe(
    dak_resource_pulse_v1 *pulse,
    const dak_resource_pulse_sample_v1 *sample,
    dak_resource_pulse_result_v1 *result) {
    dak_resource_pulse_status final_status = DAK_RESOURCE_PULSE_OK;
    uint32_t health_state;
    uint64_t event_sequence = 0u;
    dak_fault_decision_v1 decision;
    dak_fault_guard_status guard_status = DAK_FAULT_GUARD_OK;
    dak_event_journal_status journal_status = DAK_EVENT_JOURNAL_OK;

    if (result == NULL) return DAK_RESOURCE_PULSE_INVALID_ARGUMENT;
    result_init(result);
    if (!pulse_state_valid(pulse)) return DAK_RESOURCE_PULSE_INVALID_STATE;
    if (!sample_valid(sample)) return DAK_RESOURCE_PULSE_INVALID_ARGUMENT;
    if (pulse->has_sample != 0u && sample->observed_at_ticks < pulse->last_observed_ticks) {
        return DAK_RESOURCE_PULSE_TIME_REGRESSION;
    }
    if (pulse->next_sequence == UINT64_MAX) return DAK_RESOURCE_PULSE_SEQUENCE_EXHAUSTED;

    result->sequence = pulse->next_sequence;
    result->observed_at_ticks = sample->observed_at_ticks;
    health_state = classify_sample(pulse, sample, result);
    result->health_state = health_state;

    memset(&decision, 0, sizeof(decision));
    if (result->warning_flags != 0u) {
        dak_fault_observation_v1 observation;
        memset(&observation, 0, sizeof(observation));
        observation.struct_size = (uint32_t)sizeof(observation);
        observation.version = DAK_FAULT_GUARD_VERSION;
        observation.observed_at_ticks = sample->observed_at_ticks;
        observation.subject_id = DAK_RESOURCE_PULSE_SUBJECT_ID;
        observation.code_namespace = DAK_FAULT_NS_DUCK_NATIVE;
        observation.source = DAK_FAULT_SOURCE_UNKNOWN;
        observation.domain = DAK_FAULT_DOMAIN_UNKNOWN;
        observation.severity = DAK_FAULT_SEVERITY_WARNING;
        observation.warning_flags = result->warning_flags;
        guard_status = dak_fault_guard_evaluate(pulse->fault_guard, &observation, &decision);
        result->recommended_actions = decision.actions;
        result->fault_guard_sequence = decision.sequence;
        result->fault_guard_status = (uint32_t)guard_status;
        if (guard_status != DAK_FAULT_GUARD_OK) final_status = DAK_RESOURCE_PULSE_POLICY_ERROR;
    }

    if (pulse->has_sample == 0u || health_state != pulse->last_health_state ||
        result->warning_flags != pulse->last_warning_flags ||
        result->coverage_mask != pulse->last_coverage_mask) {
        const int coverage_changed = pulse->has_sample != 0u &&
            result->coverage_mask != pulse->last_coverage_mask;
        const dak_event_input event = make_health_event(
            sample->observed_at_ticks, health_state, coverage_changed);
        journal_status = dak_event_journal_append(pulse->journal, &event, &event_sequence);
        result->event_journal_status = (uint32_t)journal_status;
        if (journal_status == DAK_EVENT_JOURNAL_OK) {
            result->event_recorded = 1u;
            result->event_sequence = event_sequence;
        } else if (journal_status == DAK_EVENT_JOURNAL_FULL) {
            if (final_status == DAK_RESOURCE_PULSE_OK) final_status = DAK_RESOURCE_PULSE_JOURNAL_FULL;
        } else {
            if (final_status == DAK_RESOURCE_PULSE_OK) final_status = DAK_RESOURCE_PULSE_JOURNAL_ERROR;
        }
    }

    pulse->last_observed_ticks = sample->observed_at_ticks;
    pulse->last_warning_flags = result->warning_flags;
    pulse->last_coverage_mask = result->coverage_mask;
    pulse->last_health_state = health_state;
    pulse->has_sample = 1u;
    ++pulse->next_sequence;
    return final_status;
}

const char *dak_resource_pulse_status_name(dak_resource_pulse_status status) {
    switch (status) {
        case DAK_RESOURCE_PULSE_OK: return "ok";
        case DAK_RESOURCE_PULSE_INVALID_ARGUMENT: return "invalid argument";
        case DAK_RESOURCE_PULSE_INVALID_STATE: return "invalid state";
        case DAK_RESOURCE_PULSE_TIME_REGRESSION: return "monotonic time regression";
        case DAK_RESOURCE_PULSE_SEQUENCE_EXHAUSTED: return "sequence exhausted";
        case DAK_RESOURCE_PULSE_POLICY_ERROR: return "fault policy error";
        case DAK_RESOURCE_PULSE_JOURNAL_FULL: return "event journal full";
        case DAK_RESOURCE_PULSE_JOURNAL_ERROR: return "event journal error";
        default: return "unknown resource pulse status";
    }
}

const char *dak_resource_health_state_name(dak_resource_health_state state) {
    switch (state) {
        case DAK_RESOURCE_HEALTH_UNKNOWN: return "unknown";
        case DAK_RESOURCE_HEALTH_HEALTHY: return "healthy";
        case DAK_RESOURCE_HEALTH_DEGRADED: return "degraded";
        case DAK_RESOURCE_HEALTH_CRITICAL: return "critical";
        default: return "invalid";
    }
}
