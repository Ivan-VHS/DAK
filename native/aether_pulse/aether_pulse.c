#include "dak/aether_pulse.h"

#include <string.h>

static void clear_history(dak_aether_pulse *pulse)
{
    (void)memset(pulse->history, 0, sizeof(pulse->history));
    pulse->head = 0U;
    pulse->count = 0U;
    pulse->last_sequence = 0U;
    pulse->last_sample_monotonic_ms = 0U;
    pulse->last_observed_monotonic_ms = 0U;
    pulse->has_sample = 0U;
    pulse->has_observed_time = 0U;
}

static uint32_t oldest_index(const dak_aether_pulse *pulse)
{
    return (pulse->head + DAK_AETHER_PULSE_HISTORY_CAPACITY - pulse->count) %
        DAK_AETHER_PULSE_HISTORY_CAPACITY;
}

static void expire_at(dak_aether_pulse *pulse, uint64_t now_ms)
{
    while (pulse->count != 0U) {
        const uint32_t index = oldest_index(pulse);
        const uint64_t timestamp = pulse->history[index].monotonic_ms;
        if (now_ms < timestamp ||
            now_ms - timestamp <= DAK_AETHER_PULSE_RETENTION_MS) {
            break;
        }
        --pulse->count;
    }
}

static int metric_valid(uint32_t mask, uint32_t metric, uint16_t value)
{
    if ((mask & metric) == 0U) {
        return value == 0U;
    }
    return value <= 1000U;
}

static int sample_valid(const dak_aether_pulse_sample_v1 *sample)
{
    if (sample == NULL || sample->sequence == 0U ||
        (sample->valid_mask & ~DAK_AETHER_PULSE_METRIC_ALL) != 0U) {
        return 0;
    }

    return metric_valid(sample->valid_mask, DAK_AETHER_PULSE_METRIC_CPU,
                        sample->cpu_pressure_permille) &&
        metric_valid(sample->valid_mask, DAK_AETHER_PULSE_METRIC_MEMORY,
                     sample->memory_pressure_permille) &&
        metric_valid(sample->valid_mask, DAK_AETHER_PULSE_METRIC_THERMAL,
                     sample->thermal_pressure_permille) &&
        metric_valid(sample->valid_mask, DAK_AETHER_PULSE_METRIC_IO,
                     sample->io_pressure_permille);
}

dak_aether_pulse_status dak_aether_pulse_init(
    dak_aether_pulse *pulse, uint32_t interval_ms)
{
    if (pulse == NULL) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (interval_ms == 0U) {
        interval_ms = DAK_AETHER_PULSE_DEFAULT_INTERVAL_MS;
    }
    if (interval_ms < DAK_AETHER_PULSE_MIN_INTERVAL_MS ||
        interval_ms > DAK_AETHER_PULSE_MAX_INTERVAL_MS) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }

    (void)memset(pulse, 0, sizeof(*pulse));
    pulse->sample_interval_ms = interval_ms;
    pulse->initialized = 1U;
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_start(
    dak_aether_pulse *pulse, uint8_t explicit_user_opt_in)
{
    if (pulse == NULL || pulse->initialized == 0U ||
        explicit_user_opt_in > 1U) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (explicit_user_opt_in == 0U) {
        return DAK_AETHER_PULSE_CONSENT_REQUIRED;
    }
    if (pulse->collecting != 0U) {
        return DAK_AETHER_PULSE_ALREADY_RUNNING;
    }
    if (pulse->generation == UINT64_MAX) {
        return DAK_AETHER_PULSE_OVERFLOW;
    }

    clear_history(pulse);
    ++pulse->generation;
    pulse->collecting = 1U;
    pulse->user_opt_in = 1U;
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_stop(dak_aether_pulse *pulse)
{
    if (pulse == NULL || pulse->initialized == 0U) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (pulse->collecting == 0U) {
        return DAK_AETHER_PULSE_NOT_RUNNING;
    }
    if (pulse->generation == UINT64_MAX) {
        return DAK_AETHER_PULSE_OVERFLOW;
    }

    pulse->collecting = 0U;
    pulse->user_opt_in = 0U;
    ++pulse->generation;
    clear_history(pulse);
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_publish(
    dak_aether_pulse *pulse, const dak_aether_pulse_sample_v1 *sample)
{
    if (pulse == NULL || pulse->initialized == 0U || sample == NULL) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (pulse->collecting == 0U || pulse->user_opt_in == 0U) {
        return DAK_AETHER_PULSE_INVALID_STATE;
    }
    if (sample->session_generation != pulse->generation) {
        return DAK_AETHER_PULSE_INVALID_STATE;
    }
    if (!sample_valid(sample)) {
        return DAK_AETHER_PULSE_INVALID_SAMPLE;
    }
    if (pulse->has_observed_time != 0U &&
        sample->monotonic_ms < pulse->last_observed_monotonic_ms) {
        return DAK_AETHER_PULSE_TIME_NOT_MONOTONIC;
    }
    if (pulse->has_sample != 0U) {
        if (sample->sequence <= pulse->last_sequence) {
            return DAK_AETHER_PULSE_SEQUENCE_NOT_MONOTONIC;
        }
        if (sample->monotonic_ms <= pulse->last_sample_monotonic_ms) {
            return DAK_AETHER_PULSE_TIME_NOT_MONOTONIC;
        }
        if (sample->monotonic_ms - pulse->last_sample_monotonic_ms <
            pulse->sample_interval_ms) {
            return DAK_AETHER_PULSE_SAMPLE_TOO_SOON;
        }
    }

    pulse->history[pulse->head] = *sample;
    pulse->head = (pulse->head + 1U) % DAK_AETHER_PULSE_HISTORY_CAPACITY;
    if (pulse->count < DAK_AETHER_PULSE_HISTORY_CAPACITY) {
        ++pulse->count;
    }
    pulse->last_sequence = sample->sequence;
    pulse->last_sample_monotonic_ms = sample->monotonic_ms;
    pulse->last_observed_monotonic_ms = sample->monotonic_ms;
    pulse->has_sample = 1U;
    pulse->has_observed_time = 1U;
    expire_at(pulse, sample->monotonic_ms);
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_expire(
    dak_aether_pulse *pulse, uint64_t now_monotonic_ms)
{
    if (pulse == NULL || pulse->initialized == 0U) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (pulse->collecting == 0U) {
        return DAK_AETHER_PULSE_INVALID_STATE;
    }
    if (pulse->has_observed_time != 0U &&
        now_monotonic_ms < pulse->last_observed_monotonic_ms) {
        return DAK_AETHER_PULSE_TIME_NOT_MONOTONIC;
    }

    expire_at(pulse, now_monotonic_ms);
    pulse->last_observed_monotonic_ms = now_monotonic_ms;
    pulse->has_observed_time = 1U;
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_latest(
    const dak_aether_pulse *pulse, dak_aether_pulse_sample_v1 *out_sample)
{
    uint32_t index;
    if (pulse == NULL || pulse->initialized == 0U || out_sample == NULL) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (pulse->collecting == 0U) {
        return DAK_AETHER_PULSE_INVALID_STATE;
    }
    if (pulse->count == 0U) {
        return DAK_AETHER_PULSE_NOT_FOUND;
    }

    index = (pulse->head + DAK_AETHER_PULSE_HISTORY_CAPACITY - 1U) %
        DAK_AETHER_PULSE_HISTORY_CAPACITY;
    *out_sample = pulse->history[index];
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_history_at(
    const dak_aether_pulse *pulse, uint32_t oldest_offset,
    dak_aether_pulse_sample_v1 *out_sample)
{
    uint32_t index;
    if (pulse == NULL || pulse->initialized == 0U || out_sample == NULL) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }
    if (pulse->collecting == 0U) {
        return DAK_AETHER_PULSE_INVALID_STATE;
    }
    if (oldest_offset >= pulse->count) {
        return DAK_AETHER_PULSE_NOT_FOUND;
    }

    index = (oldest_index(pulse) + oldest_offset) %
        DAK_AETHER_PULSE_HISTORY_CAPACITY;
    *out_sample = pulse->history[index];
    return DAK_AETHER_PULSE_OK;
}

dak_aether_pulse_status dak_aether_pulse_get_state(
    const dak_aether_pulse *pulse, dak_aether_pulse_state_v1 *out_state)
{
    if (pulse == NULL || pulse->initialized == 0U || out_state == NULL) {
        return DAK_AETHER_PULSE_INVALID_ARGUMENT;
    }

    (void)memset(out_state, 0, sizeof(*out_state));
    out_state->struct_size = (uint32_t)sizeof(*out_state);
    out_state->version = DAK_AETHER_PULSE_ABI;
    out_state->sample_interval_ms = pulse->sample_interval_ms;
    out_state->retained_samples = pulse->count;
    out_state->generation = pulse->generation;
    out_state->last_sequence = pulse->last_sequence;
    out_state->last_sample_monotonic_ms = pulse->last_sample_monotonic_ms;
    out_state->collecting = pulse->collecting;
    out_state->user_opt_in = pulse->user_opt_in;
    return DAK_AETHER_PULSE_OK;
}

const char *dak_aether_pulse_status_name(dak_aether_pulse_status status)
{
    switch (status) {
    case DAK_AETHER_PULSE_OK: return "ok";
    case DAK_AETHER_PULSE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_AETHER_PULSE_INVALID_STATE: return "invalid-state";
    case DAK_AETHER_PULSE_CONSENT_REQUIRED: return "consent-required";
    case DAK_AETHER_PULSE_ALREADY_RUNNING: return "already-running";
    case DAK_AETHER_PULSE_NOT_RUNNING: return "not-running";
    case DAK_AETHER_PULSE_INVALID_SAMPLE: return "invalid-sample";
    case DAK_AETHER_PULSE_SEQUENCE_NOT_MONOTONIC: return "sequence-not-monotonic";
    case DAK_AETHER_PULSE_TIME_NOT_MONOTONIC: return "time-not-monotonic";
    case DAK_AETHER_PULSE_SAMPLE_TOO_SOON: return "sample-too-soon";
    case DAK_AETHER_PULSE_NOT_FOUND: return "not-found";
    case DAK_AETHER_PULSE_OVERFLOW: return "overflow";
    default: return "unknown";
    }
}
