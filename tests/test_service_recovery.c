#include "service_recovery.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_service_recovery_policy_v1 make_policy(void) {
    dak_service_recovery_policy_v1 policy = {0};
    (void)dak_service_recovery_policy_init(&policy, 5u, 3u, 5000u, 100u, 350u);
    return policy;
}

static int test_backoff_is_exponential_and_capped(void) {
    uint64_t delay = 0u;
    CHECK(dak_service_recovery_backoff_ms(1u, 100u, 350u, &delay) == DAK_SERVICE_RECOVERY_OK);
    CHECK(delay == 100u);
    CHECK(dak_service_recovery_backoff_ms(2u, 100u, 350u, &delay) == DAK_SERVICE_RECOVERY_OK);
    CHECK(delay == 200u);
    CHECK(dak_service_recovery_backoff_ms(3u, 100u, 350u, &delay) == DAK_SERVICE_RECOVERY_OK);
    CHECK(delay == 350u);
    CHECK(dak_service_recovery_backoff_ms(8u, 100u, 350u, &delay) == DAK_SERVICE_RECOVERY_OK);
    CHECK(delay == 350u);
    CHECK(dak_service_recovery_backoff_ms(0u, 100u, 350u, &delay) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    CHECK(dak_service_recovery_backoff_ms(1u, 0u, 350u, &delay) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    return 1;
}

static int test_restart_wait_and_clean_exit(void) {
    dak_service_recovery_policy_v1 policy = make_policy();
    uint64_t retry_after = 99u;

    CHECK(dak_service_recovery_note_failure(&policy, 1000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_decide(&policy, 1, 1099u, &retry_after) == DAK_SERVICE_RECOVERY_WAIT);
    CHECK(retry_after == 1u);
    CHECK(dak_service_recovery_decide(&policy, 1, 1100u, &retry_after) == DAK_SERVICE_RECOVERY_OK);
    CHECK(retry_after == 0u);
    CHECK(dak_service_recovery_decide(&policy, 0, 1001u, &retry_after) == DAK_SERVICE_RECOVERY_STOPPED);

    CHECK(dak_service_recovery_note_failure(&policy, 2000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_decide(&policy, 1, 2199u, &retry_after) == DAK_SERVICE_RECOVERY_WAIT);
    CHECK(retry_after == 1u);
    CHECK(dak_service_recovery_decide(&policy, 1, 2200u, &retry_after) == DAK_SERVICE_RECOVERY_OK);
    return 1;
}

static int test_failure_window_and_quarantine_need_operator_approval(void) {
    dak_service_recovery_policy_v1 policy = make_policy();
    uint64_t retry_after = 0u;

    CHECK(dak_service_recovery_note_failure(&policy, 1000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 1100u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 1200u) == DAK_SERVICE_RECOVERY_QUARANTINED);
    CHECK(policy.quarantined);
    CHECK(dak_service_recovery_decide(&policy, 1, 2000u, &retry_after) == DAK_SERVICE_RECOVERY_QUARANTINED);
    CHECK(dak_service_recovery_record_success(&policy) == DAK_SERVICE_RECOVERY_QUARANTINED);
    CHECK(policy.quarantined);
    CHECK(dak_service_recovery_note_failure(&policy, 7000u) == DAK_SERVICE_RECOVERY_QUARANTINED);
    CHECK(dak_service_recovery_clear_quarantine(&policy, false) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    CHECK(dak_service_recovery_clear_quarantine(&policy, true) == DAK_SERVICE_RECOVERY_OK);
    CHECK(!policy.quarantined);
    CHECK(policy.retry_count == 0u && policy.failure_count == 0u);
    return 1;
}

static int test_window_expiry_resets_only_non_quarantined_history(void) {
    dak_service_recovery_policy_v1 policy = make_policy();
    CHECK(dak_service_recovery_note_failure(&policy, 1000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 2000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 6000u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(policy.failure_count == 1u);
    CHECK(policy.retry_count == 1u);
    CHECK(policy.window_started_ms == 6000u);
    CHECK(policy.last_failure_ms == 6000u);
    return 1;
}

static int test_success_and_invalid_monotonic_time(void) {
    dak_service_recovery_policy_v1 policy = make_policy();
    CHECK(dak_service_recovery_note_failure(&policy, 500u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 499u) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    CHECK(dak_service_recovery_record_success(&policy) == DAK_SERVICE_RECOVERY_OK);
    CHECK(policy.retry_count == 0u);
    CHECK(policy.failure_count == 0u);
    CHECK(dak_service_recovery_validate(&policy) == DAK_SERVICE_RECOVERY_OK);
    return 1;
}

static int test_retry_budget_is_terminal(void) {
    dak_service_recovery_policy_v1 policy = {0};
    uint64_t retry_after = 0u;
    CHECK(dak_service_recovery_policy_init(&policy, 2u, 8u, 5000u, 100u, 500u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 100u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 300u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_note_failure(&policy, 700u) == DAK_SERVICE_RECOVERY_OK);
    CHECK(dak_service_recovery_decide(&policy, 1, 2000u, &retry_after) == DAK_SERVICE_RECOVERY_EXHAUSTED);
    CHECK(dak_service_recovery_note_failure(&policy, 2100u) == DAK_SERVICE_RECOVERY_EXHAUSTED);
    return 1;
}

static int test_rejects_corrupt_policy_state(void) {
    dak_service_recovery_policy_v1 policy = make_policy();
    policy.failure_count = 2u;
    CHECK(dak_service_recovery_validate(&policy) == DAK_SERVICE_RECOVERY_INVALID_STATE);
    policy = make_policy();
    policy.max_backoff_ms = 1u;
    CHECK(dak_service_recovery_validate(&policy) == DAK_SERVICE_RECOVERY_INVALID_STATE);
    CHECK(dak_service_recovery_validate(NULL) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    CHECK(dak_service_recovery_decide(&policy, 1, 0u, NULL) == DAK_SERVICE_RECOVERY_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_backoff_is_exponential_and_capped() ||
        !test_restart_wait_and_clean_exit() ||
        !test_failure_window_and_quarantine_need_operator_approval() ||
        !test_window_expiry_resets_only_non_quarantined_history() ||
        !test_success_and_invalid_monotonic_time() ||
        !test_retry_budget_is_terminal() ||
        !test_rejects_corrupt_policy_state()) {
        return 1;
    }

    puts("DAK service recovery tests passed");
    return 0;
}
