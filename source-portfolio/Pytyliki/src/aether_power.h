#ifndef PYTYLIKI_AETHER_POWER_H
#define PYTYLIKI_AETHER_POWER_H

#include <stdint.h>

#include "processor_affinity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_AETHER_ABI_VERSION UINT32_C(0x00040200)
#define PL_AETHER_INTERACTIVE_LATENCY_US UINT32_C(16600)
#define PL_AETHER_MAX_WINDOW_MS UINT32_C(250)

typedef enum {
    PL_AETHER_OK = 0,
    PL_AETHER_INVALID_ARGUMENT,
    PL_AETHER_INVALID_ABI,
    PL_AETHER_INVALID_SNAPSHOT,
    PL_AETHER_INVALID_CONTEXT,
    PL_AETHER_UNSUPPORTED,
    PL_AETHER_IO_ERROR,
    PL_AETHER_PLACEMENT_ERROR
} pl_aether_status;

typedef enum {
    PL_AETHER_PROFILE_BALANCED = 0,
    PL_AETHER_PROFILE_ECO_2X,
    PL_AETHER_PROFILE_ULTRA_SURVIVAL,
    PL_AETHER_PROFILE_PERFORMANCE,
    PL_AETHER_PROFILE_QUIET
} pl_aether_profile;

typedef enum {
    PL_AETHER_TIER_INTERACTIVE = 0,
    PL_AETHER_TIER_BACKGROUND_ACTIVE = 1,
    PL_AETHER_TIER_BACKGROUND_QUANTIZED = 2
} pl_aether_tier;

typedef enum {
    PL_AETHER_THERMAL_UNKNOWN = 0,
    PL_AETHER_THERMAL_NORMAL,
    PL_AETHER_THERMAL_WARM,
    PL_AETHER_THERMAL_CRITICAL
} pl_aether_thermal_state;

enum {
    PL_AETHER_FLAG_AC_ONLINE = UINT32_C(1) << 0,
    PL_AETHER_FLAG_ON_BATTERY = UINT32_C(1) << 1,
    PL_AETHER_FLAG_DISPLAY_ON = UINT32_C(1) << 2,
    PL_AETHER_FLAG_LID_CLOSED = UINT32_C(1) << 3,
    PL_AETHER_FLAG_BATTERY_PRESENT = UINT32_C(1) << 4,
    PL_AETHER_FLAG_BATTERY_PERCENT_VALID = UINT32_C(1) << 5,
    PL_AETHER_FLAG_DISCHARGE_POWER_VALID = UINT32_C(1) << 6,
    PL_AETHER_FLAG_CPU_COUNT_VALID = UINT32_C(1) << 7
};

enum {
    PL_AETHER_METRIC_PACKAGE_POWER = UINT32_C(1) << 0,
    PL_AETHER_METRIC_BATTERY_DISCHARGE = UINT32_C(1) << 1,
    PL_AETHER_METRIC_PACKAGE_C10 = UINT32_C(1) << 2,
    PL_AETHER_METRIC_CORE_C6 = UINT32_C(1) << 3,
    PL_AETHER_METRIC_GPU_RC6 = UINT32_C(1) << 4,
    PL_AETHER_METRIC_NVME_PS4 = UINT32_C(1) << 5
};

enum {
    PL_AETHER_CONTEXT_INTERACTIVE = UINT32_C(1) << 0,
    PL_AETHER_CONTEXT_AUDIO_ACTIVE = UINT32_C(1) << 1,
    PL_AETHER_CONTEXT_REALTIME_NETWORK = UINT32_C(1) << 2,
    PL_AETHER_CONTEXT_PERFORMANCE_REQUESTED = UINT32_C(1) << 3
};

enum {
    PL_AETHER_DECISION_BATCH_BACKGROUND = UINT32_C(1) << 0,
    PL_AETHER_DECISION_CURRENT_THREAD_PLACEMENT = UINT32_C(1) << 1
};

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t sample_monotonic_ns;
    uint32_t flags;
    uint32_t valid_metrics;
    uint64_t power_package_uw;
    uint64_t power_battery_discharge_uw;
    uint32_t package_c10_basis_points;
    uint32_t core_c6_basis_points;
    uint32_t gpu_rc6_basis_points;
    uint32_t nvme_ps4_basis_points;
    uint32_t battery_percent;
    uint32_t online_cpu_count;
} pl_aether_snapshot;

typedef struct {
    uint32_t flags;
    uint32_t input_idle_ms;
    uint32_t p95_input_latency_us;
    uint32_t predicted_idle_ms;
    pl_aether_thermal_state thermal_state;
} pl_aether_context;

typedef struct {
    pl_aether_profile profile;
    pl_aether_tier tier;
    uint32_t wake_window_ms;
    uint32_t background_quantum_ms;
    uint32_t flags;
} pl_aether_decision;

/* Read-only OS telemetry. Unsupported fields are left invalid, never guessed. */
pl_aether_status pl_aether_power_collect(pl_aether_snapshot *out);
pl_aether_status pl_aether_snapshot_validate(const pl_aether_snapshot *snapshot);
pl_aether_status pl_aether_policy_evaluate(
    const pl_aether_snapshot *snapshot,
    const pl_aether_context *context,
    pl_aether_decision *decision
);

/*
 * Pins only the calling thread to an explicitly selected, currently allowed
 * logical CPU. The caller must establish the CPU's efficiency class from
 * trusted topology evidence; this API does not infer P/E-core classes.
 * Restore must run on the same thread that acquired the lease.
 */
int pl_aether_place_current_thread(
    uint32_t processor_group,
    uint32_t logical_processor,
    pl_tr_affinity_lease *lease
);
int pl_aether_restore_current_thread(pl_tr_affinity_lease *lease);

const char *pl_aether_status_name(pl_aether_status status);
const char *pl_aether_profile_name(pl_aether_profile profile);
const char *pl_aether_tier_name(pl_aether_tier tier);

#ifdef __cplusplus
}
#endif

#endif
