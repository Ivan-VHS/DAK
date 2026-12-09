#include "duckos/power.h"

#define NS_PER_MS UINT64_C(1000000)
#define METRIC_MASK (DUCKOS_POWER_METRIC_CPU | DUCKOS_POWER_METRIC_MEMORY | \
    DUCKOS_POWER_METRIC_THERMAL | DUCKOS_POWER_METRIC_IO | DUCKOS_POWER_METRIC_BATTERY)
#define ACTIVITY_MASK (DUCKOS_POWER_ACTIVITY_INTERACTIVE | \
    DUCKOS_POWER_ACTIVITY_AUDIO_REALTIME | DUCKOS_POWER_ACTIVITY_DEADLINE_PENDING | \
    DUCKOS_POWER_ACTIVITY_USER_INPUT_PENDING | DUCKOS_POWER_ACTIVITY_THERMAL_CRITICAL | \
    DUCKOS_POWER_ACTIVITY_USER_REQUESTED_PERFORMANCE)
#define CHANGE_MASK (DUCKOS_POWER_CHANGE_PROFILE | DUCKOS_POWER_CHANGE_TIMER_SLACK | \
    DUCKOS_POWER_CHANGE_OWNED_WORKERS)

static void zero_bytes(void *object, uint32_t size) {
    unsigned char *bytes = (unsigned char *)object;
    for (uint32_t i = 0U; i < size; ++i) bytes[i] = 0U;
}

static int pressure_valid(uint32_t value) { return value <= 1000U; }

void duckos_power_config_default(duckos_power_config *config) {
    if (config == NULL) return;
    zero_bytes(config, (uint32_t)sizeof(*config));
    config->max_timer_slack_ms = 250U;
    config->low_battery_permille = 100U;
    config->thermal_guard_permille = 850U;
    config->eco_pressure_permille = 850U;
    config->deep_idle_min_ns = UINT64_C(10000000);
}

static int config_valid(const duckos_power_config *config) {
    return config != NULL && config->automatic_apply_enabled <= 1U &&
        config->owned_worker_quantization_enabled <= 1U && config->reserved == 0U &&
        config->max_timer_slack_ms <= 250U &&
        pressure_valid(config->low_battery_permille) &&
        pressure_valid(config->thermal_guard_permille) &&
        pressure_valid(config->eco_pressure_permille) &&
        config->deep_idle_min_ns <= UINT64_C(60000000000);
}

static int platform_valid(const duckos_power_platform_ops *ops) {
    const uint32_t mask = DUCKOS_POWER_CAP_POLICY_APPLY |
        DUCKOS_POWER_CAP_IDLE_HALT | DUCKOS_POWER_CAP_IDLE_DEEP;
    if (ops == NULL) return 1;
    if ((ops->capabilities & ~mask) != 0U) return 0;
    if (((ops->capabilities & DUCKOS_POWER_CAP_POLICY_APPLY) != 0U) !=
        (ops->apply_policy != NULL)) return 0;
    if (((ops->capabilities & (DUCKOS_POWER_CAP_IDLE_HALT |
        DUCKOS_POWER_CAP_IDLE_DEEP)) != 0U) != (ops->enter_idle != NULL)) return 0;
    return 1;
}

duckos_power_status duckos_power_manager_init(
    duckos_power_manager *manager, const duckos_power_config *config,
    const duckos_power_platform_ops *platform) {
    duckos_power_config defaults;
    if (manager == NULL) return DUCKOS_POWER_INVALID_ARGUMENT;
    duckos_power_config_default(&defaults);
    if (!config_valid(config == NULL ? &defaults : config) ||
        !platform_valid(platform)) return DUCKOS_POWER_INVALID_ARGUMENT;
    zero_bytes(manager, (uint32_t)sizeof(*manager));
    manager->abi_version = DUCKOS_POWER_ABI_VERSION;
    manager->generation = 1U;
    manager->next_decision_sequence = 1U;
    manager->initialized = 1U;
    manager->active_profile = DUCKOS_POWER_BALANCED;
    manager->config = config == NULL ? defaults : *config;
    if (platform != NULL) manager->platform = *platform;
    manager->last_applied_decision.manager_generation = manager->generation;
    manager->last_applied_decision.profile = DUCKOS_POWER_BALANCED;
    return DUCKOS_POWER_OK;
}

static duckos_power_status telemetry_validate(
    const duckos_power_manager *manager, const duckos_power_telemetry *sample,
    int require_new) {
    if (manager == NULL || sample == NULL || sample->sequence == 0U ||
        sample->monotonic_ns == 0U || (sample->valid_metrics & ~METRIC_MASK) != 0U ||
        sample->online_cpus > DUCKOS_POWER_MAX_CPUS ||
        sample->battery_discharging > 1U || sample->current_thread_active > 1U)
        return DUCKOS_POWER_INVALID_ARGUMENT;
    if (((sample->valid_metrics & DUCKOS_POWER_METRIC_CPU) != 0U &&
         !pressure_valid(sample->cpu_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_POWER_METRIC_MEMORY) != 0U &&
         !pressure_valid(sample->memory_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_POWER_METRIC_THERMAL) != 0U &&
         !pressure_valid(sample->thermal_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_POWER_METRIC_IO) != 0U &&
         !pressure_valid(sample->io_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_POWER_METRIC_BATTERY) != 0U &&
         !pressure_valid(sample->battery_remaining_permille))
        ) return DUCKOS_POWER_INVALID_ARGUMENT;
    if (require_new != 0 && sample->sequence <= manager->last_telemetry_sequence)
        return DUCKOS_POWER_STALE_SAMPLE;
    if (require_new == 0 && sample->sequence < manager->last_telemetry_sequence)
        return DUCKOS_POWER_STALE_SAMPLE;
    return DUCKOS_POWER_OK;
}

static int calculate_pressure(
    const duckos_power_telemetry *sample, uint32_t *result) {
    uint64_t total = 0U;
    uint32_t weights = 0U;
    if ((sample->valid_metrics & DUCKOS_POWER_METRIC_CPU) != 0U) {
        total += (uint64_t)sample->cpu_pressure_permille * 35U; weights += 35U;
    }
    if ((sample->valid_metrics & DUCKOS_POWER_METRIC_MEMORY) != 0U) {
        total += (uint64_t)sample->memory_pressure_permille * 25U; weights += 25U;
    }
    if ((sample->valid_metrics & DUCKOS_POWER_METRIC_THERMAL) != 0U) {
        total += (uint64_t)sample->thermal_pressure_permille * 30U; weights += 30U;
    }
    if ((sample->valid_metrics & DUCKOS_POWER_METRIC_IO) != 0U) {
        total += (uint64_t)sample->io_pressure_permille * 10U; weights += 10U;
    }
    if (weights == 0U) return 0;
    *result = (uint32_t)((total + weights / 2U) / weights);
    return 1;
}

static int idle_safe(
    const duckos_power_telemetry *sample, const duckos_power_activity *activity) {
    const uint32_t blockers = DUCKOS_POWER_ACTIVITY_INTERACTIVE |
        DUCKOS_POWER_ACTIVITY_AUDIO_REALTIME | DUCKOS_POWER_ACTIVITY_DEADLINE_PENDING |
        DUCKOS_POWER_ACTIVITY_USER_INPUT_PENDING | DUCKOS_POWER_ACTIVITY_THERMAL_CRITICAL;
    return sample->online_cpus != 0U && sample->runnable_threads == 0U &&
        sample->current_thread_active == 0U && sample->active_interrupts == 0U &&
        sample->pending_interrupts == 0U && sample->held_locks == 0U &&
        sample->preempt_depth == 0U && sample->dma_leases == 0U &&
        (activity->flags & blockers) == 0U &&
        sample->next_wakeup_ns > sample->monotonic_ns;
}

static void set_performance_bounds(duckos_power_decision *decision) {
    decision->min_performance_permille = 100U;
    switch (decision->profile) {
    case DUCKOS_POWER_PERFORMANCE: decision->min_performance_permille = 500U; decision->max_performance_permille = 1000U; break;
    case DUCKOS_POWER_ECO: decision->max_performance_permille = 750U; break;
    case DUCKOS_POWER_ULTRA_SURVIVAL: decision->max_performance_permille = 500U; break;
    case DUCKOS_POWER_THERMAL_GUARD: decision->max_performance_permille = 600U; break;
    case DUCKOS_POWER_BALANCED:
    default: decision->max_performance_permille = 1000U; break;
    }
}

duckos_power_status duckos_power_evaluate(
    duckos_power_manager *manager, const duckos_power_telemetry *sample,
    const duckos_power_activity *activity, duckos_power_decision *decision) {
    duckos_power_status valid;
    uint32_t pressure = 0U;
    int pressure_available;
    int thermal_valid;
    int battery_valid;
    int latency_sensitive;
    if (manager == NULL || sample == NULL || activity == NULL || decision == NULL ||
        manager->initialized == 0U || manager->abi_version != DUCKOS_POWER_ABI_VERSION)
        return DUCKOS_POWER_INVALID_ARGUMENT;
    valid = telemetry_validate(manager, sample, 1);
    if (valid != DUCKOS_POWER_OK) return valid;
    if ((activity->flags & ~ACTIVITY_MASK) != 0U ||
        activity->owned_background_workers > DUCKOS_POWER_MAX_OWNED_WORKERS)
        return DUCKOS_POWER_INVALID_ARGUMENT;
    if (manager->next_decision_sequence == UINT64_MAX ||
        manager->next_decision_sequence == 0U) return DUCKOS_POWER_INVALID_STATE;

    zero_bytes(decision, (uint32_t)sizeof(*decision));
    decision->sequence = manager->next_decision_sequence++;
    decision->manager_generation = manager->generation;
    decision->change_mask = DUCKOS_POWER_CHANGE_PROFILE | DUCKOS_POWER_CHANGE_TIMER_SLACK;
    pressure_available = calculate_pressure(sample, &pressure);
    if (pressure_available != 0) {
        decision->pressure_valid = 1U;
        decision->pressure_permille = pressure;
    }
    thermal_valid = (sample->valid_metrics & DUCKOS_POWER_METRIC_THERMAL) != 0U;
    battery_valid = (sample->valid_metrics & DUCKOS_POWER_METRIC_BATTERY) != 0U;
    latency_sensitive = (activity->flags & (
        DUCKOS_POWER_ACTIVITY_INTERACTIVE | DUCKOS_POWER_ACTIVITY_AUDIO_REALTIME |
        DUCKOS_POWER_ACTIVITY_DEADLINE_PENDING | DUCKOS_POWER_ACTIVITY_USER_INPUT_PENDING |
        DUCKOS_POWER_ACTIVITY_USER_REQUESTED_PERFORMANCE)) != 0U;

    if ((activity->flags & DUCKOS_POWER_ACTIVITY_THERMAL_CRITICAL) != 0U ||
        (thermal_valid != 0 && sample->thermal_pressure_permille >=
            manager->config.thermal_guard_permille)) {
        decision->profile = DUCKOS_POWER_THERMAL_GUARD;
        decision->reason_flags = DUCKOS_POWER_ACTIVITY_THERMAL_CRITICAL;
    } else if (latency_sensitive != 0) {
        decision->profile = DUCKOS_POWER_PERFORMANCE;
        decision->reason_flags = activity->flags;
    } else if (battery_valid != 0 && sample->battery_discharging != 0U &&
        sample->battery_remaining_permille <= manager->config.low_battery_permille) {
        decision->profile = DUCKOS_POWER_ULTRA_SURVIVAL;
    } else if (pressure_available != 0 &&
        pressure >= manager->config.eco_pressure_permille) {
        decision->profile = DUCKOS_POWER_ECO;
    } else {
        decision->profile = DUCKOS_POWER_BALANCED;
    }
    set_performance_bounds(decision);

    switch (decision->profile) {
    case DUCKOS_POWER_PERFORMANCE: decision->timer_slack_ns = 0U; break;
    case DUCKOS_POWER_ECO:
        decision->timer_slack_ns = UINT64_C(20000000);
        decision->worker_period_ns = UINT64_C(1000000000);
        decision->worker_budget_ns = UINT64_C(50000000);
        break;
    case DUCKOS_POWER_ULTRA_SURVIVAL:
        decision->timer_slack_ns = UINT64_C(100000000);
        decision->worker_period_ns = UINT64_C(5000000000);
        decision->worker_budget_ns = UINT64_C(25000000);
        break;
    case DUCKOS_POWER_THERMAL_GUARD:
        decision->timer_slack_ns = UINT64_C(5000000);
        decision->worker_period_ns = UINT64_C(1000000000);
        decision->worker_budget_ns = UINT64_C(10000000);
        break;
    case DUCKOS_POWER_BALANCED:
    default: decision->timer_slack_ns = UINT64_C(2000000); break;
    }
    if ((activity->flags & DUCKOS_POWER_ACTIVITY_DEADLINE_PENDING) != 0U)
        decision->timer_slack_ns = 0U;
    if (decision->timer_slack_ns >
        (uint64_t)manager->config.max_timer_slack_ms * NS_PER_MS)
        decision->timer_slack_ns =
            (uint64_t)manager->config.max_timer_slack_ms * NS_PER_MS;

    if (manager->config.owned_worker_quantization_enabled != 0U &&
        activity->owned_background_workers != 0U &&
        decision->worker_period_ns != 0U) {
        decision->change_mask |= DUCKOS_POWER_CHANGE_OWNED_WORKERS;
    } else {
        decision->worker_period_ns = 0U;
        decision->worker_budget_ns = 0U;
    }
    if (idle_safe(sample, activity) != 0) {
        const uint64_t window = sample->next_wakeup_ns - sample->monotonic_ns;
        decision->idle_depth = window >= manager->config.deep_idle_min_ns ?
            DUCKOS_POWER_IDLE_DEEP : DUCKOS_POWER_IDLE_HALT;
        decision->wake_deadline_ns = sample->next_wakeup_ns;
    }
    manager->last_telemetry_sequence = sample->sequence;
    return DUCKOS_POWER_OK;
}

static int decision_valid(
    const duckos_power_manager *manager, const duckos_power_decision *decision) {
    if (decision == NULL || decision->sequence == 0U ||
        decision->manager_generation != manager->generation ||
        decision->sequence >= manager->next_decision_sequence ||
        decision->profile > DUCKOS_POWER_THERMAL_GUARD ||
        decision->idle_depth > DUCKOS_POWER_IDLE_DEEP ||
        decision->pressure_valid > 1U ||
        decision->reserved[0] != 0U || decision->reserved[1] != 0U ||
        decision->reserved[2] != 0U || decision->pressure_permille > 1000U ||
        decision->min_performance_permille > decision->max_performance_permille ||
        decision->max_performance_permille > 1000U ||
        decision->timer_slack_ns >
            (uint64_t)manager->config.max_timer_slack_ms * NS_PER_MS ||
        decision->worker_budget_ns > decision->worker_period_ns ||
        (decision->change_mask & ~CHANGE_MASK) != 0U) return 0;
    if ((decision->change_mask & DUCKOS_POWER_CHANGE_OWNED_WORKERS) == 0U &&
        (decision->worker_period_ns != 0U || decision->worker_budget_ns != 0U))
        return 0;
    return 1;
}

duckos_power_status duckos_power_apply(
    duckos_power_manager *manager, const duckos_power_decision *decision,
    int user_confirmed) {
    duckos_power_status status;
    if (manager == NULL || manager->initialized == 0U ||
        (user_confirmed != 0 && user_confirmed != 1))
        return DUCKOS_POWER_INVALID_ARGUMENT;
    if (!decision_valid(manager, decision)) return DUCKOS_POWER_INVALID_ARGUMENT;
    if (decision->sequence <= manager->last_applied_sequence ||
        decision->sequence + 1U != manager->next_decision_sequence)
        return DUCKOS_POWER_STALE_SAMPLE;
    if (manager->config.automatic_apply_enabled == 0U && user_confirmed == 0)
        return DUCKOS_POWER_ACCESS_DENIED;
    if ((manager->platform.capabilities & DUCKOS_POWER_CAP_POLICY_APPLY) == 0U ||
        manager->platform.apply_policy == NULL) return DUCKOS_POWER_UNSUPPORTED;

    status = manager->platform.apply_policy(
        manager->platform.context, decision, &manager->last_applied_decision);
    if (status != DUCKOS_POWER_OK) {
        manager->failsafe_active = 1U;
        return DUCKOS_POWER_ADAPTER_FAILURE;
    }
    manager->active_profile = decision->profile;
    manager->last_applied_sequence = decision->sequence;
    manager->last_applied_decision = *decision;
    manager->failsafe_active = 0U;
    return DUCKOS_POWER_OK;
}

duckos_power_status duckos_power_enter_idle(
    duckos_power_manager *manager, uint32_t cpu_id,
    const duckos_power_telemetry *sample, const duckos_power_activity *activity) {
    duckos_power_idle_depth depth;
    uint64_t window;
    if (manager == NULL || manager->initialized == 0U || sample == NULL ||
        activity == NULL || cpu_id >= DUCKOS_POWER_MAX_CPUS ||
        (activity->flags & ~ACTIVITY_MASK) != 0U)
        return DUCKOS_POWER_INVALID_ARGUMENT;
    {
        const duckos_power_status status = telemetry_validate(manager, sample, 0);
        if (status != DUCKOS_POWER_OK) return status;
    }
    if (cpu_id >= sample->online_cpus || !idle_safe(sample, activity))
        return DUCKOS_POWER_INVALID_STATE;
    if (manager->platform.enter_idle == NULL) return DUCKOS_POWER_UNSUPPORTED;
    window = sample->next_wakeup_ns - sample->monotonic_ns;
    if (window >= manager->config.deep_idle_min_ns &&
        (manager->platform.capabilities & DUCKOS_POWER_CAP_IDLE_DEEP) != 0U) {
        depth = DUCKOS_POWER_IDLE_DEEP;
    } else if ((manager->platform.capabilities & DUCKOS_POWER_CAP_IDLE_HALT) != 0U) {
        depth = DUCKOS_POWER_IDLE_HALT;
    } else {
        return DUCKOS_POWER_UNSUPPORTED;
    }
    if (manager->platform.enter_idle(
        manager->platform.context, cpu_id, depth, sample->next_wakeup_ns) != DUCKOS_POWER_OK)
        return DUCKOS_POWER_ADAPTER_FAILURE;
    return DUCKOS_POWER_OK;
}

const char *duckos_power_status_name(duckos_power_status status) {
    switch (status) {
    case DUCKOS_POWER_OK: return "ok";
    case DUCKOS_POWER_INVALID_ARGUMENT: return "invalid-argument";
    case DUCKOS_POWER_INVALID_STATE: return "invalid-state";
    case DUCKOS_POWER_STALE_SAMPLE: return "stale-sample";
    case DUCKOS_POWER_ACCESS_DENIED: return "access-denied";
    case DUCKOS_POWER_UNSUPPORTED: return "unsupported";
    case DUCKOS_POWER_ADAPTER_FAILURE: return "adapter-failure";
    }
    return "unknown";
}
