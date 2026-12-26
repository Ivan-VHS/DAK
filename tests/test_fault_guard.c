#include "fault_guard.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_fault_observation_v1 make_observation(uint64_t ticks,
    uint64_t subject, uint32_t source, uint32_t domain,
    uint32_t name_space, uint32_t severity, uint64_t raw_code,
    uint32_t flags, uint32_t warnings) {
    dak_fault_observation_v1 value = {0};
    value.struct_size = (uint32_t)sizeof(value);
    value.version = DAK_FAULT_GUARD_VERSION;
    value.observed_at_ticks = ticks;
    value.subject_id = subject;
    value.raw_code = raw_code;
    value.code_namespace = name_space;
    value.source = source;
    value.domain = domain;
    value.severity = severity;
    value.warning_flags = warnings;
    value.flags = flags;
    return value;
}

static int test_early_warnings_preempt_failures(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        10u, 1u, DAK_FAULT_SOURCE_KERNEL, DAK_FAULT_DOMAIN_MEMORY,
        DAK_FAULT_NS_DUCK_NATIVE, DAK_FAULT_SEVERITY_WARNING, 0u, 0u,
        DAK_FAULT_WARNING_MEMORY_LOW | DAK_FAULT_WARNING_CPU_SATURATED |
        DAK_FAULT_WARNING_IO_SATURATED | DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT);

    CHECK(dak_fault_guard_init(&guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK(decision.warning_only == 1u);
    CHECK(decision.fault_recorded == 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_THROTTLE_BACKGROUND) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_IO_BACKPRESSURE) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_THERMAL_THROTTLE) != 0u);
    return 1;
}

static int test_service_crash_loop_gets_capped_and_quarantined(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation;
    CHECK(dak_fault_guard_init(&guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);

    for (uint64_t tick = 100u; tick <= 300u; tick += 100u) {
        observation = make_observation(tick, 77u, DAK_FAULT_SOURCE_SERVICE,
            DAK_FAULT_DOMAIN_SERVICE, DAK_FAULT_NS_POSIX_SIGNAL,
            DAK_FAULT_SEVERITY_ERROR, 11u,
            DAK_FAULT_OBSERVATION_HAS_FAULT | DAK_FAULT_OBSERVATION_RECOVERABLE, 0u);
        CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
        CHECK(decision.fault_recorded == 1u);
        if (tick == 100u) CHECK(decision.retry_after_ticks == 10u);
        if (tick == 200u) CHECK(decision.retry_after_ticks == 20u);
        if (tick == 300u) {
            CHECK(decision.repeat_count == 3u);
            CHECK((decision.actions & DAK_FAULT_ACTION_QUARANTINE) != 0u);
            CHECK((decision.actions & DAK_FAULT_ACTION_BOUNDED_RESTART) == 0u);
            CHECK(decision.operator_required == 1u);
            CHECK(decision.retry_after_ticks == 0u);
        }
    }
    return 1;
}

static int test_storage_corruption_fails_closed_read_only(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        20u, 9u, DAK_FAULT_SOURCE_STORAGE, DAK_FAULT_DOMAIN_FILESYSTEM,
        DAK_FAULT_NS_POSIX_ERRNO, DAK_FAULT_SEVERITY_CRITICAL, 5u,
        DAK_FAULT_OBSERVATION_HAS_FAULT | DAK_FAULT_OBSERVATION_INTEGRITY_UNTRUSTED, 0u);

    CHECK(dak_fault_guard_init(&guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_STOP_NEW_WRITES) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_FORCE_READ_ONLY) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_PRESERVE_EVIDENCE) != 0u);
    CHECK(decision.operator_required == 1u);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOUNDED_RESTART) == 0u);
    return 1;
}

static int test_security_fault_never_retries_or_weakens_trust(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        30u, 3u, DAK_FAULT_SOURCE_SECURITY, DAK_FAULT_DOMAIN_SECURITY,
        DAK_FAULT_NS_WINDOWS_NTSTATUS, DAK_FAULT_SEVERITY_CRITICAL, UINT64_C(0xc0000425),
        DAK_FAULT_OBSERVATION_HAS_FAULT | DAK_FAULT_OBSERVATION_RECOVERABLE, 0u);

    CHECK(dak_fault_guard_init(&guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_DENY_OPERATION) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_QUARANTINE) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOUNDED_RESTART) == 0u);
    CHECK(decision.retry_after_ticks == 0u);
    CHECK(decision.operator_required == 1u);
    return 1;
}

static int test_device_fault_falls_back_before_quarantine(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation;
    CHECK(dak_fault_guard_init(&guard, 2u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    observation = make_observation(10u, 44u, DAK_FAULT_SOURCE_DRIVER,
        DAK_FAULT_DOMAIN_DEVICE, DAK_FAULT_NS_LINUX_KERNEL, DAK_FAULT_SEVERITY_ERROR,
        0x43u, DAK_FAULT_OBSERVATION_HAS_FAULT | DAK_FAULT_OBSERVATION_RECOVERABLE, 0u);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_FALLBACK_BACKEND) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOUNDED_RESTART) != 0u);
    observation.observed_at_ticks = 20u;
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_DISABLE_DEVICE) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_QUARANTINE) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOUNDED_RESTART) == 0u);
    return 1;
}

static int test_boot_rollback_requires_verified_alternate(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        1u, 1u, DAK_FAULT_SOURCE_BOOT, DAK_FAULT_DOMAIN_BOOT,
        DAK_FAULT_NS_FIRMWARE, DAK_FAULT_SEVERITY_FATAL, 0x7bu,
        DAK_FAULT_OBSERVATION_HAS_FAULT, 0u);
    CHECK(dak_fault_guard_init(&guard, 3u, 100u, 10u, 50u) == DAK_FAULT_GUARD_OK);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOOT_ROLLBACK) == 0u);
    observation.observed_at_ticks = 2u;
    observation.flags |= DAK_FAULT_OBSERVATION_ALTERNATE_BOOT_VALIDATED;
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK((decision.actions & DAK_FAULT_ACTION_BOOT_ROLLBACK) != 0u);
    CHECK((decision.actions & DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT) == 0u);
    return 1;
}

static int test_unknown_and_invalid_inputs_are_conservative(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        5u, 101u, DAK_FAULT_SOURCE_UNKNOWN, DAK_FAULT_DOMAIN_UNKNOWN,
        DAK_FAULT_NS_UNKNOWN, DAK_FAULT_SEVERITY_ERROR, UINT64_C(0xfeed1234),
        DAK_FAULT_OBSERVATION_HAS_FAULT, 0u);
    CHECK(dak_fault_guard_init(&guard, 3u, 100u, 10u, 50u) == DAK_FAULT_GUARD_OK);
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_OK);
    CHECK(decision.raw_code == UINT64_C(0xfeed1234));
    CHECK((decision.actions & DAK_FAULT_ACTION_DENY_OPERATION) != 0u);
    CHECK(decision.operator_required == 1u);
    observation.observed_at_ticks = 4u;
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_TIME_REGRESSION);
    CHECK((decision.actions & DAK_FAULT_ACTION_DENY_OPERATION) != 0u);
    observation.observed_at_ticks = 6u;
    observation.warning_flags = UINT32_C(1) << 31;
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_INVALID_ARGUMENT);
    CHECK((decision.actions & DAK_FAULT_ACTION_DENY_OPERATION) != 0u);
    return 1;
}

static int test_corrupt_guard_state_fails_closed(void) {
    dak_fault_guard_v1 guard;
    dak_fault_decision_v1 decision;
    dak_fault_observation_v1 observation = make_observation(
        10u, 2u, DAK_FAULT_SOURCE_SERVICE, DAK_FAULT_DOMAIN_SERVICE,
        DAK_FAULT_NS_RUNTIME, DAK_FAULT_SEVERITY_ERROR, 1u,
        DAK_FAULT_OBSERVATION_HAS_FAULT, 0u);
    CHECK(dak_fault_guard_init(&guard, 3u, 100u, 10u, 50u) == DAK_FAULT_GUARD_OK);
    guard.history_count = 1u;
    guard.history_next = 1u;
    guard.history[0].observed_at_ticks = 5u;
    guard.history[0].subject_id = 0u;
    guard.history[0].source = DAK_FAULT_SOURCE_SERVICE;
    guard.history[0].domain = DAK_FAULT_DOMAIN_SERVICE;
    CHECK(dak_fault_guard_evaluate(&guard, &observation, &decision) == DAK_FAULT_GUARD_INVALID_STATE);
    CHECK((decision.actions & DAK_FAULT_ACTION_DENY_OPERATION) != 0u);
    CHECK(decision.operator_required == 1u);
    return 1;
}

int main(void) {
    if (!test_early_warnings_preempt_failures() ||
        !test_service_crash_loop_gets_capped_and_quarantined() ||
        !test_storage_corruption_fails_closed_read_only() ||
        !test_security_fault_never_retries_or_weakens_trust() ||
        !test_device_fault_falls_back_before_quarantine() ||
        !test_boot_rollback_requires_verified_alternate() ||
        !test_unknown_and_invalid_inputs_are_conservative() ||
        !test_corrupt_guard_state_fails_closed()) {
        return 1;
    }
    puts("Duck fault guard tests passed");
    return 0;
}
