#include "fault_guard.h"

#include <limits.h>

#define DAK_FAULT_KNOWN_OBSERVATION_FLAGS ( \
    DAK_FAULT_OBSERVATION_HAS_FAULT | \
    DAK_FAULT_OBSERVATION_RECOVERABLE | \
    DAK_FAULT_OBSERVATION_INTEGRITY_UNTRUSTED | \
    DAK_FAULT_OBSERVATION_ALTERNATE_BOOT_VALIDATED)

#define DAK_FAULT_KNOWN_WARNING_FLAGS ( \
    DAK_FAULT_WARNING_MEMORY_LOW | \
    DAK_FAULT_WARNING_MEMORY_CRITICAL | \
    DAK_FAULT_WARNING_CPU_SATURATED | \
    DAK_FAULT_WARNING_IO_SATURATED | \
    DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT | \
    DAK_FAULT_WARNING_STORAGE_MEDIA_DEGRADED | \
    DAK_FAULT_WARNING_FILESYSTEM_INTEGRITY | \
    DAK_FAULT_WARNING_DEVICE_TIMEOUTS | \
    DAK_FAULT_WARNING_NETWORK_FLAPPING | \
    DAK_FAULT_WARNING_CLOCK_UNTRUSTED | \
    DAK_FAULT_WARNING_CERTIFICATE_NEAR_EXPIRY | \
    DAK_FAULT_WARNING_QUEUE_NEAR_LIMIT | \
    DAK_FAULT_WARNING_POWER_LOW)

static void clear_decision(dak_fault_decision_v1 *decision) {
    decision->struct_size = (uint32_t)sizeof(*decision);
    decision->version = DAK_FAULT_GUARD_VERSION;
    decision->sequence = 0u;
    decision->raw_code = 0u;
    decision->actions = 0u;
    decision->retry_after_ticks = 0u;
    decision->repeat_count = 0u;
    decision->severity = DAK_FAULT_SEVERITY_INFO;
    decision->source = DAK_FAULT_SOURCE_UNKNOWN;
    decision->domain = DAK_FAULT_DOMAIN_UNKNOWN;
    decision->fault_recorded = 0u;
    decision->operator_required = 0u;
    decision->warning_only = 0u;
    decision->reserved = 0u;
}

static void fail_closed_decision(dak_fault_decision_v1 *decision) {
    decision->actions = DAK_FAULT_ACTION_DENY_OPERATION |
        DAK_FAULT_ACTION_PRESERVE_EVIDENCE |
        DAK_FAULT_ACTION_REQUIRE_OPERATOR;
    decision->operator_required = 1u;
}

static int observation_valid(const dak_fault_observation_v1 *observation) {
    const int has_fault = (observation->flags & DAK_FAULT_OBSERVATION_HAS_FAULT) != 0u;
    if (observation->struct_size != sizeof(*observation) ||
        observation->version != DAK_FAULT_GUARD_VERSION ||
        observation->observed_at_ticks == 0u || observation->subject_id == 0u ||
        observation->code_namespace > DAK_FAULT_NS_DUCK_NATIVE ||
        observation->source > DAK_FAULT_SOURCE_RUNTIME ||
        observation->domain > DAK_FAULT_DOMAIN_RUNTIME ||
        observation->severity < DAK_FAULT_SEVERITY_INFO ||
        observation->severity > DAK_FAULT_SEVERITY_FATAL ||
        (observation->warning_flags & (uint32_t)~(uint32_t)DAK_FAULT_KNOWN_WARNING_FLAGS) != 0u ||
        (observation->flags & (uint32_t)~(uint32_t)DAK_FAULT_KNOWN_OBSERVATION_FLAGS) != 0u) {
        return 0;
    }
    if (has_fault) {
        if (observation->severity < DAK_FAULT_SEVERITY_ERROR) return 0;
    } else if ((observation->flags & (uint32_t)~(uint32_t)DAK_FAULT_OBSERVATION_HAS_FAULT) != 0u ||
               observation->raw_code != 0u ||
               observation->severity > DAK_FAULT_SEVERITY_WARNING ||
               observation->warning_flags == 0u) {
        return 0;
    }
    if ((observation->flags & DAK_FAULT_OBSERVATION_ALTERNATE_BOOT_VALIDATED) != 0u &&
        observation->source != DAK_FAULT_SOURCE_BOOT &&
        observation->source != DAK_FAULT_SOURCE_FIRMWARE) return 0;
    return 1;
}

static int guard_history_valid(const dak_fault_guard_v1 *guard) {
    if ((guard->history_count == 0u && guard->history_next != 0u) ||
        (guard->history_count < DAK_FAULT_GUARD_HISTORY_CAPACITY &&
         guard->history_next != guard->history_count)) {
        return 0;
    }
    for (uint32_t index = 0u; index < guard->history_count; ++index) {
        const dak_fault_history_entry *entry = &guard->history[index];
        if (entry->observed_at_ticks == 0u || entry->subject_id == 0u ||
            entry->observed_at_ticks > guard->last_observed_ticks ||
            entry->source > DAK_FAULT_SOURCE_RUNTIME ||
            entry->domain > DAK_FAULT_DOMAIN_RUNTIME) {
            return 0;
        }
    }
    return 1;
}

static void require_operator(dak_fault_decision_v1 *decision) {
    decision->actions |= DAK_FAULT_ACTION_REQUIRE_OPERATOR;
    decision->operator_required = 1u;
}

static void apply_warning_policy(uint32_t flags, dak_fault_decision_v1 *decision) {
    if ((flags & DAK_FAULT_WARNING_MEMORY_LOW) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
    }
    if ((flags & DAK_FAULT_WARNING_MEMORY_CRITICAL) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND |
            DAK_FAULT_ACTION_STOP_NONCRITICAL;
    }
    if ((flags & DAK_FAULT_WARNING_CPU_SATURATED) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
    }
    if ((flags & DAK_FAULT_WARNING_IO_SATURATED) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_IO_BACKPRESSURE;
    }
    if ((flags & DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_THERMAL_THROTTLE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
    }
    if ((flags & DAK_FAULT_WARNING_STORAGE_MEDIA_DEGRADED) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_IO_BACKPRESSURE |
            DAK_FAULT_ACTION_STOP_NONCRITICAL;
    }
    if ((flags & DAK_FAULT_WARNING_FILESYSTEM_INTEGRITY) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_STOP_NEW_WRITES |
            DAK_FAULT_ACTION_FORCE_READ_ONLY |
            DAK_FAULT_ACTION_PRESERVE_EVIDENCE;
        require_operator(decision);
    }
    if ((flags & DAK_FAULT_WARNING_DEVICE_TIMEOUTS) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_FALLBACK_BACKEND;
    }
    if ((flags & DAK_FAULT_WARNING_NETWORK_FLAPPING) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_NETWORK_BACKOFF |
            DAK_FAULT_ACTION_PRESERVE_LOCAL_QUEUE;
    }
    if ((flags & DAK_FAULT_WARNING_CLOCK_UNTRUSTED) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_DEFER_WALLCLOCK_TASKS;
    }
    if ((flags & DAK_FAULT_WARNING_CERTIFICATE_NEAR_EXPIRY) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_NOTIFY_OPERATOR;
    }
    if ((flags & DAK_FAULT_WARNING_QUEUE_NEAR_LIMIT) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_IO_BACKPRESSURE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
    }
    if ((flags & DAK_FAULT_WARNING_POWER_LOW) != 0u) {
        decision->actions |= DAK_FAULT_ACTION_LOW_POWER_PROFILE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
    }
}

static uint32_t count_repeats(const dak_fault_guard_v1 *guard,
    const dak_fault_observation_v1 *observation) {
    uint32_t repeats = 0u;
    for (uint32_t index = 0u; index < guard->history_count; ++index) {
        const dak_fault_history_entry *entry = &guard->history[index];
        if (entry->subject_id == observation->subject_id &&
            entry->source == observation->source &&
            entry->domain == observation->domain &&
            observation->observed_at_ticks >= entry->observed_at_ticks &&
            observation->observed_at_ticks - entry->observed_at_ticks <=
                guard->repeat_window_ticks) {
            if (repeats != UINT32_MAX) ++repeats;
        }
    }
    return repeats == UINT32_MAX ? UINT32_MAX : repeats + 1u;
}

static void record_fault(dak_fault_guard_v1 *guard,
    const dak_fault_observation_v1 *observation) {
    dak_fault_history_entry *entry = &guard->history[guard->history_next];
    entry->observed_at_ticks = observation->observed_at_ticks;
    entry->subject_id = observation->subject_id;
    entry->source = observation->source;
    entry->domain = observation->domain;
    guard->history_next = (guard->history_next + 1u) % DAK_FAULT_GUARD_HISTORY_CAPACITY;
    if (guard->history_count < DAK_FAULT_GUARD_HISTORY_CAPACITY) ++guard->history_count;
}

static uint64_t backoff_ticks(const dak_fault_guard_v1 *guard, uint32_t repeat_count) {
    uint64_t delay = guard->base_backoff_ticks;
    uint32_t doublings = repeat_count > 0u ? repeat_count - 1u : 0u;
    while (doublings != 0u && delay < guard->max_backoff_ticks) {
        if (delay > guard->max_backoff_ticks / 2u) {
            delay = guard->max_backoff_ticks;
        } else {
            delay *= 2u;
        }
        --doublings;
    }
    return delay > guard->max_backoff_ticks ? guard->max_backoff_ticks : delay;
}

static int source_is_device(dak_fault_source source) {
    return source == DAK_FAULT_SOURCE_DRIVER ||
        source == DAK_FAULT_SOURCE_GRAPHICS ||
        source == DAK_FAULT_SOURCE_AUDIO ||
        source == DAK_FAULT_SOURCE_INPUT;
}

static void apply_fault_policy(const dak_fault_guard_v1 *guard,
    const dak_fault_observation_v1 *observation,
    dak_fault_decision_v1 *decision) {
    const int critical = observation->severity >= DAK_FAULT_SEVERITY_CRITICAL;
    const int fatal = observation->severity == DAK_FAULT_SEVERITY_FATAL;
    const int recoverable =
        (observation->flags & DAK_FAULT_OBSERVATION_RECOVERABLE) != 0u;
    const int untrusted =
        (observation->flags & DAK_FAULT_OBSERVATION_INTEGRITY_UNTRUSTED) != 0u;
    const int repeated = decision->repeat_count >= guard->repeat_threshold;
    const int alternate_boot =
        (observation->flags & DAK_FAULT_OBSERVATION_ALTERNATE_BOOT_VALIDATED) != 0u;

    decision->actions |= DAK_FAULT_ACTION_PRESERVE_EVIDENCE |
        DAK_FAULT_ACTION_NOTIFY_OPERATOR;

    if (observation->source == DAK_FAULT_SOURCE_SECURITY ||
        observation->domain == DAK_FAULT_DOMAIN_SECURITY) {
        decision->actions |= DAK_FAULT_ACTION_DENY_OPERATION |
            DAK_FAULT_ACTION_QUARANTINE;
        require_operator(decision);
        return;
    }

    if (observation->source == DAK_FAULT_SOURCE_FIRMWARE ||
        observation->source == DAK_FAULT_SOURCE_BOOT ||
        observation->domain == DAK_FAULT_DOMAIN_BOOT) {
        if (alternate_boot) {
            decision->actions |= DAK_FAULT_ACTION_BOOT_ROLLBACK;
        } else {
            decision->actions |= DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT;
        }
        require_operator(decision);
        return;
    }

    if (observation->source == DAK_FAULT_SOURCE_KERNEL) {
        decision->actions |= DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT;
        if (observation->domain == DAK_FAULT_DOMAIN_MEMORY) {
            decision->actions |= DAK_FAULT_ACTION_STOP_NONCRITICAL;
        }
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_STORAGE ||
        observation->domain == DAK_FAULT_DOMAIN_FILESYSTEM ||
        observation->source == DAK_FAULT_SOURCE_STORAGE) {
        decision->actions |= DAK_FAULT_ACTION_STOP_NEW_WRITES |
            DAK_FAULT_ACTION_IO_BACKPRESSURE;
        if (critical || untrusted ||
            observation->domain == DAK_FAULT_DOMAIN_FILESYSTEM) {
            decision->actions |= DAK_FAULT_ACTION_FORCE_READ_ONLY;
            require_operator(decision);
        }
        return;
    }

    if (untrusted) {
        decision->actions |= DAK_FAULT_ACTION_DENY_OPERATION |
            DAK_FAULT_ACTION_QUARANTINE;
        require_operator(decision);
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_MEMORY) {
        decision->actions |= DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
        if (critical) decision->actions |= DAK_FAULT_ACTION_STOP_NONCRITICAL;
        if (fatal) decision->actions |= DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT;
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_POWER ||
        observation->domain == DAK_FAULT_DOMAIN_PROCESSOR) {
        decision->actions |= DAK_FAULT_ACTION_THERMAL_THROTTLE |
            DAK_FAULT_ACTION_THROTTLE_BACKGROUND;
        if (critical) decision->actions |= DAK_FAULT_ACTION_STOP_NONCRITICAL;
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_NETWORK ||
        observation->source == DAK_FAULT_SOURCE_NETWORK) {
        decision->actions |= DAK_FAULT_ACTION_NETWORK_BACKOFF |
            DAK_FAULT_ACTION_PRESERVE_LOCAL_QUEUE;
        if (repeated) {
            decision->retry_after_ticks = guard->max_backoff_ticks;
        } else if (recoverable) {
            decision->retry_after_ticks = backoff_ticks(guard, decision->repeat_count);
        }
        return;
    }

    if (source_is_device((dak_fault_source)observation->source) ||
        observation->domain == DAK_FAULT_DOMAIN_DEVICE ||
        observation->domain == DAK_FAULT_DOMAIN_GRAPHICS ||
        observation->domain == DAK_FAULT_DOMAIN_AUDIO ||
        observation->domain == DAK_FAULT_DOMAIN_INPUT) {
        decision->actions |= DAK_FAULT_ACTION_FALLBACK_BACKEND;
        if (repeated) {
            decision->actions |= DAK_FAULT_ACTION_DISABLE_DEVICE |
                DAK_FAULT_ACTION_QUARANTINE;
            require_operator(decision);
        } else if (recoverable) {
            decision->actions |= DAK_FAULT_ACTION_BOUNDED_RESTART;
            decision->retry_after_ticks = backoff_ticks(guard, decision->repeat_count);
        }
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_SERVICE ||
        observation->domain == DAK_FAULT_DOMAIN_PACKAGE ||
        observation->domain == DAK_FAULT_DOMAIN_RUNTIME ||
        observation->source == DAK_FAULT_SOURCE_SERVICE ||
        observation->source == DAK_FAULT_SOURCE_APPLICATION ||
        observation->source == DAK_FAULT_SOURCE_PACKAGE ||
        observation->source == DAK_FAULT_SOURCE_RUNTIME) {
        if (repeated || !recoverable) {
            decision->actions |= DAK_FAULT_ACTION_QUARANTINE;
            require_operator(decision);
        } else {
            decision->actions |= DAK_FAULT_ACTION_BOUNDED_RESTART;
            decision->retry_after_ticks = backoff_ticks(guard, decision->repeat_count);
        }
        return;
    }

    if (observation->domain == DAK_FAULT_DOMAIN_VIRTUALIZATION ||
        observation->source == DAK_FAULT_SOURCE_VIRTUALIZATION) {
        decision->actions |= DAK_FAULT_ACTION_FALLBACK_BACKEND;
        if (repeated || !recoverable) {
            decision->actions |= DAK_FAULT_ACTION_QUARANTINE;
            require_operator(decision);
        } else {
            decision->actions |= DAK_FAULT_ACTION_BOUNDED_RESTART;
            decision->retry_after_ticks = backoff_ticks(guard, decision->repeat_count);
        }
        return;
    }

    /* Unknown categories never get an optimistic retry or an implicit allow. */
    decision->actions |= DAK_FAULT_ACTION_DENY_OPERATION;
    require_operator(decision);
}

dak_fault_guard_status dak_fault_guard_init(
    dak_fault_guard_v1 *guard,
    uint32_t repeat_threshold,
    uint64_t repeat_window_ticks,
    uint64_t base_backoff_ticks,
    uint64_t max_backoff_ticks) {
    if (guard == NULL || repeat_threshold < 2u ||
        repeat_threshold > DAK_FAULT_GUARD_HISTORY_CAPACITY ||
        repeat_window_ticks == 0u || repeat_window_ticks > DAK_FAULT_GUARD_MAX_WINDOW_TICKS ||
        base_backoff_ticks == 0u || max_backoff_ticks < base_backoff_ticks ||
        max_backoff_ticks > DAK_FAULT_GUARD_MAX_BACKOFF_TICKS) {
        return DAK_FAULT_GUARD_INVALID_ARGUMENT;
    }

    guard->struct_size = (uint32_t)sizeof(*guard);
    guard->version = DAK_FAULT_GUARD_VERSION;
    guard->repeat_threshold = repeat_threshold;
    guard->history_count = 0u;
    guard->history_next = 0u;
    guard->reserved = 0u;
    guard->repeat_window_ticks = repeat_window_ticks;
    guard->base_backoff_ticks = base_backoff_ticks;
    guard->max_backoff_ticks = max_backoff_ticks;
    guard->next_sequence = 1u;
    guard->last_observed_ticks = 0u;
    for (uint32_t index = 0u; index < DAK_FAULT_GUARD_HISTORY_CAPACITY; ++index) {
        guard->history[index].observed_at_ticks = 0u;
        guard->history[index].subject_id = 0u;
        guard->history[index].source = DAK_FAULT_SOURCE_UNKNOWN;
        guard->history[index].domain = DAK_FAULT_DOMAIN_UNKNOWN;
    }
    return DAK_FAULT_GUARD_OK;
}

dak_fault_guard_status dak_fault_guard_evaluate(
    dak_fault_guard_v1 *guard,
    const dak_fault_observation_v1 *observation,
    dak_fault_decision_v1 *decision) {
    int has_fault;
    if (decision == NULL) return DAK_FAULT_GUARD_INVALID_ARGUMENT;
    clear_decision(decision);
    if (guard == NULL || observation == NULL) {
        fail_closed_decision(decision);
        return DAK_FAULT_GUARD_INVALID_ARGUMENT;
    }
    if (guard->struct_size != sizeof(*guard) || guard->version != DAK_FAULT_GUARD_VERSION ||
        guard->repeat_threshold < 2u || guard->repeat_threshold > DAK_FAULT_GUARD_HISTORY_CAPACITY ||
        guard->history_count > DAK_FAULT_GUARD_HISTORY_CAPACITY ||
        guard->history_next >= DAK_FAULT_GUARD_HISTORY_CAPACITY ||
        guard->repeat_window_ticks == 0u ||
        guard->repeat_window_ticks > DAK_FAULT_GUARD_MAX_WINDOW_TICKS ||
        guard->base_backoff_ticks == 0u ||
        guard->max_backoff_ticks < guard->base_backoff_ticks ||
        guard->max_backoff_ticks > DAK_FAULT_GUARD_MAX_BACKOFF_TICKS ||
        guard->next_sequence == 0u || guard->reserved != 0u ||
        !guard_history_valid(guard)) {
        fail_closed_decision(decision);
        return DAK_FAULT_GUARD_INVALID_STATE;
    }
    if (!observation_valid(observation)) {
        fail_closed_decision(decision);
        return DAK_FAULT_GUARD_INVALID_ARGUMENT;
    }
    if (observation->observed_at_ticks < guard->last_observed_ticks) {
        fail_closed_decision(decision);
        return DAK_FAULT_GUARD_TIME_REGRESSION;
    }
    if (guard->next_sequence == UINT64_MAX) {
        fail_closed_decision(decision);
        return DAK_FAULT_GUARD_SEQUENCE_EXHAUSTED;
    }

    has_fault = (observation->flags & DAK_FAULT_OBSERVATION_HAS_FAULT) != 0u;
    decision->sequence = guard->next_sequence++;
    decision->raw_code = observation->raw_code;
    decision->severity = observation->severity;
    decision->source = observation->source;
    decision->domain = observation->domain;
    decision->warning_only = (uint8_t)(has_fault ? 0u : 1u);

    apply_warning_policy(observation->warning_flags, decision);
    if (has_fault) {
        decision->repeat_count = count_repeats(guard, observation);
        record_fault(guard, observation);
        decision->fault_recorded = 1u;
        apply_fault_policy(guard, observation, decision);
    }
    guard->last_observed_ticks = observation->observed_at_ticks;
    return DAK_FAULT_GUARD_OK;
}

const char *dak_fault_guard_status_name(dak_fault_guard_status status) {
    switch (status) {
        case DAK_FAULT_GUARD_OK: return "ok";
        case DAK_FAULT_GUARD_INVALID_ARGUMENT: return "invalid argument";
        case DAK_FAULT_GUARD_INVALID_STATE: return "invalid guard state";
        case DAK_FAULT_GUARD_TIME_REGRESSION: return "monotonic time regression";
        case DAK_FAULT_GUARD_SEQUENCE_EXHAUSTED: return "sequence exhausted";
        default: return "unknown fault guard status";
    }
}
