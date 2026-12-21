#include "duckos/resources.h"

#define METRIC_MASK (DUCKOS_RESOURCE_METRIC_MEMORY | DUCKOS_RESOURCE_METRIC_CPU | \
    DUCKOS_RESOURCE_METRIC_IO | DUCKOS_RESOURCE_METRIC_NETWORK | \
    DUCKOS_RESOURCE_METRIC_THERMAL)
#define SUBSYSTEM_MASK (DUCKOS_RESOURCE_SUBSYSTEM_DISPLAY | \
    DUCKOS_RESOURCE_SUBSYSTEM_GPU_ACCEL | DUCKOS_RESOURCE_SUBSYSTEM_SWAP | \
    DUCKOS_RESOURCE_SUBSYSTEM_NETWORK | DUCKOS_RESOURCE_SUBSYSTEM_BLOCK_IO | \
    DUCKOS_RESOURCE_SUBSYSTEM_SERVICE_MANAGER | DUCKOS_RESOURCE_SUBSYSTEM_ACPI | \
    DUCKOS_RESOURCE_SUBSYSTEM_SMBIOS | DUCKOS_RESOURCE_SUBSYSTEM_RTC | \
    DUCKOS_RESOURCE_SUBSYSTEM_HIGHRES_TIMER | DUCKOS_RESOURCE_SUBSYSTEM_IOMMU | \
    DUCKOS_RESOURCE_SUBSYSTEM_SECURITY_ACCEL | DUCKOS_RESOURCE_SUBSYSTEM_VIRTUALIZATION)
#define ACTION_MASK (DUCKOS_RESOURCE_ACTION_PRESERVE_KERNEL_RESERVE | \
    DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT | \
    DUCKOS_RESOURCE_ACTION_THROTTLE_OWNED_WORKERS | \
    DUCKOS_RESOURCE_ACTION_BATCH_BACKGROUND_IO | \
    DUCKOS_RESOURCE_ACTION_NETWORK_BACKPRESSURE | \
    DUCKOS_RESOURCE_ACTION_DEFER_BACKGROUND_SYNC | \
    DUCKOS_RESOURCE_ACTION_HEADLESS_PROFILE | \
    DUCKOS_RESOURCE_ACTION_CPU_RENDER_FALLBACK | \
    DUCKOS_RESOURCE_ACTION_NO_SWAP_GUARD | \
    DUCKOS_RESOURCE_ACTION_OFFLINE_QUEUE | \
    DUCKOS_RESOURCE_ACTION_VOLATILE_LOG_POLICY | \
    DUCKOS_RESOURCE_ACTION_ON_DEMAND_SERVICES)

static void zero_bytes(void *object, unsigned long size) {
    unsigned char *bytes = (unsigned char *)object;
    for (unsigned long index = 0UL; index < size; ++index) {
        bytes[index] = 0U;
    }
}

static int permille_valid(uint32_t value) {
    return value <= 1000U;
}

static uint64_t pages_at_permille(uint64_t pages, uint32_t permille) {
    const uint64_t whole = pages / 1000U;
    const uint64_t remainder = pages % 1000U;
    return whole * (uint64_t)permille +
        (remainder * (uint64_t)permille + 999U) / 1000U;
}

static uint32_t ratio_permille(uint64_t numerator, uint64_t denominator) {
    if (denominator == 0U || numerator == 0U) return 0U;
    if (numerator >= denominator) return 1000U;
    /* The denominator is bounded by the physical page count, and numerator
       is smaller than denominator. The split keeps the multiplication safe. */
    const uint64_t whole = numerator / denominator;
    const uint64_t remainder = numerator % denominator;
    return (uint32_t)(whole * 1000U +
        (remainder * 1000U) / denominator);
}

static int config_valid(const duckos_resource_config *config) {
    return config != NULL &&
        config->reserve_permille <= config->low_watermark_permille &&
        config->low_watermark_permille <= config->high_watermark_permille &&
        config->high_watermark_permille <= 1000U &&
        config->cpu_high_permille <= 1000U &&
        config->io_high_permille <= 1000U &&
        config->network_high_permille <= 1000U &&
        config->thermal_critical_permille <= 1000U &&
        config->recovery_samples != 0U &&
        config->recovery_samples <= 32U &&
        config->automatic_apply_enabled <= 1U &&
        config->reserved[0] == 0U &&
        config->reserved[1] == 0U &&
        config->reserved[2] == 0U;
}

static int platform_valid(const duckos_resource_platform_ops *platform) {
    if (platform == NULL) return 1;
    if ((platform->capabilities & ~DUCKOS_RESOURCE_CAP_APPLY_POLICY) != 0U) {
        return 0;
    }
    return (((platform->capabilities & DUCKOS_RESOURCE_CAP_APPLY_POLICY) != 0U) ==
        (platform->apply_policy != NULL));
}

void duckos_resource_config_default(duckos_resource_config *config) {
    if (config == NULL) return;
    zero_bytes(config, (unsigned long)sizeof(*config));
    config->reserve_permille = 50U;
    config->low_watermark_permille = 100U;
    config->high_watermark_permille = 200U;
    config->cpu_high_permille = 900U;
    config->io_high_permille = 900U;
    config->network_high_permille = 900U;
    config->thermal_critical_permille = 950U;
    config->recovery_samples = 2U;
}

duckos_resource_status duckos_resource_manager_init(
    duckos_resource_manager *manager,
    const duckos_resource_config *config,
    const duckos_resource_platform_ops *platform) {
    duckos_resource_config defaults;
    if (manager == NULL) return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    duckos_resource_config_default(&defaults);
    if (!config_valid(config == NULL ? &defaults : config) ||
        !platform_valid(platform)) {
        return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    }

    zero_bytes(manager, (unsigned long)sizeof(*manager));
    manager->abi_version = DUCKOS_RESOURCE_ABI_VERSION;
    manager->generation = 1U;
    manager->next_decision_sequence = 1U;
    manager->initialized = 1U;
    manager->active_pressure = DUCKOS_RESOURCE_NORMAL;
    manager->config = config == NULL ? defaults : *config;
    if (platform != NULL) manager->platform = *platform;
    manager->last_applied_decision.manager_generation = manager->generation;
    manager->last_applied_decision.pressure = DUCKOS_RESOURCE_NORMAL;
    return DUCKOS_RESOURCE_OK;
}

static duckos_resource_status sample_validate(
    const duckos_resource_manager *manager,
    const duckos_resource_sample *sample) {
    if (manager == NULL || sample == NULL || sample->sequence == 0U ||
        (sample->valid_metrics & ~METRIC_MASK) != 0U ||
        (sample->known_subsystems & ~SUBSYSTEM_MASK) != 0U ||
        (sample->available_subsystems & ~sample->known_subsystems) != 0U) {
        return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    }
    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_MEMORY) != 0U) {
        if (sample->memory_total_pages == 0U ||
            sample->memory_free_pages > sample->memory_total_pages ||
            sample->memory_total_pages > UINT64_MAX / 1000U) {
            return DUCKOS_RESOURCE_INVALID_ARGUMENT;
        }
    }
    if (((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_CPU) != 0U &&
         !permille_valid(sample->cpu_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_IO) != 0U &&
         !permille_valid(sample->io_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_NETWORK) != 0U &&
         !permille_valid(sample->network_pressure_permille)) ||
        ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_THERMAL) != 0U &&
         !permille_valid(sample->thermal_pressure_permille))) {
        return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    }
    if (sample->sequence <= manager->last_sample_sequence) {
        return DUCKOS_RESOURCE_STALE_SAMPLE;
    }
    return DUCKOS_RESOURCE_OK;
}

static void derive_subsystem_policy(duckos_resource_decision *decision) {
    const uint32_t missing = decision->known_subsystems &
        ~decision->available_subsystems;

    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_DISPLAY) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_HEADLESS;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_HEADLESS_PROFILE;
    }
    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_GPU_ACCEL) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_CPU_RENDER;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_CPU_RENDER_FALLBACK;
    }
    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_SWAP) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_NO_SWAP;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_NO_SWAP_GUARD;
    }
    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_NETWORK) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_OFFLINE;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_OFFLINE_QUEUE;
    }
    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_BLOCK_IO) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_NO_BLOCK_IO;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_VOLATILE_LOG_POLICY;
    }
    if ((missing & DUCKOS_RESOURCE_SUBSYSTEM_SERVICE_MANAGER) != 0U) {
        decision->degraded_flags |= DUCKOS_RESOURCE_DEGRADED_NO_SERVICE_MANAGER;
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_ON_DEMAND_SERVICES;
    }
    if (missing != 0U) {
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_SUBSYSTEM_MISSING;
    }
}

static duckos_resource_pressure sample_pressure(
    const duckos_resource_manager *manager,
    const duckos_resource_sample *sample,
    duckos_resource_decision *decision) {
    duckos_resource_pressure pressure = DUCKOS_RESOURCE_NORMAL;

    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_MEMORY) != 0U) {
        const uint64_t total = sample->memory_total_pages;
        const uint64_t free_pages = sample->memory_free_pages;
        const uint64_t used_pages = total - free_pages;
        decision->memory_pressure_valid = 1U;
        decision->memory_pressure_permille = ratio_permille(used_pages, total);
        decision->memory_total_pages = total;
        decision->memory_free_pages = free_pages;
        decision->memory_reserved_pages = sample->memory_reserved_pages;
        decision->memory_reserve_target_pages =
            pages_at_permille(total, manager->config.reserve_permille);
        decision->memory_low_watermark_pages =
            pages_at_permille(total, manager->config.low_watermark_permille);
        decision->memory_high_watermark_pages =
            pages_at_permille(total, manager->config.high_watermark_permille);
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_MEMORY;

        if (free_pages <= decision->memory_reserve_target_pages) {
            pressure = DUCKOS_RESOURCE_CRITICAL;
        } else if (free_pages <= decision->memory_low_watermark_pages) {
            pressure = DUCKOS_RESOURCE_HIGH;
        } else if (free_pages <= decision->memory_high_watermark_pages) {
            pressure = DUCKOS_RESOURCE_ELEVATED;
        }
    }

    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_CPU) != 0U) {
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_CPU;
        if (sample->cpu_pressure_permille >= manager->config.cpu_high_permille &&
            pressure < DUCKOS_RESOURCE_HIGH) {
            pressure = DUCKOS_RESOURCE_HIGH;
        } else if (sample->cpu_pressure_permille >= 800U &&
                   pressure < DUCKOS_RESOURCE_ELEVATED) {
            pressure = DUCKOS_RESOURCE_ELEVATED;
        }
    }
    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_IO) != 0U) {
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_IO;
        if (sample->io_pressure_permille >= manager->config.io_high_permille &&
            pressure < DUCKOS_RESOURCE_HIGH) {
            pressure = DUCKOS_RESOURCE_HIGH;
        } else if (sample->io_pressure_permille >= 800U &&
                   pressure < DUCKOS_RESOURCE_ELEVATED) {
            pressure = DUCKOS_RESOURCE_ELEVATED;
        }
    }
    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_NETWORK) != 0U) {
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_NETWORK;
        if (sample->network_pressure_permille >= manager->config.network_high_permille &&
            pressure < DUCKOS_RESOURCE_HIGH) {
            pressure = DUCKOS_RESOURCE_HIGH;
        } else if (sample->network_pressure_permille >= 800U &&
                   pressure < DUCKOS_RESOURCE_ELEVATED) {
            pressure = DUCKOS_RESOURCE_ELEVATED;
        }
    }
    if ((sample->valid_metrics & DUCKOS_RESOURCE_METRIC_THERMAL) != 0U) {
        decision->reason_flags |= DUCKOS_RESOURCE_REASON_THERMAL;
        if (sample->thermal_pressure_permille >=
            manager->config.thermal_critical_permille) {
            pressure = DUCKOS_RESOURCE_CRITICAL;
        } else if (sample->thermal_pressure_permille >= 850U &&
                   pressure < DUCKOS_RESOURCE_HIGH) {
            pressure = DUCKOS_RESOURCE_HIGH;
        }
    }
    return pressure;
}

static duckos_resource_pressure apply_hysteresis(
    duckos_resource_manager *manager,
    duckos_resource_pressure requested) {
    if (requested > manager->active_pressure) {
        manager->active_pressure = requested;
        manager->recovery_streak = 0U;
    } else if (requested < manager->active_pressure) {
        if (manager->recovery_streak < manager->config.recovery_samples) {
            ++manager->recovery_streak;
        }
        if (manager->recovery_streak >= manager->config.recovery_samples) {
            manager->active_pressure =
                (duckos_resource_pressure)(manager->active_pressure - 1);
            manager->recovery_streak = 0U;
        }
    } else {
        manager->recovery_streak = 0U;
    }
    return manager->active_pressure;
}

static void derive_pressure_actions(duckos_resource_decision *decision) {
    switch (decision->pressure) {
    case DUCKOS_RESOURCE_CRITICAL:
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_PRESERVE_KERNEL_RESERVE |
            DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT |
            DUCKOS_RESOURCE_ACTION_THROTTLE_OWNED_WORKERS |
            DUCKOS_RESOURCE_ACTION_BATCH_BACKGROUND_IO |
            DUCKOS_RESOURCE_ACTION_NETWORK_BACKPRESSURE |
            DUCKOS_RESOURCE_ACTION_DEFER_BACKGROUND_SYNC;
        break;
    case DUCKOS_RESOURCE_HIGH:
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_PRESERVE_KERNEL_RESERVE |
            DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT |
            DUCKOS_RESOURCE_ACTION_THROTTLE_OWNED_WORKERS |
            DUCKOS_RESOURCE_ACTION_BATCH_BACKGROUND_IO |
            DUCKOS_RESOURCE_ACTION_NETWORK_BACKPRESSURE |
            DUCKOS_RESOURCE_ACTION_DEFER_BACKGROUND_SYNC;
        break;
    case DUCKOS_RESOURCE_ELEVATED:
        decision->action_flags |= DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT |
            DUCKOS_RESOURCE_ACTION_BATCH_BACKGROUND_IO |
            DUCKOS_RESOURCE_ACTION_DEFER_BACKGROUND_SYNC;
        break;
    case DUCKOS_RESOURCE_NORMAL:
    default:
        break;
    }
}

duckos_resource_status duckos_resource_evaluate(
    duckos_resource_manager *manager,
    const duckos_resource_sample *sample,
    duckos_resource_decision *decision) {
    duckos_resource_status status;
    duckos_resource_pressure requested;

    if (manager == NULL || sample == NULL || decision == NULL ||
        manager->initialized == 0U ||
        manager->abi_version != DUCKOS_RESOURCE_ABI_VERSION) {
        return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    }
    status = sample_validate(manager, sample);
    if (status != DUCKOS_RESOURCE_OK) return status;
    if (manager->next_decision_sequence == 0U ||
        manager->next_decision_sequence == UINT64_MAX) {
        return DUCKOS_RESOURCE_INVALID_STATE;
    }

    zero_bytes(decision, (unsigned long)sizeof(*decision));
    decision->sequence = manager->next_decision_sequence++;
    decision->manager_generation = manager->generation;
    decision->known_subsystems = sample->known_subsystems;
    decision->available_subsystems = sample->available_subsystems;

    requested = sample_pressure(manager, sample, decision);
    decision->pressure = apply_hysteresis(manager, requested);
    derive_pressure_actions(decision);
    derive_subsystem_policy(decision);

    manager->last_sample_sequence = sample->sequence;
    return DUCKOS_RESOURCE_OK;
}

static int decision_valid(
    const duckos_resource_manager *manager,
    const duckos_resource_decision *decision) {
    if (decision == NULL || decision->sequence == 0U ||
        decision->manager_generation != manager->generation ||
        decision->sequence >= manager->next_decision_sequence ||
        decision->pressure > DUCKOS_RESOURCE_CRITICAL ||
        decision->memory_pressure_valid > 1U ||
        decision->reserved[0] != 0U || decision->reserved[1] != 0U ||
        decision->reserved[2] != 0U ||
        decision->memory_pressure_permille > 1000U ||
        (decision->known_subsystems & ~SUBSYSTEM_MASK) != 0U ||
        (decision->available_subsystems & ~decision->known_subsystems) != 0U ||
        (decision->action_flags & ~ACTION_MASK) != 0U) {
        return 0;
    }
    if (decision->memory_pressure_valid != 0U &&
        (decision->memory_total_pages == 0U ||
         decision->memory_free_pages > decision->memory_total_pages)) {
        return 0;
    }
    return 1;
}

duckos_resource_status duckos_resource_apply(
    duckos_resource_manager *manager,
    const duckos_resource_decision *decision,
    int user_confirmed) {
    duckos_resource_status status;
    if (manager == NULL || manager->initialized == 0U ||
        (user_confirmed != 0 && user_confirmed != 1)) {
        return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    }
    if (!decision_valid(manager, decision)) return DUCKOS_RESOURCE_INVALID_ARGUMENT;
    if (decision->sequence <= manager->last_applied_sequence ||
        decision->sequence + 1U != manager->next_decision_sequence) {
        return DUCKOS_RESOURCE_STALE_SAMPLE;
    }
    if (manager->config.automatic_apply_enabled == 0U && user_confirmed == 0) {
        return DUCKOS_RESOURCE_ACCESS_DENIED;
    }
    if ((manager->platform.capabilities & DUCKOS_RESOURCE_CAP_APPLY_POLICY) == 0U ||
        manager->platform.apply_policy == NULL) {
        return DUCKOS_RESOURCE_UNSUPPORTED;
    }

    status = manager->platform.apply_policy(
        manager->platform.context, decision, &manager->last_applied_decision);
    if (status != DUCKOS_RESOURCE_OK) {
        manager->failsafe_active = 1U;
        return DUCKOS_RESOURCE_ADAPTER_FAILURE;
    }

    manager->last_applied_sequence = decision->sequence;
    manager->last_applied_decision = *decision;
    manager->failsafe_active = 0U;
    return DUCKOS_RESOURCE_OK;
}

const char *duckos_resource_status_name(duckos_resource_status status) {
    switch (status) {
    case DUCKOS_RESOURCE_OK: return "ok";
    case DUCKOS_RESOURCE_INVALID_ARGUMENT: return "invalid-argument";
    case DUCKOS_RESOURCE_INVALID_STATE: return "invalid-state";
    case DUCKOS_RESOURCE_STALE_SAMPLE: return "stale-sample";
    case DUCKOS_RESOURCE_ACCESS_DENIED: return "access-denied";
    case DUCKOS_RESOURCE_UNSUPPORTED: return "unsupported";
    case DUCKOS_RESOURCE_ADAPTER_FAILURE: return "adapter-failure";
    }
    return "unknown";
}

const char *duckos_resource_pressure_name(duckos_resource_pressure pressure) {
    switch (pressure) {
    case DUCKOS_RESOURCE_NORMAL: return "normal";
    case DUCKOS_RESOURCE_ELEVATED: return "elevated";
    case DUCKOS_RESOURCE_HIGH: return "high";
    case DUCKOS_RESOURCE_CRITICAL: return "critical";
    }
    return "unknown";
}
