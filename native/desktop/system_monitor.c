#include "dak/desktop/system_monitor.h"

#include <string.h>

static bool reserved_words_zero(const uint32_t *words, size_t count)
{
    for (size_t i = 0u; i < count; ++i) {
        if (words[i] != 0u) return false;
    }
    return true;
}

static bool metrics_valid(const dak_system_metrics_v1 *metrics)
{
    if (metrics == NULL ||
        metrics->struct_size != (uint32_t)sizeof(*metrics) ||
        metrics->version != DAK_SYSTEM_MONITOR_ABI ||
        metrics->timestamp_ns == 0u ||
        (metrics->valid_mask & ~DAK_METRIC_KNOWN_MASK) != 0u ||
        !reserved_words_zero(metrics->reserved, 4u)) return false;

    if ((metrics->valid_mask & DAK_METRIC_CPU) != 0u) {
        if (metrics->cpu_count == 0u || metrics->cpu_total_ticks == 0u ||
            metrics->cpu_idle_ticks > metrics->cpu_total_ticks) return false;
    }
    if ((metrics->valid_mask & DAK_METRIC_MEMORY) != 0u) {
        if (metrics->memory_total_bytes == 0u ||
            metrics->memory_used_bytes > metrics->memory_total_bytes) return false;
    }
    if ((metrics->valid_mask & DAK_METRIC_GPU) != 0u) {
        if (metrics->gpu_memory_total_bytes == 0u ||
            metrics->gpu_memory_used_bytes > metrics->gpu_memory_total_bytes) return false;
    }
    if ((metrics->valid_mask & DAK_METRIC_THERMAL) != 0u) {
        if (metrics->thermal_millidegrees_c < -40000 ||
            metrics->thermal_millidegrees_c > 150000) return false;
    }
    return true;
}

/* Return floor(numerator * 10000 / denominator) without overflowing u64. */
static uint32_t ratio_basis_points(uint64_t numerator, uint64_t denominator)
{
    uint64_t quotient;
    uint64_t remainder;
    uint32_t low = 0u;
    uint32_t high = 10000u;
    if (denominator == 0u || numerator > denominator) return DAK_METRIC_UNKNOWN;
    quotient = denominator / 10000u;
    remainder = denominator % 10000u;

    while (low < high) {
        const uint32_t middle = low + (high - low + 1u) / 2u;
        const uint64_t remainder_product = remainder * (uint64_t)middle;
        const uint64_t threshold =
            quotient * (uint64_t)middle +
            (remainder_product + 9999u) / 10000u;
        if (threshold <= numerator) low = middle;
        else high = middle - 1u;
    }
    return low;
}

static void sample_counters(
    dak_system_monitor_sample_v1 *sample,
    const dak_system_metrics_v1 *previous,
    bool has_previous
)
{
    const dak_system_metrics_v1 *current = &sample->metrics;
    if (!has_previous) return;

    if (current->timestamp_ns > previous->timestamp_ns) {
        sample->elapsed_ns = current->timestamp_ns - previous->timestamp_ns;
    }

    if ((current->valid_mask & DAK_METRIC_CPU) != 0u &&
        (previous->valid_mask & DAK_METRIC_CPU) != 0u) {
        if (current->cpu_total_ticks < previous->cpu_total_ticks ||
            current->cpu_idle_ticks < previous->cpu_idle_ticks) {
            sample->counter_reset_mask |= DAK_METRIC_CPU;
        } else {
            const uint64_t total_delta =
                current->cpu_total_ticks - previous->cpu_total_ticks;
            const uint64_t idle_delta =
                current->cpu_idle_ticks - previous->cpu_idle_ticks;
            if (total_delta != 0u && idle_delta <= total_delta) {
                sample->cpu_usage_basis_points =
                    ratio_basis_points(total_delta - idle_delta, total_delta);
                sample->valid_derived_mask |= DAK_METRIC_CPU;
            }
        }
    }

    if ((current->valid_mask & DAK_METRIC_MEMORY) != 0u) {
        sample->memory_usage_basis_points =
            ratio_basis_points(current->memory_used_bytes, current->memory_total_bytes);
        sample->valid_derived_mask |= DAK_METRIC_MEMORY;
    }

    if ((current->valid_mask & DAK_METRIC_GPU) != 0u) {
        sample->gpu_memory_usage_basis_points =
            ratio_basis_points(current->gpu_memory_used_bytes,
                               current->gpu_memory_total_bytes);
        sample->valid_derived_mask |= DAK_METRIC_GPU;
    }

    if ((current->valid_mask & DAK_METRIC_NETWORK) != 0u &&
        (previous->valid_mask & DAK_METRIC_NETWORK) != 0u) {
        if (current->network_rx_bytes < previous->network_rx_bytes ||
            current->network_tx_bytes < previous->network_tx_bytes) {
            sample->counter_reset_mask |= DAK_METRIC_NETWORK;
        } else {
            sample->network_rx_delta_bytes =
                current->network_rx_bytes - previous->network_rx_bytes;
            sample->network_tx_delta_bytes =
                current->network_tx_bytes - previous->network_tx_bytes;
            sample->valid_derived_mask |= DAK_METRIC_NETWORK;
        }
    }

    if ((current->valid_mask & DAK_METRIC_STORAGE) != 0u &&
        (previous->valid_mask & DAK_METRIC_STORAGE) != 0u) {
        if (current->storage_read_bytes < previous->storage_read_bytes ||
            current->storage_write_bytes < previous->storage_write_bytes) {
            sample->counter_reset_mask |= DAK_METRIC_STORAGE;
        } else {
            sample->storage_read_delta_bytes =
                current->storage_read_bytes - previous->storage_read_bytes;
            sample->storage_write_delta_bytes =
                current->storage_write_bytes - previous->storage_write_bytes;
            sample->valid_derived_mask |= DAK_METRIC_STORAGE;
        }
    }

}

dak_monitor_status dak_system_monitor_init(
    dak_system_monitor *monitor,
    dak_system_metrics_provider_fn provider,
    void *provider_context
)
{
    if (monitor == NULL) return DAK_MONITOR_INVALID_ARGUMENT;
    (void)memset(monitor, 0, sizeof(*monitor));
    monitor->provider = provider;
    monitor->provider_context = provider_context;
    monitor->generation = 1u;
    monitor->initialized = true;
    return DAK_MONITOR_OK;
}

dak_monitor_status dak_system_monitor_publish(
    dak_system_monitor *monitor,
    const dak_system_metrics_v1 *metrics
)
{
    dak_system_monitor_sample_v1 sample;
    if (monitor == NULL || !monitor->initialized || metrics == NULL) {
        return DAK_MONITOR_INVALID_ARGUMENT;
    }
    if (!metrics_valid(metrics)) return DAK_MONITOR_INVALID_SAMPLE;
    if (monitor->has_previous &&
        metrics->timestamp_ns <= monitor->previous.timestamp_ns) {
        return DAK_MONITOR_TIME_NOT_MONOTONIC;
    }
    if (monitor->generation == UINT64_MAX) return DAK_MONITOR_OVERFLOW;

    (void)memset(&sample, 0, sizeof(sample));
    sample.metrics = *metrics;
    sample.cpu_usage_basis_points = DAK_METRIC_UNKNOWN;
    sample.memory_usage_basis_points = DAK_METRIC_UNKNOWN;
    sample.gpu_memory_usage_basis_points = DAK_METRIC_UNKNOWN;
    sample.valid_derived_mask = 0u;
    sample.counter_reset_mask = 0u;
    sample_counters(&sample, &monitor->previous, monitor->has_previous);

    monitor->history[monitor->head] = sample;
    monitor->head = (monitor->head + 1u) % DAK_SYSTEM_MONITOR_HISTORY;
    if (monitor->count < DAK_SYSTEM_MONITOR_HISTORY) ++monitor->count;
    monitor->previous = *metrics;
    monitor->has_previous = true;
    ++monitor->generation;
    return sample.counter_reset_mask != 0u
        ? DAK_MONITOR_COUNTER_RESET : DAK_MONITOR_OK;
}

dak_monitor_status dak_system_monitor_poll(dak_system_monitor *monitor)
{
    dak_system_metrics_v1 metrics;
    dak_monitor_status status;
    if (monitor == NULL || !monitor->initialized || monitor->provider == NULL) {
        return DAK_MONITOR_PROVIDER_ERROR;
    }
    (void)memset(&metrics, 0, sizeof(metrics));
    metrics.struct_size = (uint32_t)sizeof(metrics);
    metrics.version = DAK_SYSTEM_MONITOR_ABI;
    status = monitor->provider(monitor->provider_context, &metrics);
    if (status != DAK_MONITOR_OK) return status;
    return dak_system_monitor_publish(monitor, &metrics);
}

dak_monitor_status dak_system_monitor_latest(
    const dak_system_monitor *monitor,
    dak_system_monitor_sample_v1 *out_sample
)
{
    uint32_t index;
    if (monitor == NULL || !monitor->initialized || out_sample == NULL) {
        return DAK_MONITOR_INVALID_ARGUMENT;
    }
    if (monitor->count == 0u) return DAK_MONITOR_NOT_FOUND;
    index = (monitor->head + DAK_SYSTEM_MONITOR_HISTORY - 1u) %
        DAK_SYSTEM_MONITOR_HISTORY;
    *out_sample = monitor->history[index];
    return DAK_MONITOR_OK;
}

dak_monitor_status dak_system_monitor_history(
    const dak_system_monitor *monitor,
    uint32_t oldest_offset,
    dak_system_monitor_sample_v1 *out_sample
)
{
    uint32_t oldest_index;
    if (monitor == NULL || !monitor->initialized || out_sample == NULL) {
        return DAK_MONITOR_INVALID_ARGUMENT;
    }
    if (oldest_offset >= monitor->count) return DAK_MONITOR_NOT_FOUND;
    oldest_index = (monitor->head + DAK_SYSTEM_MONITOR_HISTORY - monitor->count) %
        DAK_SYSTEM_MONITOR_HISTORY;
    *out_sample = monitor->history[
        (oldest_index + oldest_offset) % DAK_SYSTEM_MONITOR_HISTORY
    ];
    return DAK_MONITOR_OK;
}

const char *dak_monitor_status_name(dak_monitor_status status)
{
    switch (status) {
        case DAK_MONITOR_OK: return "ok";
        case DAK_MONITOR_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_MONITOR_INVALID_SAMPLE: return "invalid-sample";
        case DAK_MONITOR_TIME_NOT_MONOTONIC: return "time-not-monotonic";
        case DAK_MONITOR_COUNTER_RESET: return "counter-reset";
        case DAK_MONITOR_CAPACITY: return "capacity";
        case DAK_MONITOR_NOT_FOUND: return "not-found";
        case DAK_MONITOR_PROVIDER_ERROR: return "provider-error";
        case DAK_MONITOR_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
