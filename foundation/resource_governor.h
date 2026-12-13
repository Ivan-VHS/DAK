#ifndef DAK_RESOURCE_GOVERNOR_H
#define DAK_RESOURCE_GOVERNOR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_RESOURCE_ABI_VERSION 1U
#define DAK_RESOURCE_EVENT_CAPACITY 16U
#define DAK_RESOURCE_PAGE_SIZE UINT64_C(4096)

enum {
    DAK_METRIC_MEMORY_CAPACITY = 1U << 0,
    DAK_METRIC_MEMORY_AVAILABLE = 1U << 1,
    DAK_METRIC_MEMORY_PSI = 1U << 2,
    DAK_METRIC_CPU = 1U << 3,
    DAK_METRIC_IO_PSI = 1U << 4,
    DAK_METRIC_THERMAL = 1U << 5,
    DAK_METRIC_BATTERY = 1U << 6
};

enum {
    DAK_SUBSYSTEM_STORAGE = 1U << 0,
    DAK_SUBSYSTEM_NETWORK = 1U << 1,
    DAK_SUBSYSTEM_DISPLAY = 1U << 2,
    DAK_SUBSYSTEM_GPU = 1U << 3,
    DAK_SUBSYSTEM_SWAP = 1U << 4,
    DAK_SUBSYSTEM_RTC = 1U << 5,
    DAK_SUBSYSTEM_MONOTONIC_CLOCK = 1U << 6,
    DAK_SUBSYSTEM_SERVICE_SUPERVISOR = 1U << 7,
    DAK_SUBSYSTEM_HARDWARE_VIRTUALIZATION = 1U << 8
};

typedef enum {
    DAK_RESOURCE_UNKNOWN = 0,
    DAK_RESOURCE_NORMAL,
    DAK_RESOURCE_ELEVATED,
    DAK_RESOURCE_CRITICAL,
    DAK_RESOURCE_EMERGENCY
} DakResourceLevel;

typedef enum {
    DAK_RESOURCE_OK = 0,
    DAK_RESOURCE_INVALID_ARGUMENT,
    DAK_RESOURCE_INVALID_CONFIG,
    DAK_RESOURCE_INVALID_SAMPLE,
    DAK_RESOURCE_TIME_REGRESSION,
    DAK_RESOURCE_SEQUENCE_EXHAUSTED
} DakResourceStatus;

/* Actions are bounded policy requests; this module never writes hardware registers. */
enum {
    DAK_ACTION_RECLAIM_CLEAN_CACHE = UINT64_C(1) << 0,
    DAK_ACTION_COMPRESS_COLD_PAGES = UINT64_C(1) << 1,
    DAK_ACTION_THROTTLE_BACKGROUND = UINT64_C(1) << 2,
    DAK_ACTION_CONTAIN_NONCRITICAL = UINT64_C(1) << 3,
    DAK_ACTION_DEFER_BACKGROUND = UINT64_C(1) << 4,
    DAK_ACTION_REDUCE_TELEMETRY = UINT64_C(1) << 5,
    DAK_ACTION_LIMIT_CPU_BUDGET = UINT64_C(1) << 6,
    DAK_ACTION_BATCH_STORAGE_WRITES = UINT64_C(1) << 7,
    DAK_ACTION_PROTECT_INTERACTIVE_READS = UINT64_C(1) << 8,
    DAK_ACTION_IO_BACKPRESSURE = UINT64_C(1) << 9,
    DAK_ACTION_THERMAL_THROTTLE = UINT64_C(1) << 10,
    DAK_ACTION_STOP_NONCRITICAL_BURSTS = UINT64_C(1) << 11,
    DAK_ACTION_COALESCE_TIMERS = UINT64_C(1) << 12,
    DAK_ACTION_PREFER_EFFICIENT_POWER = UINT64_C(1) << 13,
    DAK_ACTION_LOW_POWER_PROFILE = UINT64_C(1) << 14,
    DAK_ACTION_BOUNDED_RAM_LOGS = UINT64_C(1) << 15,
    DAK_ACTION_NO_DISK_WRITEBACK = UINT64_C(1) << 16,
    DAK_ACTION_LOCAL_IPC_ONLY = UINT64_C(1) << 17,
    DAK_ACTION_STORE_AND_FORWARD = UINT64_C(1) << 18,
    DAK_ACTION_HEADLESS = UINT64_C(1) << 19,
    DAK_ACTION_SOFTWARE_RENDER = UINT64_C(1) << 20,
    DAK_ACTION_NO_SWAP_PAGEOUT = UINT64_C(1) << 21,
    DAK_ACTION_EARLY_CONTAINMENT = UINT64_C(1) << 22,
    DAK_ACTION_MONOTONIC_DEADLINES = UINT64_C(1) << 23,
    DAK_ACTION_DEFER_WALLCLOCK_TASKS = UINT64_C(1) << 24,
    DAK_ACTION_ON_DEMAND_SERVICES = UINT64_C(1) << 25,
    DAK_ACTION_SOFTWARE_ISOLATION = UINT64_C(1) << 26
};

typedef struct {
    uint16_t memory_min_bps, memory_low_bps, memory_high_bps;
    uint16_t memory_psi_some_bps, memory_psi_full_bps;
    uint16_t cpu_warn_bps, cpu_critical_bps, cpu_psi_some_bps;
    uint16_t io_psi_some_bps, io_psi_full_bps;
    uint32_t thermal_margin_millicelsius;
    uint8_t battery_warn_percent, battery_critical_percent;
} DakResourceConfig;

typedef struct {
    uint64_t observed_at_ns; /* Zero means no trusted monotonic clock sample. */
    uint32_t metrics_present, known_subsystems, present_subsystems;
    uint64_t memory_total_bytes, memory_available_bytes;
    uint16_t memory_psi_some_bps, memory_psi_full_bps;
    uint16_t cpu_utilization_bps, cpu_psi_some_bps;
    uint16_t io_psi_some_bps, io_psi_full_bps;
    uint32_t online_cpu_count, runnable_threads;
    int32_t temperature_millicelsius, thermal_limit_millicelsius;
    uint8_t battery_percent;
} DakResourceSample;

typedef struct {
    uint64_t sequence, observed_at_ns, actions;
    uint64_t memory_min_bytes, memory_low_bytes, memory_high_bytes;
    uint32_t unavailable_subsystems;
    DakResourceLevel memory, cpu, io, thermal, power;
} DakResourceDecision;

typedef struct {
    uint64_t sequence, observed_at_ns, actions;
    uint32_t unavailable_subsystems;
    DakResourceLevel memory, cpu, io, thermal, power;
} DakResourceEvent;

typedef struct {
    DakResourceConfig config;
    DakResourceDecision current;
    DakResourceEvent events[DAK_RESOURCE_EVENT_CAPACITY];
    uint64_t sequence, last_observed_at_ns;
    size_t event_next, event_count;
    uint8_t has_monotonic_sample;
} DakResourceGovernor;

void dak_resource_config_default(DakResourceConfig *config);
DakResourceStatus dak_resource_governor_init(
    DakResourceGovernor *governor, const DakResourceConfig *config);
DakResourceStatus dak_resource_governor_evaluate(
    DakResourceGovernor *governor, const DakResourceSample *sample,
    DakResourceDecision *decision);
int dak_resource_governor_read_event(
    const DakResourceGovernor *governor, size_t newest_first,
    DakResourceEvent *event);
const char *dak_resource_status_name(DakResourceStatus status);

#ifdef __cplusplus
}
#endif
#endif
