#include "dak/system/pulse.h"

#include <string.h>

static bool metric_id_valid(uint32_t metric_id)
{
    return metric_id >= (uint32_t)DAK_PULSE_METRIC_CPU_LOAD &&
        metric_id <= (uint32_t)DAK_PULSE_METRIC_SWAP_PRESSURE;
}

static bool service_state_valid(uint32_t service_state)
{
    return service_state >= (uint32_t)DAK_PULSE_SERVICE_RUNNING &&
        service_state <= (uint32_t)DAK_PULSE_SERVICE_STOPPED;
}

static size_t metric_find(const dak_pulse_state_v1 *state, uint32_t metric_id)
{
    size_t index;

    for (index = 0U; index < (size_t)state->metric_count; ++index) {
        if (state->metrics[index].metric_id == metric_id) {
            return index;
        }
    }
    return (size_t)DAK_PULSE_MAX_METRICS;
}

static size_t service_find(const dak_pulse_state_v1 *state, uint32_t service_id)
{
    size_t index;

    for (index = 0U; index < (size_t)state->service_count; ++index) {
        if (state->services[index].service_id == service_id) {
            return index;
        }
    }
    return (size_t)DAK_PULSE_MAX_SERVICES;
}

bool dak_pulse_state_validate(const dak_pulse_state_v1 *state)
{
    size_t index;
    size_t other;

    if (state == NULL ||
        state->abi_version != DAK_PULSE_ABI_VERSION ||
        state->struct_size != (uint32_t)sizeof(*state) ||
        state->stale_after_ms == 0U ||
        state->metric_count > DAK_PULSE_MAX_METRICS ||
        state->service_count > DAK_PULSE_MAX_SERVICES) {
        return false;
    }

    for (index = 0U; index < (size_t)state->metric_count; ++index) {
        const dak_pulse_metric_sample_v1 *sample = &state->metrics[index];
        if (!metric_id_valid(sample->metric_id) ||
            sample->value_permille > DAK_PULSE_USAGE_MAX ||
            sample->warning_permille >= sample->critical_permille ||
            sample->critical_permille > DAK_PULSE_USAGE_MAX ||
            sample->observed_at_ms == 0U) {
            return false;
        }
        for (other = index + 1U; other < (size_t)state->metric_count; ++other) {
            if (sample->metric_id == state->metrics[other].metric_id) {
                return false;
            }
        }
    }

    for (index = 0U; index < (size_t)state->service_count; ++index) {
        const dak_pulse_service_sample_v1 *sample = &state->services[index];
        if (sample->service_id == 0U ||
            !service_state_valid(sample->state) ||
            sample->heartbeat_at_ms == 0U) {
            return false;
        }
        for (other = index + 1U; other < (size_t)state->service_count; ++other) {
            if (sample->service_id == state->services[other].service_id) {
                return false;
            }
        }
    }

    return true;
}

dak_pulse_result_v1 dak_pulse_init(
    dak_pulse_state_v1 *state,
    uint64_t stale_after_ms
)
{
    if (state == NULL || stale_after_ms == 0U) {
        return DAK_PULSE_INVALID_ARGUMENT;
    }

    (void)memset(state, 0, sizeof(*state));
    state->abi_version = DAK_PULSE_ABI_VERSION;
    state->struct_size = (uint32_t)sizeof(*state);
    state->stale_after_ms = stale_after_ms;
    return DAK_PULSE_OK;
}

dak_pulse_result_v1 dak_pulse_record_metric(
    dak_pulse_state_v1 *state,
    uint32_t metric_id,
    uint16_t value_permille,
    uint16_t warning_permille,
    uint16_t critical_permille,
    uint64_t observed_at_ms
)
{
    size_t index;
    dak_pulse_metric_sample_v1 *sample;

    if (!dak_pulse_state_validate(state)) {
        return DAK_PULSE_INVALID_STATE;
    }
    if (!metric_id_valid(metric_id) || observed_at_ms == 0U ||
        warning_permille >= critical_permille ||
        critical_permille > DAK_PULSE_USAGE_MAX) {
        return DAK_PULSE_INVALID_ARGUMENT;
    }
    if (value_permille > DAK_PULSE_USAGE_MAX) {
        return DAK_PULSE_OUT_OF_RANGE;
    }

    index = metric_find(state, metric_id);
    if (index == (size_t)DAK_PULSE_MAX_METRICS) {
        if (state->metric_count >= DAK_PULSE_MAX_METRICS) {
            return DAK_PULSE_CAPACITY;
        }
        index = (size_t)state->metric_count;
        state->metric_count += 1U;
    } else if (observed_at_ms < state->metrics[index].observed_at_ms) {
        return DAK_PULSE_TIME_REGRESSION;
    }

    sample = &state->metrics[index];
    sample->metric_id = metric_id;
    sample->value_permille = value_permille;
    sample->warning_permille = warning_permille;
    sample->critical_permille = critical_permille;
    sample->reserved = 0U;
    sample->observed_at_ms = observed_at_ms;
    return DAK_PULSE_OK;
}

dak_pulse_result_v1 dak_pulse_record_service(
    dak_pulse_state_v1 *state,
    uint32_t service_id,
    dak_pulse_service_state_v1 service_state,
    uint32_t restart_count,
    uint64_t heartbeat_at_ms
)
{
    size_t index;
    dak_pulse_service_sample_v1 *sample;

    if (!dak_pulse_state_validate(state)) {
        return DAK_PULSE_INVALID_STATE;
    }
    if (service_id == 0U || !service_state_valid((uint32_t)service_state) ||
        heartbeat_at_ms == 0U) {
        return DAK_PULSE_INVALID_ARGUMENT;
    }

    index = service_find(state, service_id);
    if (index == (size_t)DAK_PULSE_MAX_SERVICES) {
        if (state->service_count >= DAK_PULSE_MAX_SERVICES) {
            return DAK_PULSE_CAPACITY;
        }
        index = (size_t)state->service_count;
        state->service_count += 1U;
    } else if (heartbeat_at_ms < state->services[index].heartbeat_at_ms) {
        return DAK_PULSE_TIME_REGRESSION;
    }

    sample = &state->services[index];
    sample->service_id = service_id;
    sample->state = (uint32_t)service_state;
    sample->restart_count = restart_count;
    sample->reserved = 0U;
    sample->heartbeat_at_ms = heartbeat_at_ms;
    return DAK_PULSE_OK;
}

static uint32_t metric_status(
    const dak_pulse_metric_sample_v1 *sample,
    uint64_t age_ms,
    uint64_t stale_after_ms
)
{
    if (age_ms > stale_after_ms) {
        return (uint32_t)DAK_PULSE_STATUS_UNKNOWN;
    }
    if (sample->value_permille >= sample->critical_permille) {
        return (uint32_t)DAK_PULSE_STATUS_CRITICAL;
    }
    if (sample->value_permille >= sample->warning_permille) {
        return (uint32_t)DAK_PULSE_STATUS_WARNING;
    }
    return (uint32_t)DAK_PULSE_STATUS_NOMINAL;
}

static uint32_t service_status(
    const dak_pulse_service_sample_v1 *sample,
    uint64_t age_ms,
    uint64_t stale_after_ms
)
{
    if (sample->state == (uint32_t)DAK_PULSE_SERVICE_STOPPED) {
        return (uint32_t)DAK_PULSE_STATUS_CRITICAL;
    }
    if (age_ms > stale_after_ms) {
        return (uint32_t)DAK_PULSE_STATUS_UNKNOWN;
    }
    if (sample->state == (uint32_t)DAK_PULSE_SERVICE_DEGRADED) {
        return (uint32_t)DAK_PULSE_STATUS_WARNING;
    }
    return (uint32_t)DAK_PULSE_STATUS_NOMINAL;
}

static void note_status(
    uint32_t status,
    bool *has_known,
    bool *has_unknown,
    uint32_t *worst_known
)
{
    if (status == (uint32_t)DAK_PULSE_STATUS_UNKNOWN) {
        *has_unknown = true;
        return;
    }
    *has_known = true;
    if (status > *worst_known) {
        *worst_known = status;
    }
}

static uint32_t saturating_add_u32(uint32_t left, uint32_t right)
{
    if (UINT32_MAX - left < right) {
        return UINT32_MAX;
    }
    return left + right;
}

dak_pulse_result_v1 dak_pulse_make_snapshot(
    const dak_pulse_state_v1 *state,
    uint64_t now_ms,
    dak_pulse_snapshot_v1 *snapshot
)
{
    size_t index;
    bool has_known = false;
    bool has_unknown = false;
    uint32_t worst_known = (uint32_t)DAK_PULSE_STATUS_NOMINAL;

    if (snapshot == NULL || now_ms == 0U) {
        return DAK_PULSE_INVALID_ARGUMENT;
    }
    if (!dak_pulse_state_validate(state)) {
        return DAK_PULSE_INVALID_STATE;
    }

    (void)memset(snapshot, 0, sizeof(*snapshot));
    snapshot->abi_version = DAK_PULSE_ABI_VERSION;
    snapshot->struct_size = (uint32_t)sizeof(*snapshot);
    snapshot->captured_at_ms = now_ms;
    snapshot->metric_count = state->metric_count;
    snapshot->service_count = state->service_count;

    for (index = 0U; index < (size_t)state->metric_count; ++index) {
        if (state->metrics[index].observed_at_ms > now_ms) {
            return DAK_PULSE_TIME_REGRESSION;
        }
    }
    for (index = 0U; index < (size_t)state->service_count; ++index) {
        if (state->services[index].heartbeat_at_ms > now_ms) {
            return DAK_PULSE_TIME_REGRESSION;
        }
    }

    for (index = 0U; index < (size_t)state->metric_count; ++index) {
        const dak_pulse_metric_sample_v1 *sample = &state->metrics[index];
        dak_pulse_metric_view_v1 *view = &snapshot->metrics[index];
        uint64_t age_ms;
        uint32_t status;

        age_ms = now_ms - sample->observed_at_ms;
        status = metric_status(sample, age_ms, state->stale_after_ms);
        view->metric_id = sample->metric_id;
        view->status = status;
        view->value_permille = sample->value_permille;
        view->observed_at_ms = sample->observed_at_ms;
        view->age_ms = age_ms;

        note_status(status, &has_known, &has_unknown, &worst_known);
        if (status == (uint32_t)DAK_PULSE_STATUS_UNKNOWN) {
            snapshot->stale_metric_count += 1U;
        } else {
            if (sample->value_permille > snapshot->max_metric_permille ||
                snapshot->max_metric_id == 0U) {
                snapshot->max_metric_permille = sample->value_permille;
                snapshot->max_metric_id = sample->metric_id;
            }
            if (status == (uint32_t)DAK_PULSE_STATUS_NOMINAL) {
                snapshot->nominal_metric_count += 1U;
            } else if (status == (uint32_t)DAK_PULSE_STATUS_WARNING) {
                snapshot->warning_metric_count += 1U;
            } else if (status == (uint32_t)DAK_PULSE_STATUS_CRITICAL) {
                snapshot->critical_metric_count += 1U;
            }
        }
    }

    for (index = 0U; index < (size_t)state->service_count; ++index) {
        const dak_pulse_service_sample_v1 *sample = &state->services[index];
        dak_pulse_service_view_v1 *view = &snapshot->services[index];
        uint64_t age_ms;
        uint32_t status;

        age_ms = now_ms - sample->heartbeat_at_ms;
        status = service_status(sample, age_ms, state->stale_after_ms);
        view->service_id = sample->service_id;
        view->service_state = sample->state;
        view->status = status;
        view->restart_count = sample->restart_count;
        view->heartbeat_at_ms = sample->heartbeat_at_ms;
        view->age_ms = age_ms;

        note_status(status, &has_known, &has_unknown, &worst_known);
        snapshot->restart_total = saturating_add_u32(
            snapshot->restart_total,
            sample->restart_count
        );
        if (status == (uint32_t)DAK_PULSE_STATUS_UNKNOWN) {
            snapshot->stale_service_count += 1U;
        } else if (sample->state == (uint32_t)DAK_PULSE_SERVICE_STOPPED) {
            snapshot->stopped_service_count += 1U;
        } else if (sample->state == (uint32_t)DAK_PULSE_SERVICE_DEGRADED) {
            snapshot->degraded_service_count += 1U;
        } else {
            snapshot->running_service_count += 1U;
        }
    }

    if (worst_known > (uint32_t)DAK_PULSE_STATUS_NOMINAL) {
        snapshot->overall_status = worst_known;
    } else if (has_unknown || !has_known) {
        snapshot->overall_status = (uint32_t)DAK_PULSE_STATUS_UNKNOWN;
    } else {
        snapshot->overall_status = (uint32_t)DAK_PULSE_STATUS_NOMINAL;
    }

    return DAK_PULSE_OK;
}

const char *dak_pulse_metric_name(uint32_t metric_id)
{
    switch (metric_id) {
    case DAK_PULSE_METRIC_CPU_LOAD: return "cpu-load";
    case DAK_PULSE_METRIC_MEMORY_PRESSURE: return "memory-pressure";
    case DAK_PULSE_METRIC_STORAGE_PRESSURE: return "storage-pressure";
    case DAK_PULSE_METRIC_SWAP_PRESSURE: return "swap-pressure";
    default: return "unknown";
    }
}

const char *dak_pulse_status_name(uint32_t status)
{
    switch (status) {
    case DAK_PULSE_STATUS_NOMINAL: return "nominal";
    case DAK_PULSE_STATUS_WARNING: return "warning";
    case DAK_PULSE_STATUS_CRITICAL: return "critical";
    case DAK_PULSE_STATUS_UNKNOWN: return "unknown";
    default: return "unknown";
    }
}

const char *dak_pulse_service_state_name(uint32_t service_state)
{
    switch (service_state) {
    case DAK_PULSE_SERVICE_RUNNING: return "running";
    case DAK_PULSE_SERVICE_DEGRADED: return "degraded";
    case DAK_PULSE_SERVICE_STOPPED: return "stopped";
    default: return "unknown";
    }
}
