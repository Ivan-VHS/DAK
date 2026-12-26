#ifndef DAK_SYSTEM_MONITOR_H
#define DAK_SYSTEM_MONITOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_MONITOR_ABI 1u
#define DAK_SYSTEM_MONITOR_HISTORY 64u
#define DAK_METRIC_UNKNOWN UINT32_MAX

#define DAK_METRIC_CPU       (UINT32_C(1) << 0)
#define DAK_METRIC_MEMORY    (UINT32_C(1) << 1)
#define DAK_METRIC_PROCESSES (UINT32_C(1) << 2)
#define DAK_METRIC_NETWORK   (UINT32_C(1) << 3)
#define DAK_METRIC_STORAGE   (UINT32_C(1) << 4)
#define DAK_METRIC_GPU       (UINT32_C(1) << 5)
#define DAK_METRIC_THERMAL   (UINT32_C(1) << 6)
#define DAK_METRIC_KNOWN_MASK (DAK_METRIC_CPU | DAK_METRIC_MEMORY | \
    DAK_METRIC_PROCESSES | DAK_METRIC_NETWORK | DAK_METRIC_STORAGE | \
    DAK_METRIC_GPU | DAK_METRIC_THERMAL)

typedef enum dak_monitor_status {
    DAK_MONITOR_OK = 0,
    DAK_MONITOR_INVALID_ARGUMENT = 1,
    DAK_MONITOR_INVALID_SAMPLE = 2,
    DAK_MONITOR_TIME_NOT_MONOTONIC = 3,
    DAK_MONITOR_COUNTER_RESET = 4,
    DAK_MONITOR_CAPACITY = 5,
    DAK_MONITOR_NOT_FOUND = 6,
    DAK_MONITOR_PROVIDER_ERROR = 7,
    DAK_MONITOR_OVERFLOW = 8
} dak_monitor_status;

typedef struct dak_system_metrics_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t timestamp_ns;
    uint32_t valid_mask;
    uint32_t cpu_count;
    uint64_t cpu_total_ticks;
    uint64_t cpu_idle_ticks;
    uint64_t memory_total_bytes;
    uint64_t memory_used_bytes;
    uint32_t process_count;
    uint32_t thread_count;
    uint64_t network_rx_bytes;
    uint64_t network_tx_bytes;
    uint64_t storage_read_bytes;
    uint64_t storage_write_bytes;
    uint64_t gpu_memory_total_bytes;
    uint64_t gpu_memory_used_bytes;
    int32_t thermal_millidegrees_c;
    uint32_t reserved[4];
} dak_system_metrics_v1;

typedef struct dak_system_monitor_sample_v1 {
    dak_system_metrics_v1 metrics;
    uint32_t cpu_usage_basis_points;
    uint32_t memory_usage_basis_points;
    uint32_t gpu_memory_usage_basis_points;
    uint32_t valid_derived_mask;
    uint32_t counter_reset_mask;
    uint32_t reserved;
    uint64_t network_rx_delta_bytes;
    uint64_t network_tx_delta_bytes;
    uint64_t storage_read_delta_bytes;
    uint64_t storage_write_delta_bytes;
    uint64_t elapsed_ns;
} dak_system_monitor_sample_v1;

typedef dak_monitor_status (*dak_system_metrics_provider_fn)(
    void *context,
    dak_system_metrics_v1 *out_metrics
);

typedef struct dak_system_monitor {
    dak_system_monitor_sample_v1 history[DAK_SYSTEM_MONITOR_HISTORY];
    uint32_t head;
    uint32_t count;
    uint64_t generation;
    dak_system_metrics_v1 previous;
    bool has_previous;
    dak_system_metrics_provider_fn provider;
    void *provider_context;
    bool initialized;
} dak_system_monitor;

dak_monitor_status dak_system_monitor_init(
    dak_system_monitor *monitor,
    dak_system_metrics_provider_fn provider,
    void *provider_context
);
dak_monitor_status dak_system_monitor_publish(
    dak_system_monitor *monitor,
    const dak_system_metrics_v1 *metrics
);
dak_monitor_status dak_system_monitor_poll(dak_system_monitor *monitor);
dak_monitor_status dak_system_monitor_latest(
    const dak_system_monitor *monitor,
    dak_system_monitor_sample_v1 *out_sample
);
dak_monitor_status dak_system_monitor_history(
    const dak_system_monitor *monitor,
    uint32_t oldest_offset,
    dak_system_monitor_sample_v1 *out_sample
);
const char *dak_monitor_status_name(dak_monitor_status status);

#ifdef __cplusplus
}
#endif

#endif
