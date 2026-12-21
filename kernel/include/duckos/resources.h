#ifndef DUCKOS_RESOURCES_H
#define DUCKOS_RESOURCES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCKOS_RESOURCE_ABI_VERSION 1U

typedef enum {
    DUCKOS_RESOURCE_OK = 0,
    DUCKOS_RESOURCE_INVALID_ARGUMENT,
    DUCKOS_RESOURCE_INVALID_STATE,
    DUCKOS_RESOURCE_STALE_SAMPLE,
    DUCKOS_RESOURCE_ACCESS_DENIED,
    DUCKOS_RESOURCE_UNSUPPORTED,
    DUCKOS_RESOURCE_ADAPTER_FAILURE
} duckos_resource_status;

typedef enum {
    DUCKOS_RESOURCE_NORMAL = 0,
    DUCKOS_RESOURCE_ELEVATED,
    DUCKOS_RESOURCE_HIGH,
    DUCKOS_RESOURCE_CRITICAL
} duckos_resource_pressure;

enum {
    DUCKOS_RESOURCE_METRIC_MEMORY = 1U << 0,
    DUCKOS_RESOURCE_METRIC_CPU = 1U << 1,
    DUCKOS_RESOURCE_METRIC_IO = 1U << 2,
    DUCKOS_RESOURCE_METRIC_NETWORK = 1U << 3,
    DUCKOS_RESOURCE_METRIC_THERMAL = 1U << 4
};

enum {
    DUCKOS_RESOURCE_SUBSYSTEM_DISPLAY = 1U << 0,
    DUCKOS_RESOURCE_SUBSYSTEM_GPU_ACCEL = 1U << 1,
    DUCKOS_RESOURCE_SUBSYSTEM_SWAP = 1U << 2,
    DUCKOS_RESOURCE_SUBSYSTEM_NETWORK = 1U << 3,
    DUCKOS_RESOURCE_SUBSYSTEM_BLOCK_IO = 1U << 4,
    DUCKOS_RESOURCE_SUBSYSTEM_SERVICE_MANAGER = 1U << 5,
    DUCKOS_RESOURCE_SUBSYSTEM_ACPI = 1U << 6,
    DUCKOS_RESOURCE_SUBSYSTEM_SMBIOS = 1U << 7,
    DUCKOS_RESOURCE_SUBSYSTEM_RTC = 1U << 8,
    DUCKOS_RESOURCE_SUBSYSTEM_HIGHRES_TIMER = 1U << 9,
    DUCKOS_RESOURCE_SUBSYSTEM_IOMMU = 1U << 10,
    DUCKOS_RESOURCE_SUBSYSTEM_SECURITY_ACCEL = 1U << 11,
    DUCKOS_RESOURCE_SUBSYSTEM_VIRTUALIZATION = 1U << 12
};

enum {
    DUCKOS_RESOURCE_ACTION_PRESERVE_KERNEL_RESERVE = 1U << 0,
    DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT = 1U << 1,
    DUCKOS_RESOURCE_ACTION_THROTTLE_OWNED_WORKERS = 1U << 2,
    DUCKOS_RESOURCE_ACTION_BATCH_BACKGROUND_IO = 1U << 3,
    DUCKOS_RESOURCE_ACTION_NETWORK_BACKPRESSURE = 1U << 4,
    DUCKOS_RESOURCE_ACTION_DEFER_BACKGROUND_SYNC = 1U << 5,
    DUCKOS_RESOURCE_ACTION_HEADLESS_PROFILE = 1U << 6,
    DUCKOS_RESOURCE_ACTION_CPU_RENDER_FALLBACK = 1U << 7,
    DUCKOS_RESOURCE_ACTION_NO_SWAP_GUARD = 1U << 8,
    DUCKOS_RESOURCE_ACTION_OFFLINE_QUEUE = 1U << 9,
    DUCKOS_RESOURCE_ACTION_VOLATILE_LOG_POLICY = 1U << 10,
    DUCKOS_RESOURCE_ACTION_ON_DEMAND_SERVICES = 1U << 11
};

enum {
    DUCKOS_RESOURCE_DEGRADED_HEADLESS = 1U << 0,
    DUCKOS_RESOURCE_DEGRADED_CPU_RENDER = 1U << 1,
    DUCKOS_RESOURCE_DEGRADED_NO_SWAP = 1U << 2,
    DUCKOS_RESOURCE_DEGRADED_OFFLINE = 1U << 3,
    DUCKOS_RESOURCE_DEGRADED_NO_BLOCK_IO = 1U << 4,
    DUCKOS_RESOURCE_DEGRADED_NO_SERVICE_MANAGER = 1U << 5
};

enum {
    DUCKOS_RESOURCE_REASON_MEMORY = 1U << 0,
    DUCKOS_RESOURCE_REASON_CPU = 1U << 1,
    DUCKOS_RESOURCE_REASON_IO = 1U << 2,
    DUCKOS_RESOURCE_REASON_NETWORK = 1U << 3,
    DUCKOS_RESOURCE_REASON_THERMAL = 1U << 4,
    DUCKOS_RESOURCE_REASON_SUBSYSTEM_MISSING = 1U << 5
};

enum {
    DUCKOS_RESOURCE_CAP_APPLY_POLICY = 1U << 0
};

typedef struct {
    uint32_t reserve_permille;
    uint32_t low_watermark_permille;
    uint32_t high_watermark_permille;
    uint32_t cpu_high_permille;
    uint32_t io_high_permille;
    uint32_t network_high_permille;
    uint32_t thermal_critical_permille;
    uint32_t recovery_samples;
    uint8_t automatic_apply_enabled;
    uint8_t reserved[3];
} duckos_resource_config;

typedef struct {
    uint64_t sequence;
    uint64_t memory_total_pages;
    uint64_t memory_free_pages;
    uint64_t memory_reserved_pages;
    uint32_t valid_metrics;
    uint32_t cpu_pressure_permille;
    uint32_t io_pressure_permille;
    uint32_t network_pressure_permille;
    uint32_t thermal_pressure_permille;
    uint32_t known_subsystems;
    uint32_t available_subsystems;
} duckos_resource_sample;

typedef struct {
    uint64_t sequence;
    uint32_t manager_generation;
    duckos_resource_pressure pressure;
    uint32_t reason_flags;
    uint32_t memory_pressure_permille;
    uint8_t memory_pressure_valid;
    uint8_t reserved[3];
    uint64_t memory_total_pages;
    uint64_t memory_free_pages;
    uint64_t memory_reserved_pages;
    uint64_t memory_reserve_target_pages;
    uint64_t memory_low_watermark_pages;
    uint64_t memory_high_watermark_pages;
    uint32_t known_subsystems;
    uint32_t available_subsystems;
    uint32_t degraded_flags;
    uint32_t action_flags;
} duckos_resource_decision;

typedef struct {
    void *context;
    uint32_t capabilities;
    /* Must apply atomically or leave the previous policy unchanged. */
    duckos_resource_status (*apply_policy)(
        void *context,
        const duckos_resource_decision *requested,
        const duckos_resource_decision *previous);
} duckos_resource_platform_ops;

/* Single-writer manager; SMP callers must serialize evaluate/apply. */
typedef struct {
    uint32_t abi_version;
    uint32_t generation;
    uint64_t last_sample_sequence;
    uint64_t next_decision_sequence;
    uint64_t last_applied_sequence;
    uint32_t recovery_streak;
    uint8_t initialized;
    uint8_t failsafe_active;
    uint8_t reserved[2];
    duckos_resource_pressure active_pressure;
    duckos_resource_config config;
    duckos_resource_platform_ops platform;
    duckos_resource_decision last_applied_decision;
} duckos_resource_manager;

void duckos_resource_config_default(duckos_resource_config *config);
duckos_resource_status duckos_resource_manager_init(
    duckos_resource_manager *manager,
    const duckos_resource_config *config,
    const duckos_resource_platform_ops *platform);
duckos_resource_status duckos_resource_evaluate(
    duckos_resource_manager *manager,
    const duckos_resource_sample *sample,
    duckos_resource_decision *decision);
duckos_resource_status duckos_resource_apply(
    duckos_resource_manager *manager,
    const duckos_resource_decision *decision,
    int user_confirmed);
const char *duckos_resource_status_name(duckos_resource_status status);
const char *duckos_resource_pressure_name(duckos_resource_pressure pressure);

#ifdef __cplusplus
}
#endif

#endif
