#include "dak/system/pulse_history.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define DAK_SYSTEM_PULSE_HISTORY_KNOWN_FLAGS ( \
    DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE | \
    DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE | \
    DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED | \
    DAK_SYSTEM_PULSE_FLAG_LAYER_NOT_TARGET_TESTED | \
    DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED | \
    DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA)

static bool snapshot_valid(const dak_system_pulse_snapshot_v1 *snapshot)
{
    uint64_t service_state_total;

    if (snapshot == NULL ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->version != DAK_SYSTEM_PULSE_ABI_VERSION ||
        snapshot->health > (uint32_t)DAK_SYSTEM_PULSE_BLOCKED ||
        (snapshot->flags & ~(uint32_t)DAK_SYSTEM_PULSE_HISTORY_KNOWN_FLAGS) != 0u ||
        snapshot->services_seen > DAK_SYSTEM_PULSE_MAX_SERVICES ||
        snapshot->layers_seen > DAK_SYSTEM_PULSE_MAX_LAYERS ||
        snapshot->services_stale > snapshot->services_seen ||
        snapshot->required_services_unavailable > snapshot->services_seen ||
        snapshot->layers_integrated > snapshot->layers_seen ||
        snapshot->layers_target_tested > snapshot->layers_integrated ||
        snapshot->layers_hardware_qualified > snapshot->layers_target_tested ||
        snapshot->required_layers_unintegrated > snapshot->layers_seen) {
        return false;
    }

    service_state_total = (uint64_t)snapshot->services_online +
        (uint64_t)snapshot->services_transitioning +
        (uint64_t)snapshot->services_stopped +
        (uint64_t)snapshot->services_failed +
        (uint64_t)snapshot->services_quarantined;

    return service_state_total == (uint64_t)snapshot->services_seen;
}

static uint64_t saturating_increment_u64(uint64_t value)
{
    return value == UINT64_MAX ? UINT64_MAX : value + UINT64_C(1);
}

bool dak_system_pulse_history_validate(
    const dak_system_pulse_history_v1 *history
)
{
    uint32_t oldest_index;
    uint32_t index;
    uint64_t previous_ticks = 0u;
    bool has_previous = false;

    if (history == NULL ||
        history->struct_size != (uint32_t)sizeof(*history) ||
        history->version != DAK_SYSTEM_PULSE_HISTORY_ABI_VERSION ||
        history->capacity == 0u ||
        history->capacity > DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES ||
        history->count > history->capacity ||
        history->next_write >= history->capacity ||
        history->reserved != 0u) {
        return false;
    }

    if (history->count == 0u) {
        return history->next_write == 0u &&
            history->last_observed_ticks == 0u &&
            history->dropped_count == 0u;
    }

    if (history->count < history->capacity &&
        (history->next_write != history->count ||
            history->dropped_count != 0u)) {
        return false;
    }

    oldest_index = history->count < history->capacity ? 0u :
        history->next_write;

    for (index = 0u; index < history->count; ++index) {
        uint32_t sample_index =
            (oldest_index + index) % history->capacity;
        const dak_system_pulse_snapshot_v1 *sample =
            &history->samples[sample_index];

        if (!snapshot_valid(sample)) {
            return false;
        }
        if (has_previous && sample->observed_ticks <= previous_ticks) {
            return false;
        }

        previous_ticks = sample->observed_ticks;
        has_previous = true;
    }

    return previous_ticks == history->last_observed_ticks;
}

dak_system_pulse_history_status dak_system_pulse_history_init(
    dak_system_pulse_history_v1 *history,
    uint32_t capacity
)
{
    if (history == NULL || capacity == 0u ||
        capacity > DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT;
    }

    (void)memset(history, 0, sizeof(*history));
    history->struct_size = (uint32_t)sizeof(*history);
    history->version = DAK_SYSTEM_PULSE_HISTORY_ABI_VERSION;
    history->capacity = capacity;
    return DAK_SYSTEM_PULSE_HISTORY_OK;
}

dak_system_pulse_history_status dak_system_pulse_history_append(
    dak_system_pulse_history_v1 *history,
    const dak_system_pulse_snapshot_v1 *snapshot
)
{
    if (history == NULL || snapshot == NULL) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (!dak_system_pulse_history_validate(history)) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_STATE;
    }
    if (!snapshot_valid(snapshot)) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (history->count > 0u &&
        snapshot->observed_ticks <= history->last_observed_ticks) {
        return DAK_SYSTEM_PULSE_HISTORY_TIME_REGRESSION;
    }

    history->samples[history->next_write] = *snapshot;
    history->next_write = (history->next_write + 1u) % history->capacity;

    if (history->count < history->capacity) {
        ++history->count;
    } else {
        history->dropped_count =
            saturating_increment_u64(history->dropped_count);
    }

    history->last_observed_ticks = snapshot->observed_ticks;
    return DAK_SYSTEM_PULSE_HISTORY_OK;
}

dak_system_pulse_history_status dak_system_pulse_history_read(
    const dak_system_pulse_history_v1 *history,
    uint32_t newest_offset,
    dak_system_pulse_snapshot_v1 *snapshot
)
{
    uint32_t newest_index;
    uint32_t sample_index;

    if (history == NULL || snapshot == NULL) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (!dak_system_pulse_history_validate(history)) {
        return DAK_SYSTEM_PULSE_HISTORY_INVALID_STATE;
    }
    if (newest_offset >= history->count) {
        return DAK_SYSTEM_PULSE_HISTORY_OUT_OF_RANGE;
    }

    newest_index = (history->next_write + history->capacity - 1u) %
        history->capacity;
    sample_index = (newest_index + history->capacity - newest_offset) %
        history->capacity;
    *snapshot = history->samples[sample_index];
    return DAK_SYSTEM_PULSE_HISTORY_OK;
}
