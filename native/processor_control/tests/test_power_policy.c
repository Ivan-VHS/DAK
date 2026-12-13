#include "dak/power_policy.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t calls;
    uint32_t cpu_id;
    DakProcessorPowerProfile profile;
    uint32_t generation;
    DakProcessorStatus result;
} FakePowerAdapter;

static DakProcessorStatus fake_set_power_profile(
    void *context, uint32_t cpu_id, DakProcessorPowerProfile profile,
    uint32_t topology_generation
) {
    FakePowerAdapter *fake = (FakePowerAdapter *)context;
    ++fake->calls;
    fake->cpu_id = cpu_id;
    fake->profile = profile;
    fake->generation = topology_generation;
    return fake->result;
}

static DakPowerTelemetry base_telemetry(uint64_t captured_at_ms) {
    DakPowerTelemetry sample;
    memset(&sample, 0, sizeof(sample));
    sample.captured_at_ms = captured_at_ms;
    sample.power_source = DAK_POWER_SOURCE_AC;
    return sample;
}

static void test_default_config_and_missing_metrics(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(1000U);
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_config_validate(&config) == DAK_PROCESSOR_OK);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 1000U
    ) == DAK_PROCESSOR_OK);
    assert(dak_power_policy_evaluate(
        &config, &sample, 1000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_BALANCED);
    assert(decision.observed_metrics == 0U);
    assert(decision.background_budget_permille == 750U);
    assert(decision.maintenance_interval_ms == 15000U);
}

static void test_rejects_stale_future_and_malformed_telemetry(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(1000U);
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 1000U
    ) == DAK_PROCESSOR_OK);

    sample.captured_at_ms = 0U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 20000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    sample.captured_at_ms = 2001U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 2000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    sample.captured_at_ms = 2000U;
    sample.valid_metrics = UINT32_C(1) << 31;
    assert(dak_power_policy_evaluate(
        &config, &sample, 2000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    sample.valid_metrics = DAK_POWER_METRIC_CPU_PRESSURE;
    sample.cpu_pressure_permille = 1001U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 2000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    sample.cpu_pressure_permille = 1000U;
    sample.reserved[0] = 1U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 2000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
}

static void test_thermal_guard_hysteresis_and_missing_sensor_fail_safe(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(10000U);
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 0U
    ) == DAK_PROCESSOR_OK);

    sample.valid_metrics = DAK_POWER_METRIC_THERMAL_PRESSURE;
    sample.thermal_pressure_permille = 900U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 10000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_THERMAL_GUARD);
    assert((decision.reason_flags & DAK_POWER_REASON_THERMAL_GUARD) != 0U);
    assert(decision.background_budget_permille == 200U);

    sample.captured_at_ms = 12000U;
    sample.thermal_pressure_permille = 750U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 12000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_THERMAL_GUARD);

    sample.captured_at_ms = 14000U;
    sample.valid_metrics = 0U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 14000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_THERMAL_GUARD);

    sample.captured_at_ms = 16000U;
    sample.valid_metrics = DAK_POWER_METRIC_THERMAL_PRESSURE;
    sample.thermal_pressure_permille = 650U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 16000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_BALANCED);
}

static void test_battery_hysteresis_and_performance_override(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(10000U);
    dak_power_policy_config_default(&config);
    config.minimum_dwell_ms = 0U;
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 0U
    ) == DAK_PROCESSOR_OK);

    sample.power_source = DAK_POWER_SOURCE_BATTERY;
    sample.valid_metrics = DAK_POWER_METRIC_BATTERY_PERCENT;
    sample.battery_percent = 30U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 10000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_EFFICIENCY);
    assert((decision.reason_flags & DAK_POWER_REASON_BATTERY_SAVER) != 0U);

    sample.captured_at_ms = 12000U;
    sample.battery_percent = 34U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 12000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_EFFICIENCY);

    sample.captured_at_ms = 14000U;
    sample.battery_percent = 35U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 14000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_BALANCED);

    sample.captured_at_ms = 15000U;
    sample.battery_percent = 36U;
    sample.performance_override = 1U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 15000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_PERFORMANCE);
    assert((decision.reason_flags & DAK_POWER_REASON_USER_OVERRIDE) != 0U);

    sample.captured_at_ms = 16000U;
    sample.battery_percent = 10U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 16000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_EFFICIENCY);
    assert((decision.reason_flags & DAK_POWER_REASON_CRITICAL_BATTERY) != 0U);
    assert(decision.background_budget_permille == 100U);
    assert(decision.maintenance_interval_ms == 120000U);
}

static void test_resource_pressure_caps_background_budget(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(10000U);
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 0U
    ) == DAK_PROCESSOR_OK);
    sample.valid_metrics = DAK_POWER_METRIC_MEMORY_PRESSURE |
                           DAK_POWER_METRIC_IO_PRESSURE;
    sample.memory_pressure_permille = 900U;
    sample.io_pressure_permille = 860U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 10000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_BALANCED);
    assert((decision.reason_flags & DAK_POWER_REASON_RESOURCE_PRESSURE) != 0U);
    assert(decision.background_budget_permille == 300U);
    assert(decision.maintenance_interval_ms == 60000U);
}

static void test_apply_uses_only_capability_gated_adapter(void) {
    DakPowerDecision decision;
    memset(&decision, 0, sizeof(decision));
    decision.profile = DAK_PROCESSOR_POWER_EFFICIENCY;
    decision.background_budget_permille = 400U;
    decision.maintenance_interval_ms = 60000U;
    decision.max_sample_age_ms = 15000U;
    decision.sample_timestamp_ms = 1000U;
    FakePowerAdapter fake = {0};
    fake.result = DAK_PROCESSOR_OK;
    DakProcessorPlatformOps ops;
    memset(&ops, 0, sizeof(ops));
    ops.context = &fake;
    ops.capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL;
    ops.set_power_profile = fake_set_power_profile;

    assert(dak_power_policy_apply(&ops, 2U, 7U, 2000U, &decision) == DAK_PROCESSOR_OK);
    assert(fake.calls == 1U);
    assert(fake.cpu_id == 2U);
    assert(fake.profile == DAK_PROCESSOR_POWER_EFFICIENCY);
    assert(fake.generation == 7U);
    ops.capabilities = 0U;
    assert(dak_power_policy_apply(
        &ops, 2U, 7U, 2000U, &decision
    ) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(fake.calls == 1U);
    ops.capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL;
    fake.result = DAK_PROCESSOR_ADAPTER_FAILURE;
    assert(dak_power_policy_apply(
        &ops, 2U, 7U, 2000U, &decision
    ) == DAK_PROCESSOR_ADAPTER_FAILURE);
    assert(fake.calls == 2U);
}

static void test_dwell_and_urgent_override_precedence(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample;
    memset(&sample, 0, sizeof(sample));
    sample.captured_at_ms = 2000U;
    sample.power_source = DAK_POWER_SOURCE_BATTERY;
    sample.valid_metrics = DAK_POWER_METRIC_BATTERY_PERCENT;
    sample.battery_percent = 20U;
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 1000U
    ) == DAK_PROCESSOR_OK);
    assert(dak_power_policy_evaluate(
        &config, &sample, 2000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_BALANCED);

    sample.captured_at_ms = 11000U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 11000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_EFFICIENCY);

    sample.captured_at_ms = 12000U;
    sample.power_source = DAK_POWER_SOURCE_AC;
    sample.valid_metrics = DAK_POWER_METRIC_THERMAL_PRESSURE;
    sample.thermal_pressure_permille = 900U;
    sample.performance_override = 1U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 12000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_THERMAL_GUARD);
}

static void test_rejects_invalid_config_state_and_apply_decision(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample;
    memset(&sample, 0, sizeof(sample));
    sample.captured_at_ms = 1000U;
    sample.power_source = DAK_POWER_SOURCE_AC;
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 1000U
    ) == DAK_PROCESSOR_OK);
    config.thermal_exit_permille = config.thermal_enter_permille;
    assert(dak_power_policy_config_validate(&config) ==
           DAK_PROCESSOR_INVALID_ARGUMENT);
    dak_power_policy_config_default(&config);
    state.initialized = 0U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 1000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_STATE);

    DakPowerPolicyState valid_state;
    assert(dak_power_policy_state_init(
        &valid_state, DAK_PROCESSOR_POWER_BALANCED, 1000U
    ) == DAK_PROCESSOR_OK);
    sample.power_source = (DakPowerSource)99;
    assert(dak_power_policy_evaluate(
        &config, &sample, 1000U, &valid_state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);

    memset(&decision, 0, sizeof(decision));
    decision.profile = DAK_PROCESSOR_POWER_BALANCED;
    decision.background_budget_permille = 1001U;
    decision.maintenance_interval_ms = 1000U;
    decision.max_sample_age_ms = 1000U;
    decision.sample_timestamp_ms = 1000U;
    assert(dak_power_policy_apply(NULL, 0U, 1U, 1000U, &decision) ==
           DAK_PROCESSOR_INVALID_ARGUMENT);
}

static void test_replayed_samples_are_rejected_without_state_change(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(5000U);
    dak_power_policy_config_default(&config);
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_BALANCED, 0U
    ) == DAK_PROCESSOR_OK);
    assert(dak_power_policy_evaluate(
        &config, &sample, 5000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(state.has_sample == 1U);
    assert(state.last_sample_at_ms == 5000U);

    DakPowerDecision untouched;
    memset(&untouched, 0xa5, sizeof(untouched));
    decision = untouched;
    assert(dak_power_policy_evaluate(
        &config, &sample, 6000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    assert(state.last_sample_at_ms == 5000U);
    assert(memcmp(&decision, &untouched, sizeof(decision)) == 0);

    sample.captured_at_ms = 4999U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 6000U, &state, &decision
    ) == DAK_PROCESSOR_INVALID_EVIDENCE);
    assert(state.last_sample_at_ms == 5000U);
}

static void test_apply_rejects_stale_and_future_decisions(void) {
    DakPowerDecision decision;
    memset(&decision, 0, sizeof(decision));
    decision.profile = DAK_PROCESSOR_POWER_BALANCED;
    decision.background_budget_permille = 750U;
    decision.maintenance_interval_ms = 15000U;
    decision.max_sample_age_ms = 1000U;
    decision.sample_timestamp_ms = 5000U;

    FakePowerAdapter fake = {0};
    fake.result = DAK_PROCESSOR_OK;
    DakProcessorPlatformOps ops;
    memset(&ops, 0, sizeof(ops));
    ops.context = &fake;
    ops.capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL;
    ops.set_power_profile = fake_set_power_profile;

    assert(dak_power_policy_apply(&ops, 1U, 2U, 6001U, &decision) ==
           DAK_PROCESSOR_INVALID_EVIDENCE);
    assert(fake.calls == 0U);
    assert(dak_power_policy_apply(&ops, 1U, 2U, 4999U, &decision) ==
           DAK_PROCESSOR_INVALID_EVIDENCE);
    assert(fake.calls == 0U);
    assert(dak_power_policy_apply(&ops, 1U, 2U, 5500U, &decision) ==
           DAK_PROCESSOR_OK);
    assert(fake.calls == 1U);
}

static void test_initial_quiet_preference_survives_battery_saver(void) {
    DakPowerPolicyConfig config;
    DakPowerPolicyState state;
    DakPowerDecision decision;
    DakPowerTelemetry sample = base_telemetry(10000U);
    dak_power_policy_config_default(&config);
    config.minimum_dwell_ms = 0U;
    assert(dak_power_policy_state_init(
        &state, DAK_PROCESSOR_POWER_QUIET, 0U
    ) == DAK_PROCESSOR_OK);

    assert(dak_power_policy_evaluate(
        &config, &sample, 10000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_QUIET);

    sample.captured_at_ms = 12000U;
    sample.power_source = DAK_POWER_SOURCE_BATTERY;
    sample.valid_metrics = DAK_POWER_METRIC_BATTERY_PERCENT;
    sample.battery_percent = 15U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 12000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_EFFICIENCY);

    sample.captured_at_ms = 14000U;
    sample.power_source = DAK_POWER_SOURCE_AC;
    sample.valid_metrics = 0U;
    assert(dak_power_policy_evaluate(
        &config, &sample, 14000U, &state, &decision
    ) == DAK_PROCESSOR_OK);
    assert(decision.profile == DAK_PROCESSOR_POWER_QUIET);
}

int main(void) {
    test_default_config_and_missing_metrics();
    test_rejects_stale_future_and_malformed_telemetry();
    test_replayed_samples_are_rejected_without_state_change();
    test_thermal_guard_hysteresis_and_missing_sensor_fail_safe();
    test_battery_hysteresis_and_performance_override();
    test_resource_pressure_caps_background_budget();
    test_dwell_and_urgent_override_precedence();
    test_rejects_invalid_config_state_and_apply_decision();
    test_apply_uses_only_capability_gated_adapter();
    test_apply_rejects_stale_and_future_decisions();
    test_initial_quiet_preference_survives_battery_saver();
    puts("AETHER-2X power policy contracts passed");
    return 0;
}
