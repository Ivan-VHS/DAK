#ifndef DAK_SERVICE_RECOVERY_H
#define DAK_SERVICE_RECOVERY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SERVICE_RECOVERY_MAX_RETRIES 8u
#define DAK_SERVICE_RECOVERY_MAX_FAILURES 8u
#define DAK_SERVICE_RECOVERY_MAX_WINDOW_MS 3600000u
#define DAK_SERVICE_RECOVERY_MAX_BACKOFF_MS 300000u
#define DAK_SERVICE_RECOVERY_MAX_BASE_BACKOFF_MS 30000u

typedef enum dak_service_recovery_status {
    DAK_SERVICE_RECOVERY_OK = 0,
    DAK_SERVICE_RECOVERY_WAIT,
    DAK_SERVICE_RECOVERY_STOPPED,
    DAK_SERVICE_RECOVERY_EXHAUSTED,
    DAK_SERVICE_RECOVERY_QUARANTINED,
    DAK_SERVICE_RECOVERY_INVALID_ARGUMENT,
    DAK_SERVICE_RECOVERY_INVALID_STATE
} dak_service_recovery_status;

/*
 * Bounded, deterministic restart policy state.
 *
 * retry_count and failure_count are scoped to the current fixed-duration failure
 * window. A quarantined record can only be reset by an explicitly approved
 * operator action; elapsed time alone never clears quarantine.
 */
typedef struct dak_service_recovery_policy_v1 {
    uint32_t retry_count;
    uint32_t retry_limit;
    uint32_t failure_count;
    uint32_t failure_limit;
    uint64_t window_started_ms;
    uint64_t last_failure_ms;
    uint64_t failure_window_ms;
    uint64_t base_backoff_ms;
    uint64_t max_backoff_ms;
    bool quarantined;
} dak_service_recovery_policy_v1;

dak_service_recovery_status dak_service_recovery_policy_init(
    dak_service_recovery_policy_v1 *policy,
    uint32_t retry_limit,
    uint32_t failure_limit,
    uint64_t failure_window_ms,
    uint64_t base_backoff_ms,
    uint64_t max_backoff_ms
);

dak_service_recovery_status dak_service_recovery_validate(
    const dak_service_recovery_policy_v1 *policy
);

dak_service_recovery_status dak_service_recovery_backoff_ms(
    uint32_t retry_number,
    uint64_t base_backoff_ms,
    uint64_t max_backoff_ms,
    uint64_t *delay_ms
);

/* Record one observed non-zero exit; returns QUARANTINED on the threshold. */
dak_service_recovery_status dak_service_recovery_note_failure(
    dak_service_recovery_policy_v1 *policy,
    uint64_t now_ms
);

/*
 * For a non-zero exit, returns OK when restart is allowed, WAIT when the
 * caller must wait (retry_after_ms is populated), or a terminal status.
 * A zero exit always returns STOPPED.
 */
dak_service_recovery_status dak_service_recovery_decide(
    const dak_service_recovery_policy_v1 *policy,
    int32_t exit_code,
    uint64_t now_ms,
    uint64_t *retry_after_ms
);

/* Call only after the service has passed its caller-defined health period. */
dak_service_recovery_status dak_service_recovery_record_success(
    dak_service_recovery_policy_v1 *policy
);

/* Quarantine requires explicit operator approval and a fresh recovery plan. */
dak_service_recovery_status dak_service_recovery_clear_quarantine(
    dak_service_recovery_policy_v1 *policy,
    bool operator_approved
);

#ifdef __cplusplus
}
#endif

#endif
