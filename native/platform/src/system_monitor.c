#include "duck/system_monitor.h"

#include <string.h>

static uint32_t previous_slot(uint32_t slot)
{
    return slot == 0u ? DUCK_MONITOR_HISTORY_CAPACITY - 1u : slot - 1u;
}

static int sample_valid(const duck_monitor_sample *sample)
{
    return sample != NULL &&
        sample->cpu_busy_ticks <= sample->cpu_total_ticks &&
        sample->memory_used_bytes <= sample->memory_total_bytes &&
        sample->runnable_process_count <= sample->process_count;
}

duck_monitor_status duck_system_monitor_init(duck_system_monitor *monitor)
{
    if (monitor == NULL) {
        return DUCK_MONITOR_INVALID_ARGUMENT;
    }
    (void)memset(monitor, 0, sizeof(*monitor));
    monitor->initialized = 1u;
    return DUCK_MONITOR_OK;
}

duck_monitor_status duck_system_monitor_record(
    duck_system_monitor *monitor,
    const duck_monitor_sample *sample
)
{
    if (monitor == NULL || sample == NULL) {
        return DUCK_MONITOR_INVALID_ARGUMENT;
    }
    if (monitor->initialized == 0u) {
        return DUCK_MONITOR_NOT_INITIALIZED;
    }
    if (!sample_valid(sample)) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }
    if (monitor->sample_count != 0u) {
        const uint32_t latest_slot = previous_slot(monitor->next_slot);
        if (sample->timestamp_ms <= monitor->history[latest_slot].timestamp_ms) {
            return DUCK_MONITOR_TIME_NOT_MONOTONIC;
        }
    }

    monitor->history[monitor->next_slot] = *sample;
    monitor->next_slot = (monitor->next_slot + 1u) %
        DUCK_MONITOR_HISTORY_CAPACITY;
    if (monitor->sample_count < DUCK_MONITOR_HISTORY_CAPACITY) {
        ++monitor->sample_count;
    }
    return DUCK_MONITOR_OK;
}

duck_monitor_status duck_system_monitor_recent(
    const duck_system_monitor *monitor,
    size_t newest_offset,
    duck_monitor_sample *out_sample
)
{
    uint32_t slot;
    size_t index;

    if (monitor == NULL || out_sample == NULL) {
        return DUCK_MONITOR_INVALID_ARGUMENT;
    }
    if (monitor->initialized == 0u) {
        return DUCK_MONITOR_NOT_INITIALIZED;
    }
    if (newest_offset >= monitor->sample_count) {
        return DUCK_MONITOR_HISTORY_EMPTY;
    }

    slot = previous_slot(monitor->next_slot);
    for (index = 0u; index < newest_offset; ++index) {
        slot = previous_slot(slot);
    }
    *out_sample = monitor->history[slot];
    return DUCK_MONITOR_OK;
}

duck_monitor_status duck_system_monitor_cpu_permille(
    const duck_monitor_sample *older,
    const duck_monitor_sample *newer,
    uint16_t *out_permille
)
{
    uint64_t total_delta;
    uint64_t busy_delta;
    uint64_t scaled;

    if (older == NULL || newer == NULL || out_permille == NULL) {
        return DUCK_MONITOR_INVALID_ARGUMENT;
    }
    if (newer->cpu_total_ticks < older->cpu_total_ticks ||
        newer->cpu_busy_ticks < older->cpu_busy_ticks) {
        return DUCK_MONITOR_COUNTER_ROLLBACK;
    }
    total_delta = newer->cpu_total_ticks - older->cpu_total_ticks;
    busy_delta = newer->cpu_busy_ticks - older->cpu_busy_ticks;
    if (total_delta == 0u || busy_delta > total_delta) {
        return DUCK_MONITOR_INSUFFICIENT_DELTA;
    }
    if (busy_delta > UINT64_MAX / UINT64_C(1000)) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }

    scaled = (busy_delta * UINT64_C(1000)) / total_delta;
    if (scaled > UINT64_C(1000)) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }
    *out_permille = (uint16_t)scaled;
    return DUCK_MONITOR_OK;
}

duck_monitor_status duck_system_monitor_memory_permille(
    const duck_monitor_sample *sample,
    uint16_t *out_permille
)
{
    uint64_t scaled;

    if (sample == NULL || out_permille == NULL) {
        return DUCK_MONITOR_INVALID_ARGUMENT;
    }
    if (!sample_valid(sample) || sample->memory_total_bytes == 0u) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }

    if (sample->memory_used_bytes > UINT64_MAX / UINT64_C(1000)) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }
    scaled = (sample->memory_used_bytes * UINT64_C(1000)) /
        sample->memory_total_bytes;
    if (scaled > UINT64_C(1000)) {
        return DUCK_MONITOR_INVALID_SAMPLE;
    }
    *out_permille = (uint16_t)scaled;
    return DUCK_MONITOR_OK;
}

const char *duck_monitor_status_name(duck_monitor_status status)
{
    switch (status) {
        case DUCK_MONITOR_OK: return "ok";
        case DUCK_MONITOR_INVALID_ARGUMENT: return "invalid-argument";
        case DUCK_MONITOR_NOT_INITIALIZED: return "not-initialized";
        case DUCK_MONITOR_INVALID_SAMPLE: return "invalid-sample";
        case DUCK_MONITOR_TIME_NOT_MONOTONIC: return "time-not-monotonic";
        case DUCK_MONITOR_HISTORY_EMPTY: return "history-empty";
        case DUCK_MONITOR_INSUFFICIENT_DELTA: return "insufficient-delta";
        case DUCK_MONITOR_COUNTER_ROLLBACK: return "counter-rollback";
        default: return "unknown-status";
    }
}
