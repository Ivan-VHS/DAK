#ifdef NDEBUG
#undef NDEBUG
#endif

#include "duckos/power.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t apply_calls;
    uint32_t idle_calls;
    int fail_apply;
    duckos_power_profile applied_profile;
    duckos_power_idle_depth idle_depth;
} fake_platform;

static duckos_power_status fake_apply(
    void *context, const duckos_power_decision *requested,
    const duckos_power_decision *previous) {
    fake_platform *fake = (fake_platform *)context;
    assert(requested != NULL && previous != NULL);
    ++fake->apply_calls;
    if (fake->fail_apply != 0) return DUCKOS_POWER_ADAPTER_FAILURE;
    fake->applied_profile = requested->profile;
    return DUCKOS_POWER_OK;
}

static duckos_power_status fake_idle(
    void *context, uint32_t cpu_id, duckos_power_idle_depth depth,
    uint64_t deadline) {
    fake_platform *fake = (fake_platform *)context;
    assert(cpu_id == 0U && deadline != 0U);
    ++fake->idle_calls;
    fake->idle_depth = depth;
    return DUCKOS_POWER_OK;
}

static duckos_power_telemetry sample(uint64_t sequence) {
    duckos_power_telemetry value;
    memset(&value, 0, sizeof(value));
    value.sequence = sequence;
    value.monotonic_ns = sequence * UINT64_C(1000000000);
    value.valid_metrics = DUCKOS_POWER_METRIC_CPU |
        DUCKOS_POWER_METRIC_MEMORY | DUCKOS_POWER_METRIC_THERMAL |
        DUCKOS_POWER_METRIC_IO | DUCKOS_POWER_METRIC_BATTERY;
    value.cpu_pressure_permille = 300U;
    value.memory_pressure_permille = 250U;
    value.thermal_pressure_permille = 300U;
    value.io_pressure_permille = 200U;
    value.battery_remaining_permille = 700U;
    value.battery_discharging = 1U;
    value.online_cpus = 1U;
    return value;
}

static void test_default_observe_only(void) {
    duckos_power_manager manager;
    duckos_power_activity activity = {0U, 0U};
    duckos_power_telemetry metrics = sample(1U);
    duckos_power_decision decision;
    assert(duckos_power_manager_init(&manager, NULL, NULL) == DUCKOS_POWER_OK);
    assert(manager.config.automatic_apply_enabled == 0U);
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.profile == DUCKOS_POWER_BALANCED);
    assert(decision.pressure_valid == 1U);
    assert(duckos_power_apply(&manager, &decision, 0) == DUCKOS_POWER_ACCESS_DENIED);
    assert(duckos_power_apply(&manager, &decision, 1) == DUCKOS_POWER_UNSUPPORTED);
}

static void test_priority_and_metrics(void) {
    duckos_power_manager manager;
    duckos_power_activity activity = {0U, 0U};
    duckos_power_telemetry metrics = sample(1U);
    duckos_power_decision decision;
    assert(duckos_power_manager_init(&manager, NULL, NULL) == DUCKOS_POWER_OK);

    metrics.thermal_pressure_permille = 1000U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.profile == DUCKOS_POWER_THERMAL_GUARD);

    metrics = sample(2U);
    metrics.battery_remaining_permille = 50U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.profile == DUCKOS_POWER_ULTRA_SURVIVAL);

    metrics = sample(3U);
    metrics.cpu_pressure_permille = 1000U;
    metrics.memory_pressure_permille = 1000U;
    metrics.thermal_pressure_permille = 700U;
    metrics.io_pressure_permille = 1000U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.profile == DUCKOS_POWER_ECO);

    metrics = sample(4U);
    activity.flags = DUCKOS_POWER_ACTIVITY_AUDIO_REALTIME;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.profile == DUCKOS_POWER_PERFORMANCE && decision.timer_slack_ns == 0U);
}

static void test_invalid_and_missing_metrics(void) {
    duckos_power_manager manager;
    duckos_power_activity activity = {0U, 0U};
    duckos_power_telemetry metrics = sample(1U);
    duckos_power_decision decision;
    assert(duckos_power_manager_init(&manager, NULL, NULL) == DUCKOS_POWER_OK);
    metrics.valid_metrics = 0U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(decision.pressure_valid == 0U);
    metrics = sample(2U);
    metrics.cpu_pressure_permille = 1001U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_INVALID_ARGUMENT);
    metrics = sample(3U);
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_STALE_SAMPLE);
}

static void test_owned_worker_scope(void) {
    duckos_power_manager manager;
    duckos_power_config config;
    duckos_power_config_default(&config);
    config.owned_worker_quantization_enabled = 1U;
    duckos_power_activity activity = {0U, 0U};
    duckos_power_telemetry metrics = sample(1U);
    duckos_power_decision decision;
    assert(duckos_power_manager_init(&manager, &config, NULL) == DUCKOS_POWER_OK);
    metrics.cpu_pressure_permille = 1000U;
    metrics.memory_pressure_permille = 1000U;
    metrics.thermal_pressure_permille = 700U;
    metrics.io_pressure_permille = 1000U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert((decision.change_mask & DUCKOS_POWER_CHANGE_OWNED_WORKERS) == 0U);
    metrics = sample(2U);
    metrics.cpu_pressure_permille = 1000U;
    metrics.memory_pressure_permille = 1000U;
    metrics.thermal_pressure_permille = 700U;
    metrics.io_pressure_permille = 1000U;
    activity.owned_background_workers = 2U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert((decision.change_mask & DUCKOS_POWER_CHANGE_OWNED_WORKERS) != 0U);
    assert(decision.worker_budget_ns <= decision.worker_period_ns);
}

static void test_latest_decision_only(void) {
    fake_platform fake;
    duckos_power_config config;
    duckos_power_platform_ops ops;
    duckos_power_manager manager;
    duckos_power_telemetry first = sample(1U);
    duckos_power_telemetry second = sample(2U);
    duckos_power_activity activity = {0U, 0U};
    duckos_power_decision old_decision;
    duckos_power_decision latest_decision;
    memset(&fake, 0, sizeof(fake));
    duckos_power_config_default(&config);
    config.automatic_apply_enabled = 1U;
    ops.context = &fake;
    ops.capabilities = DUCKOS_POWER_CAP_POLICY_APPLY;
    ops.apply_policy = fake_apply;
    ops.enter_idle = NULL;
    assert(duckos_power_manager_init(&manager, &config, &ops) == DUCKOS_POWER_OK);
    assert(duckos_power_evaluate(&manager, &first, &activity, &old_decision) == DUCKOS_POWER_OK);
    assert(duckos_power_evaluate(&manager, &second, &activity, &latest_decision) == DUCKOS_POWER_OK);
    assert(duckos_power_apply(&manager, &old_decision, 0) == DUCKOS_POWER_STALE_SAMPLE);
    assert(duckos_power_apply(&manager, &latest_decision, 0) == DUCKOS_POWER_OK);
}

static void test_transaction_and_idle_guards(void) {
    fake_platform fake;
    duckos_power_config config;
    duckos_power_platform_ops ops;
    duckos_power_manager manager;
    duckos_power_telemetry metrics = sample(1U);
    duckos_power_activity activity = {DUCKOS_POWER_ACTIVITY_USER_REQUESTED_PERFORMANCE, 0U};
    duckos_power_decision decision;
    memset(&fake, 0, sizeof(fake));
    duckos_power_config_default(&config);
    config.automatic_apply_enabled = 1U;
    ops.context = &fake;
    ops.capabilities = DUCKOS_POWER_CAP_POLICY_APPLY |
        DUCKOS_POWER_CAP_IDLE_HALT | DUCKOS_POWER_CAP_IDLE_DEEP;
    ops.apply_policy = fake_apply;
    ops.enter_idle = fake_idle;
    assert(duckos_power_manager_init(&manager, &config, &ops) == DUCKOS_POWER_OK);
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    assert(duckos_power_apply(&manager, &decision, 0) == DUCKOS_POWER_OK);
    assert(manager.active_profile == DUCKOS_POWER_PERFORMANCE);
    metrics = sample(2U);
    activity.flags = 0U;
    assert(duckos_power_evaluate(&manager, &metrics, &activity, &decision) == DUCKOS_POWER_OK);
    fake.fail_apply = 1;
    assert(duckos_power_apply(&manager, &decision, 0) == DUCKOS_POWER_ADAPTER_FAILURE);
    assert(manager.failsafe_active == 1U);
    assert(manager.active_profile == DUCKOS_POWER_PERFORMANCE);

    metrics = sample(3U);
    metrics.next_wakeup_ns = metrics.monotonic_ns + UINT64_C(50000000);
    assert(duckos_power_enter_idle(&manager, 0U, &metrics, &activity) == DUCKOS_POWER_OK);
    assert(fake.idle_calls == 1U && fake.idle_depth == DUCKOS_POWER_IDLE_DEEP);
    metrics.pending_interrupts = 1U;
    assert(duckos_power_enter_idle(&manager, 0U, &metrics, &activity) == DUCKOS_POWER_INVALID_STATE);
}

int main(void) {
    test_default_observe_only();
    test_priority_and_metrics();
    test_invalid_and_missing_metrics();
    test_owned_worker_scope();
    test_latest_decision_only();
    test_transaction_and_idle_guards();
    puts("DAK kernel power manager tests passed");
    return 0;
}
