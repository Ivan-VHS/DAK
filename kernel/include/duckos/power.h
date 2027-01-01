#ifndef DUCKOS_POWER_H
#define DUCKOS_POWER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCKOS_POWER_ABI_VERSION 1U
#define DUCKOS_POWER_MAX_CPUS 64U
#define DUCKOS_POWER_MAX_OWNED_WORKERS 4096U

typedef enum {
    DUCKOS_POWER_OK = 0,
    DUCKOS_POWER_INVALID_ARGUMENT,
    DUCKOS_POWER_INVALID_STATE,
    DUCKOS_POWER_STALE_SAMPLE,
    DUCKOS_POWER_ACCESS_DENIED,
    DUCKOS_POWER_UNSUPPORTED,
    DUCKOS_POWER_ADAPTER_FAILURE
} duckos_power_status;

typedef enum {
    DUCKOS_POWER_BALANCED = 0,
    DUCKOS_POWER_ECO,
    DUCKOS_POWER_ULTRA_SURVIVAL,
    DUCKOS_POWER_PERFORMANCE,
    DUCKOS_POWER_THERMAL_GUARD
} duckos_power_profile;

typedef enum {
    DUCKOS_POWER_IDLE_NONE = 0,
    DUCKOS_POWER_IDLE_HALT,
    DUCKOS_POWER_IDLE_DEEP
} duckos_power_idle_depth;

enum {
    DUCKOS_POWER_METRIC_CPU = 1U << 0,
    DUCKOS_POWER_METRIC_MEMORY = 1U << 1,
    DUCKOS_POWER_METRIC_THERMAL = 1U << 2,
    DUCKOS_POWER_METRIC_IO = 1U << 3,
    DUCKOS_POWER_METRIC_BATTERY = 1U << 4
};

enum {
    DUCKOS_POWER_ACTIVITY_INTERACTIVE = 1U << 0,
    DUCKOS_POWER_ACTIVITY_AUDIO_REALTIME = 1U << 1,
    DUCKOS_POWER_ACTIVITY_DEADLINE_PENDING = 1U << 2,
    DUCKOS_POWER_ACTIVITY_USER_INPUT_PENDING = 1U << 3,
    DUCKOS_POWER_ACTIVITY_THERMAL_CRITICAL = 1U << 4,
    DUCKOS_POWER_ACTIVITY_USER_REQUESTED_PERFORMANCE = 1U << 5
};

enum {
    DUCKOS_POWER_CAP_POLICY_APPLY = 1U << 0,
    DUCKOS_POWER_CAP_IDLE_HALT = 1U << 1,
    DUCKOS_POWER_CAP_IDLE_DEEP = 1U << 2
};

enum {
    DUCKOS_POWER_CHANGE_PROFILE = 1U << 0,
    DUCKOS_POWER_CHANGE_TIMER_SLACK = 1U << 1,
    DUCKOS_POWER_CHANGE_OWNED_WORKERS = 1U << 2
};

typedef struct {
    uint64_t sequence;
    uint64_t monotonic_ns;
    uint64_t next_wakeup_ns;
    uint32_t valid_metrics;
    uint32_t cpu_pressure_permille;
    uint32_t memory_pressure_permille;
    uint32_t thermal_pressure_permille;
    uint32_t io_pressure_permille;
    uint32_t battery_remaining_permille;
    uint32_t battery_discharging;
    uint32_t online_cpus;
    uint32_t runnable_threads;
    uint32_t current_thread_active;
    uint32_t active_interrupts;
    uint32_t pending_interrupts;
    uint32_t held_locks;
    uint32_t preempt_depth;
    uint32_t dma_leases;
} duckos_power_telemetry;

typedef struct {
    uint32_t flags;
    uint32_t owned_background_workers;
} duckos_power_activity;

typedef struct {
    uint8_t automatic_apply_enabled;
    uint8_t owned_worker_quantization_enabled;
    uint16_t reserved;
    uint32_t max_timer_slack_ms;
    uint32_t low_battery_permille;
    uint32_t thermal_guard_permille;
    uint32_t eco_pressure_permille;
    uint64_t deep_idle_min_ns;
} duckos_power_config;

typedef struct {
    uint64_t sequence;
    uint32_t manager_generation;
    duckos_power_profile profile;
    duckos_power_idle_depth idle_depth;
    uint32_t change_mask;
    uint32_t reason_flags;
    uint8_t pressure_valid;
    uint8_t reserved[3];
    uint32_t pressure_permille;
    uint32_t min_performance_permille;
    uint32_t max_performance_permille;
    uint64_t timer_slack_ns;
    uint64_t worker_period_ns;
    uint64_t worker_budget_ns;
    uint64_t wake_deadline_ns;
} duckos_power_decision;

typedef struct {
    void *context;
    uint32_t capabilities;
    /* Transactional callback: a failure must leave the previous state intact. */
    duckos_power_status (*apply_policy)(
        void *context, const duckos_power_decision *requested,
        const duckos_power_decision *previous);
    /* The backend must recheck IRQ/preemption state immediately before idle. */
    duckos_power_status (*enter_idle)(
        void *context, uint32_t cpu_id, duckos_power_idle_depth depth,
        uint64_t wake_deadline_ns);
} duckos_power_platform_ops;

/* Single-writer object: callers serialize evaluate/apply on SMP. */
typedef struct {
    uint32_t abi_version;
    uint32_t generation;
    uint64_t last_telemetry_sequence;
    uint64_t next_decision_sequence;
    uint64_t last_applied_sequence;
    uint8_t initialized;
    uint8_t failsafe_active;
    uint8_t reserved[6];
    duckos_power_profile active_profile;
    duckos_power_config config;
    duckos_power_platform_ops platform;
    duckos_power_decision last_applied_decision;
} duckos_power_manager;

void duckos_power_config_default(duckos_power_config *config);
duckos_power_status duckos_power_manager_init(
    duckos_power_manager *manager, const duckos_power_config *config,
    const duckos_power_platform_ops *platform);
duckos_power_status duckos_power_evaluate(
    duckos_power_manager *manager, const duckos_power_telemetry *telemetry,
    const duckos_power_activity *activity, duckos_power_decision *decision);
duckos_power_status duckos_power_apply(
    duckos_power_manager *manager, const duckos_power_decision *decision,
    int user_confirmed);
duckos_power_status duckos_power_enter_idle(
    duckos_power_manager *manager, uint32_t cpu_id,
    const duckos_power_telemetry *telemetry,
    const duckos_power_activity *activity);
const char *duckos_power_status_name(duckos_power_status status);

#ifdef __cplusplus
}
#endif
#endif
