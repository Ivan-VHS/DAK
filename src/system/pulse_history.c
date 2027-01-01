#include "dak/system/pulse_history.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static bool status_valid(uint32_t status)
{
    return status <= (uint32_t)DAK_PULSE_STATUS_CRITICAL;
}

static bool snapshot_valid(const dak_pulse_snapshot_v1 *snapshot)
{
    uint32_t index;
    uint32_t other;
    uint64_t metric_status_total;
    uint64_t service_status_total;
    bool max_metric_seen;

    if (snapshot == NULL ||
        snapshot->abi_version != DAK_PULSE_ABI_VERSION ||
        snapshot->struct_size != (uint32_t)sizeof(*snapshot) ||
        snapshot->captured_at_ms == 0U ||
        !status_valid(snapshot->overall_status) ||
        snapshot->metric_count > DAK_PULSE_MAX_METRICS ||
        snapshot->service_count > DAK_PULSE_MAX_SERVICES ||
        snapshot->max_metric_permille > DAK_PULSE_USAGE_MAX ||
        snapshot->max_metric_id > (uint32_t)DAK_PULSE_METRIC_SWAP_PRESSURE) {
        return false;
    }

    metric_status_total = (uint64_t)snapshot->nominal_metric_count +
        (uint64_t)snapshot->warning_metric_count +
        (uint64_t)snapshot->critical_metric_count +
        (uint64_t)snapshot->stale_metric_count;
    service_status_total = (uint64_t)snapshot->running_service_count +
        (uint64_t)snapshot->degraded_service_count +
        (uint64_t)snapshot->stopped_service_count +
        (uint64_t)snapshot->stale_service_count;

    if (metric_status_total != (uint64_t)snapshot->metric_count ||
        service_status_total != (uint64_t)snapshot->service_count ||
        (snapshot->max_metric_id == 0U &&
            snapshot->max_metric_permille != 0U)) {
        return false;
    }

    max_metric_seen = snapshot->max_metric_id == 0U;

    for (index = 0U; index < snapshot->metric_count; ++index) {
        const dak_pulse_metric_view_v1 *metric = &snapshot->metrics[index];

        if (metric->metric_id < (uint32_t)DAK_PULSE_METRIC_CPU_LOAD ||
            metric->metric_id > (uint32_t)DAK_PULSE_METRIC_SWAP_PRESSURE ||
            !status_valid(metric->status) ||
            metric->value_permille > DAK_PULSE_USAGE_MAX) {
            return false;
        }

        if (metric->metric_id == snapshot->max_metric_id &&
            metric->status != (uint32_t)DAK_PULSE_STATUS_UNKNOWN) {
            if (metric->value_permille != snapshot->max_metric_permille) {
                return false;
            }
            max_metric_seen = true;
        }

        for (other = index + 1U; other < snapshot->metric_count; ++other) {
            if (metric->metric_id == snapshot->metrics[other].metric_id) {
                return false;
            }
        }
    }

    if (!max_metric_seen) {
        return false;
    }

    for (index = 0U; index < snapshot->service_count; ++index) {
        const dak_pulse_service_view_v1 *service = &snapshot->services[index];

        if (service->service_id == 0U ||
            service->service_state < (uint32_t)DAK_PULSE_SERVICE_RUNNING ||
            service->service_state > (uint32_t)DAK_PULSE_SERVICE_STOPPED ||
            !status_valid(service->status)) {
            return false;
        }

        for (other = index + 1U; other < snapshot->service_count; ++other) {
            if (service->service_id == snapshot->services[other].service_id) {
                return false;
            }
        }
    }

    return true;
}

bool dak_pulse_history_validate(const dak_pulse_history_v1 *history)
{
    if (history == NULL ||
        history->abi_version != DAK_PULSE_HISTORY_ABI_VERSION ||
        history->capacity == 0U ||
        history->capacity > DAK_PULSE_HISTORY_MAX_SAMPLES ||
        history->count > history->capacity ||
        history->next_write >= history->capacity) {
        return false;
    }

    if (history->count == 0U) {
        return history->next_write == 0U &&
            history->last_captured_at_ms == 0U &&
            history->dropped_count == 0U;
    }

    if (history->last_captured_at_ms == 0U) {
        return false;
    }

    if (history->count < history->capacity) {
        return history->next_write == history->count &&
            history->dropped_count == 0U;
    }

    return history->samples[(history->next_write + history->capacity - 1U) %
        history->capacity].captured_at_ms == history->last_captured_at_ms;
}

dak_pulse_history_result_v1 dak_pulse_history_init(
    dak_pulse_history_v1 *history,
    uint32_t capacity
)
{
    if (history == NULL || capacity == 0U ||
        capacity > DAK_PULSE_HISTORY_MAX_SAMPLES) {
        return DAK_PULSE_HISTORY_INVALID_ARGUMENT;
    }

    (void)memset(history, 0, sizeof(*history));
    history->abi_version = DAK_PULSE_HISTORY_ABI_VERSION;
    history->capacity = capacity;
    return DAK_PULSE_HISTORY_OK;
}

static void make_history_sample(
    const dak_pulse_snapshot_v1 *snapshot,
    dak_pulse_history_sample_v1 *sample
)
{
    uint32_t index;

    (void)memset(sample, 0, sizeof(*sample));
    sample->captured_at_ms = snapshot->captured_at_ms;
    sample->overall_status = snapshot->overall_status;
    sample->restart_total = snapshot->restart_total;
    sample->running_service_count = snapshot->running_service_count;
    sample->degraded_service_count = snapshot->degraded_service_count;
    sample->stopped_service_count = snapshot->stopped_service_count;
    sample->stale_service_count = snapshot->stale_service_count;
    sample->max_metric_id = snapshot->max_metric_id;
    sample->max_metric_permille = snapshot->max_metric_permille;

    for (index = 0U; index < snapshot->metric_count; ++index) {
        const dak_pulse_metric_view_v1 *metric = &snapshot->metrics[index];
        uint32_t slot = metric->metric_id - 1U;

        sample->metric_mask = (uint8_t)(sample->metric_mask |
            (uint8_t)(UINT8_C(1) << slot));
        sample->metric_status[slot] = (uint8_t)metric->status;
        sample->metric_value_permille[slot] = metric->value_permille;
    }
}

static uint64_t saturating_increment_u64(uint64_t value)
{
    return value == UINT64_MAX ? UINT64_MAX : value + UINT64_C(1);
}

dak_pulse_history_result_v1 dak_pulse_history_append(
    dak_pulse_history_v1 *history,
    const dak_pulse_snapshot_v1 *snapshot
)
{
    dak_pulse_history_sample_v1 sample;

    if (history == NULL || snapshot == NULL) {
        return DAK_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (!dak_pulse_history_validate(history)) {
        return DAK_PULSE_HISTORY_INVALID_STATE;
    }
    if (!snapshot_valid(snapshot)) {
        return DAK_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (history->count > 0U &&
        snapshot->captured_at_ms <= history->last_captured_at_ms) {
        return DAK_PULSE_HISTORY_TIME_REGRESSION;
    }

    make_history_sample(snapshot, &sample);
    history->samples[history->next_write] = sample;
    history->next_write = (history->next_write + 1U) % history->capacity;

    if (history->count < history->capacity) {
        history->count += 1U;
    } else {
        history->dropped_count = saturating_increment_u64(history->dropped_count);
    }

    history->last_captured_at_ms = snapshot->captured_at_ms;
    return DAK_PULSE_HISTORY_OK;
}

dak_pulse_history_result_v1 dak_pulse_history_read(
    const dak_pulse_history_v1 *history,
    uint32_t newest_offset,
    dak_pulse_history_sample_v1 *sample
)
{
    uint32_t newest_index;
    uint32_t sample_index;

    if (history == NULL || sample == NULL) {
        return DAK_PULSE_HISTORY_INVALID_ARGUMENT;
    }
    if (!dak_pulse_history_validate(history)) {
        return DAK_PULSE_HISTORY_INVALID_STATE;
    }
    if (newest_offset >= history->count) {
        return DAK_PULSE_HISTORY_OUT_OF_RANGE;
    }

    newest_index = (history->next_write + history->capacity - 1U) %
        history->capacity;
    sample_index = (newest_index + history->capacity - newest_offset) %
        history->capacity;
    *sample = history->samples[sample_index];
    return DAK_PULSE_HISTORY_OK;
}
