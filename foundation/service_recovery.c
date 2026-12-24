#include "service_recovery.h"

#include <limits.h>
#include <stddef.h>

static void reset_window(dak_service_recovery_policy_v1 *policy) {
    policy->retry_count = 0u;
    policy->failure_count = 0u;
    policy->window_started_ms = 0u;
    policy->last_failure_ms = 0u;
    policy->quarantined = false;
}

dak_service_recovery_status dak_service_recovery_validate(
    const dak_service_recovery_policy_v1 *policy
) {
    if (policy == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;

    if (policy->retry_limit == 0u ||
        policy->retry_limit > DAK_SERVICE_RECOVERY_MAX_RETRIES ||
        policy->failure_limit == 0u ||
        policy->failure_limit > DAK_SERVICE_RECOVERY_MAX_FAILURES ||
        policy->retry_count > policy->retry_limit + 1u ||
        policy->failure_count > policy->failure_limit ||
        policy->retry_count != policy->failure_count ||
        policy->failure_window_ms == 0u ||
        policy->failure_window_ms > DAK_SERVICE_RECOVERY_MAX_WINDOW_MS ||
        policy->base_backoff_ms == 0u ||
        policy->base_backoff_ms > DAK_SERVICE_RECOVERY_MAX_BASE_BACKOFF_MS ||
        policy->max_backoff_ms < policy->base_backoff_ms ||
        policy->max_backoff_ms > DAK_SERVICE_RECOVERY_MAX_BACKOFF_MS ||
        policy->window_started_ms > (uint64_t)INT64_MAX ||
        policy->last_failure_ms > (uint64_t)INT64_MAX) {
        return DAK_SERVICE_RECOVERY_INVALID_STATE;
    }

    if (policy->failure_count == 0u) {
        if (policy->retry_count != 0u ||
            policy->window_started_ms != 0u ||
            policy->last_failure_ms != 0u ||
            policy->quarantined) {
            return DAK_SERVICE_RECOVERY_INVALID_STATE;
        }
        return DAK_SERVICE_RECOVERY_OK;
    }

    if (policy->window_started_ms > policy->last_failure_ms ||
        policy->quarantined != (policy->failure_count >= policy->failure_limit)) {
        return DAK_SERVICE_RECOVERY_INVALID_STATE;
    }

    return DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_policy_init(
    dak_service_recovery_policy_v1 *policy,
    uint32_t retry_limit,
    uint32_t failure_limit,
    uint64_t failure_window_ms,
    uint64_t base_backoff_ms,
    uint64_t max_backoff_ms
) {
    if (policy == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;

    dak_service_recovery_policy_v1 candidate = {
        0u,
        retry_limit,
        0u,
        failure_limit,
        0u,
        0u,
        failure_window_ms,
        base_backoff_ms,
        max_backoff_ms,
        false
    };

    if (dak_service_recovery_validate(&candidate) != DAK_SERVICE_RECOVERY_OK) {
        return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    }

    *policy = candidate;
    return DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_backoff_ms(
    uint32_t retry_number,
    uint64_t base_backoff_ms,
    uint64_t max_backoff_ms,
    uint64_t *delay_ms
) {
    if (delay_ms == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    if (retry_number == 0u ||
        retry_number > DAK_SERVICE_RECOVERY_MAX_RETRIES ||
        base_backoff_ms == 0u ||
        base_backoff_ms > DAK_SERVICE_RECOVERY_MAX_BASE_BACKOFF_MS ||
        max_backoff_ms < base_backoff_ms ||
        max_backoff_ms > DAK_SERVICE_RECOVERY_MAX_BACKOFF_MS) {
        return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    }

    uint64_t delay = base_backoff_ms;
    for (uint32_t step = 1u; step < retry_number && delay < max_backoff_ms; ++step) {
        if (delay > max_backoff_ms / 2u) {
            delay = max_backoff_ms;
        } else {
            delay *= 2u;
            if (delay > max_backoff_ms) delay = max_backoff_ms;
        }
    }

    *delay_ms = delay;
    return DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_note_failure(
    dak_service_recovery_policy_v1 *policy,
    uint64_t now_ms
) {
    if (policy == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;

    dak_service_recovery_status status = dak_service_recovery_validate(policy);
    if (status != DAK_SERVICE_RECOVERY_OK) return status;
    if (now_ms > (uint64_t)INT64_MAX) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    if (policy->quarantined) return DAK_SERVICE_RECOVERY_QUARANTINED;
    if (policy->retry_count > policy->retry_limit) return DAK_SERVICE_RECOVERY_EXHAUSTED;

    if (policy->failure_count != 0u) {
        if (now_ms < policy->last_failure_ms) {
            return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
        }
        if (now_ms - policy->window_started_ms >= policy->failure_window_ms) {
            reset_window(policy);
        }
    }

    if (policy->failure_count == 0u) {
        policy->window_started_ms = now_ms;
    }

    ++policy->retry_count;
    ++policy->failure_count;
    policy->last_failure_ms = now_ms;
    policy->quarantined = policy->failure_count >= policy->failure_limit;

    return policy->quarantined
        ? DAK_SERVICE_RECOVERY_QUARANTINED
        : DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_decide(
    const dak_service_recovery_policy_v1 *policy,
    int32_t exit_code,
    uint64_t now_ms,
    uint64_t *retry_after_ms
) {
    if (policy == NULL || retry_after_ms == NULL) {
        return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    }

    *retry_after_ms = 0u;
    dak_service_recovery_status status = dak_service_recovery_validate(policy);
    if (status != DAK_SERVICE_RECOVERY_OK) return status;
    if (exit_code == 0) return DAK_SERVICE_RECOVERY_STOPPED;
    if (policy->quarantined) return DAK_SERVICE_RECOVERY_QUARANTINED;
    if (now_ms > (uint64_t)INT64_MAX || now_ms < policy->last_failure_ms) {
        return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    }
    if (policy->failure_count == 0u) return DAK_SERVICE_RECOVERY_INVALID_STATE;
    if (policy->retry_count > policy->retry_limit) return DAK_SERVICE_RECOVERY_EXHAUSTED;

    uint64_t delay_ms = 0u;
    status = dak_service_recovery_backoff_ms(
        policy->retry_count,
        policy->base_backoff_ms,
        policy->max_backoff_ms,
        &delay_ms
    );
    if (status != DAK_SERVICE_RECOVERY_OK) return status;

    if (policy->last_failure_ms > (uint64_t)INT64_MAX - delay_ms) {
        return DAK_SERVICE_RECOVERY_INVALID_STATE;
    }

    const uint64_t deadline_ms = policy->last_failure_ms + delay_ms;
    if (now_ms < deadline_ms) {
        *retry_after_ms = deadline_ms - now_ms;
        return DAK_SERVICE_RECOVERY_WAIT;
    }

    return DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_record_success(
    dak_service_recovery_policy_v1 *policy
) {
    if (policy == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    dak_service_recovery_status status = dak_service_recovery_validate(policy);
    if (status != DAK_SERVICE_RECOVERY_OK) return status;
    if (policy->quarantined) return DAK_SERVICE_RECOVERY_QUARANTINED;
    reset_window(policy);
    return DAK_SERVICE_RECOVERY_OK;
}

dak_service_recovery_status dak_service_recovery_clear_quarantine(
    dak_service_recovery_policy_v1 *policy,
    bool operator_approved
) {
    if (policy == NULL) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    dak_service_recovery_status status = dak_service_recovery_validate(policy);
    if (status != DAK_SERVICE_RECOVERY_OK) return status;
    if (!operator_approved) return DAK_SERVICE_RECOVERY_INVALID_ARGUMENT;
    if (!policy->quarantined) return DAK_SERVICE_RECOVERY_INVALID_STATE;
    reset_window(policy);
    return DAK_SERVICE_RECOVERY_OK;
}
