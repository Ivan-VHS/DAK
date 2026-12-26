#include "dak/desktop/system_monitor.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

typedef struct fake_metrics_provider {
    dak_system_metrics_v1 current;
    dak_monitor_status result;
    uint32_t calls;
} fake_metrics_provider;

static dak_monitor_status read_metrics(void *context,
                                       dak_system_metrics_v1 *out_metrics)
{
    fake_metrics_provider *provider = (fake_metrics_provider *)context;
    if (provider == NULL || out_metrics == NULL) return DAK_MONITOR_INVALID_ARGUMENT;
    ++provider->calls;
    if (provider->result != DAK_MONITOR_OK) return provider->result;
    *out_metrics = provider->current;
    return DAK_MONITOR_OK;
}

static dak_system_metrics_v1 make_metrics(uint64_t timestamp)
{
    dak_system_metrics_v1 metrics;
    memset(&metrics, 0, sizeof(metrics));
    metrics.struct_size = (uint32_t)sizeof(metrics);
    metrics.version = DAK_SYSTEM_MONITOR_ABI;
    metrics.timestamp_ns = timestamp;
    metrics.valid_mask = DAK_METRIC_KNOWN_MASK;
    metrics.cpu_count = 8u;
    metrics.cpu_total_ticks = 1000u;
    metrics.cpu_idle_ticks = 600u;
    metrics.memory_total_bytes = 1000u;
    metrics.memory_used_bytes = 500u;
    metrics.process_count = 12u;
    metrics.thread_count = 48u;
    metrics.network_rx_bytes = 100u;
    metrics.network_tx_bytes = 200u;
    metrics.storage_read_bytes = 300u;
    metrics.storage_write_bytes = 400u;
    metrics.gpu_memory_total_bytes = 800u;
    metrics.gpu_memory_used_bytes = 400u;
    metrics.thermal_millidegrees_c = 45000;
    return metrics;
}

static int test_usage_percentages_and_bus_deltas(void)
{
    dak_system_monitor monitor;
    dak_system_monitor_sample_v1 sample;
    dak_system_metrics_v1 first = make_metrics(100u);
    dak_system_metrics_v1 second = make_metrics(200u);

    CHECK(dak_system_monitor_init(&monitor, NULL, NULL) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_publish(&monitor, &first) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_latest(&monitor, &sample) == DAK_MONITOR_OK);
    CHECK(sample.cpu_usage_basis_points == DAK_METRIC_UNKNOWN);
    CHECK(sample.memory_usage_basis_points == 5000u);
    CHECK(sample.gpu_memory_usage_basis_points == 5000u);

    second.cpu_total_ticks = 2000u;
    second.cpu_idle_ticks = 1100u;
    second.memory_used_bytes = 700u;
    second.network_rx_bytes = 130u;
    second.network_tx_bytes = 250u;
    second.storage_read_bytes = 320u;
    second.storage_write_bytes = 460u;
    second.gpu_memory_used_bytes = 600u;
    CHECK(dak_system_monitor_publish(&monitor, &second) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_latest(&monitor, &sample) == DAK_MONITOR_OK);
    CHECK(sample.cpu_usage_basis_points == 5000u);
    CHECK(sample.memory_usage_basis_points == 7000u);
    CHECK(sample.gpu_memory_usage_basis_points == 7500u);
    CHECK((sample.valid_derived_mask & DAK_METRIC_CPU) != 0u);
    CHECK((sample.valid_derived_mask & DAK_METRIC_NETWORK) != 0u);
    CHECK((sample.valid_derived_mask & DAK_METRIC_STORAGE) != 0u);
    CHECK(sample.network_rx_delta_bytes == 30u);
    CHECK(sample.network_tx_delta_bytes == 50u);
    CHECK(sample.storage_read_delta_bytes == 20u);
    CHECK(sample.storage_write_delta_bytes == 60u);
    CHECK(sample.elapsed_ns == 100u);
    return 1;
}

static int test_invalid_samples_time_and_counter_resets(void)
{
    dak_system_monitor monitor;
    dak_system_monitor_sample_v1 sample;
    dak_system_metrics_v1 metrics = make_metrics(100u);

    CHECK(dak_system_monitor_init(&monitor, NULL, NULL) == DAK_MONITOR_OK);
    metrics.memory_used_bytes = metrics.memory_total_bytes + 1u;
    CHECK(dak_system_monitor_publish(&monitor, &metrics) == DAK_MONITOR_INVALID_SAMPLE);
    metrics = make_metrics(100u);
    CHECK(dak_system_monitor_publish(&monitor, &metrics) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_publish(&monitor, &metrics) == DAK_MONITOR_TIME_NOT_MONOTONIC);

    metrics = make_metrics(200u);
    metrics.cpu_total_ticks = 2000u;
    metrics.cpu_idle_ticks = 1200u;
    metrics.network_rx_bytes = 5u; /* simulated adapter counter reset */
    metrics.network_tx_bytes = 220u;
    metrics.storage_read_bytes = 310u;
    metrics.storage_write_bytes = 10u; /* simulated device counter reset */
    CHECK(dak_system_monitor_publish(&monitor, &metrics) == DAK_MONITOR_COUNTER_RESET);
    CHECK(dak_system_monitor_latest(&monitor, &sample) == DAK_MONITOR_OK);
    CHECK((sample.counter_reset_mask & DAK_METRIC_NETWORK) != 0u);
    CHECK((sample.valid_derived_mask & DAK_METRIC_NETWORK) == 0u);
    CHECK((sample.counter_reset_mask & DAK_METRIC_STORAGE) != 0u);
    CHECK((sample.valid_derived_mask & DAK_METRIC_STORAGE) == 0u);
    return 1;
}

static int test_provider_polling_history_and_unknown_metrics(void)
{
    dak_system_monitor monitor;
    dak_system_monitor_sample_v1 sample;
    fake_metrics_provider provider;
    memset(&provider, 0, sizeof(provider));
    provider.result = DAK_MONITOR_OK;
    provider.current = make_metrics(100u);

    CHECK(dak_system_monitor_init(&monitor, read_metrics, &provider) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_poll(&monitor) == DAK_MONITOR_OK);
    CHECK(provider.calls == 1u);

    provider.current.timestamp_ns = 200u;
    provider.current.valid_mask = DAK_METRIC_MEMORY | DAK_METRIC_PROCESSES;
    provider.current.memory_used_bytes = 250u;
    provider.current.memory_total_bytes = 1000u;
    CHECK(dak_system_monitor_poll(&monitor) == DAK_MONITOR_OK);
    CHECK(dak_system_monitor_history(&monitor, 1u, &sample) == DAK_MONITOR_OK);
    CHECK(sample.metrics.valid_mask == (DAK_METRIC_MEMORY | DAK_METRIC_PROCESSES));
    CHECK(sample.cpu_usage_basis_points == DAK_METRIC_UNKNOWN);
    CHECK(sample.memory_usage_basis_points == 2500u);
    CHECK(dak_system_monitor_history(&monitor, 2u, &sample) == DAK_MONITOR_NOT_FOUND);

    provider.result = DAK_MONITOR_PROVIDER_ERROR;
    CHECK(dak_system_monitor_poll(&monitor) == DAK_MONITOR_PROVIDER_ERROR);
    CHECK(provider.calls == 3u);
    return 1;
}

static int test_history_is_bounded(void)
{
    dak_system_monitor monitor;
    dak_system_monitor_sample_v1 sample;
    CHECK(dak_system_monitor_init(&monitor, NULL, NULL) == DAK_MONITOR_OK);
    for (uint64_t i = 1u; i <= 70u; ++i) {
        dak_system_metrics_v1 metrics = make_metrics(i);
        CHECK(dak_system_monitor_publish(&monitor, &metrics) == DAK_MONITOR_OK);
    }
    CHECK(monitor.count == DAK_SYSTEM_MONITOR_HISTORY);
    CHECK(dak_system_monitor_history(&monitor, 0u, &sample) == DAK_MONITOR_OK);
    CHECK(sample.metrics.timestamp_ns == 7u);
    CHECK(dak_system_monitor_history(&monitor, 63u, &sample) == DAK_MONITOR_OK);
    CHECK(sample.metrics.timestamp_ns == 70u);
    return 1;
}

int main(void)
{
    if (!test_usage_percentages_and_bus_deltas() ||
        !test_invalid_samples_time_and_counter_resets() ||
        !test_provider_polling_history_and_unknown_metrics() ||
        !test_history_is_bounded()) {
        return 1;
    }
    (void)puts("Duck system monitor tests passed");
    return 0;
}
