#include "observation_frame.h"

#include <math.h>
#include <string.h>

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int text_valid(const char *value, size_t capacity) {
    const size_t length = bounded_length(value, capacity);
    size_t index;
    if (value == NULL || length == 0u || length >= capacity) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u || ch == 0x7fu) return 0;
    }
    return 1;
}

static int sha256_valid(const char *value) {
    size_t index;
    if (bounded_length(value, 65u) != 64u) return 0;
    for (index = 0u; index < 64u; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return 0;
    }
    return 1;
}

static int utc_timestamp_valid(const char *value, size_t capacity) {
    size_t index;
    if (bounded_length(value, capacity) != 20u || value[4] != '-' ||
        value[7] != '-' || value[10] != 'T' || value[13] != ':' ||
        value[16] != ':' || value[19] != 'Z') return 0;
    for (index = 0u; index < 19u; ++index) {
        if (index == 4u || index == 7u || index == 10u ||
            index == 13u || index == 16u) continue;
        if (value[index] < '0' || value[index] > '9') return 0;
    }
    return 1;
}

static int enum_valid(const pl_observation_frame *frame) {
    const pl_observation_clock *clock = &frame->clock;
    if (frame->source_mode != PL_OBS_SOURCE_READ_ONLY) return 0;
    if (clock->domain < PL_OBS_CLOCK_UTC || clock->domain > PL_OBS_CLOCK_EXTERNAL) return 0;
    if (clock->sync_state < PL_OBS_SYNC_SYNCHRONIZED ||
        clock->sync_state > PL_OBS_SYNC_UNKNOWN) return 0;
    if (clock->has_estimated_drift > 1u) return 0;
    if (clock->has_estimated_drift != 0u && !isfinite(clock->estimated_drift_ppm)) return 0;
    return 1;
}

static int measurement_valid(const pl_observation_measurement *measurement) {
    if (!text_valid(measurement->channel_id, sizeof measurement->channel_id) ||
        !text_valid(measurement->quantity_id, sizeof measurement->quantity_id) ||
        !text_valid(measurement->unit_ucum, sizeof measurement->unit_ucum)) return 0;

    if (measurement->quality < PL_OBS_VALUE_VALID ||
        measurement->quality > PL_OBS_VALUE_UNAVAILABLE) return 0;
    if (measurement->uncertainty_kind < PL_OBS_UNCERTAINTY_STANDARD ||
        measurement->uncertainty_kind > PL_OBS_UNCERTAINTY_UNKNOWN) return 0;

    if (measurement->has_value > 1u) return 0;
    if (measurement->quality == PL_OBS_VALUE_UNAVAILABLE && measurement->has_value != 0u) return 0;
    if (measurement->quality != PL_OBS_VALUE_UNAVAILABLE && measurement->has_value != 1u) return 0;

    if (measurement->has_value != 0u && !isfinite(measurement->value)) return 0;

    switch (measurement->uncertainty_kind) {
        case PL_OBS_UNCERTAINTY_STANDARD:
        case PL_OBS_UNCERTAINTY_EXPANDED:
            return isfinite(measurement->uncertainty) && measurement->uncertainty >= 0.0;
        case PL_OBS_UNCERTAINTY_INTERVAL:
            return isfinite(measurement->lower_bound) &&
                   isfinite(measurement->upper_bound) &&
                   measurement->lower_bound <= measurement->upper_bound;
        case PL_OBS_UNCERTAINTY_UNKNOWN:
            return 1;
        default:
            return 0;
    }
}

pl_observation_status pl_observation_frame_v1_validate(const pl_observation_frame *frame) {
    size_t index;
    size_t other;

    if (frame == NULL || frame->schema_version != PL_OBSERVATION_FRAME_V1 ||
        !text_valid(frame->frame_id, sizeof frame->frame_id) ||
        !utc_timestamp_valid(frame->captured_at_utc, sizeof frame->captured_at_utc) ||
        !text_valid(frame->adapter_id, sizeof frame->adapter_id) ||
        !text_valid(frame->device_id, sizeof frame->device_id) ||
        !enum_valid(frame) || frame->clock.observed_at_ns == 0u ||
        !sha256_valid(frame->payload_sha256)) {
        return PL_OBSERVATION_INVALID;
    }

    if (frame->measurement_count == 0u ||
        frame->measurement_count > PL_OBSERVATION_MAX_CHANNELS ||
        frame->payload_bytes > PL_OBSERVATION_MAX_FRAME_BYTES ||
        frame->deadline_ms == 0u ||
        frame->deadline_ms > PL_OBSERVATION_MAX_DEADLINE_MS) {
        return PL_OBSERVATION_LIMIT;
    }

    if (frame->clock.sync_state == PL_OBS_SYNC_UNKNOWN &&
        frame->clock.uncertainty_ns == 0u) {
        return PL_OBSERVATION_INVALID;
    }

    for (index = 0u; index < frame->measurement_count; ++index) {
        const pl_observation_measurement *measurement = &frame->measurements[index];
        if (!measurement_valid(measurement)) return PL_OBSERVATION_INVALID;

        for (other = 0u; other < index; ++other) {
            if (strcmp(measurement->channel_id, frame->measurements[other].channel_id) == 0) {
                return PL_OBSERVATION_CONFLICT;
            }
        }
    }

    return PL_OBSERVATION_OK;
}

const char *pl_observation_status_name(pl_observation_status status) {
    switch (status) {
        case PL_OBSERVATION_OK: return "ok";
        case PL_OBSERVATION_INVALID: return "invalid";
        case PL_OBSERVATION_LIMIT: return "limit";
        case PL_OBSERVATION_CONFLICT: return "conflict";
        default: return "unknown";
    }
}
