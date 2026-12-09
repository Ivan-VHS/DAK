#ifdef NDEBUG
#undef NDEBUG
#endif

#include "duckos/resources.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned apply_calls;
    int fail_apply;
    duckos_resource_pressure applied_pressure;
} fake_platform;

static duckos_resource_status fake_apply(
    void *context,
    const duckos_resource_decision *requested,
    const duckos_resource_decision *previous) {
    fake_platform *fake = (fake_platform *)context;
    assert(requested != NULL && previous != NULL);
    ++fake->apply_calls;
    if (fake->fail_apply != 0) return DUCKOS_RESOURCE_ADAPTER_FAILURE;
    fake->applied_pressure = requested->pressure;
    return DUCKOS_RESOURCE_OK;
}

static duckos_resource_sample memory_sample(uint64_t sequence, uint64_t free_pages) {
    duckos_resource_sample sample;
    memset(&sample, 0, sizeof(sample));
    sample.sequence = sequence;
    sample.valid_metrics = DUCKOS_RESOURCE_METRIC_MEMORY;
    sample.memory_total_pages = 1000U;
    sample.memory_free_pages = free_pages;
    sample.memory_reserved_pages = 64U;
    return sample;
}

static void test_default_observe_only(void) {
    duckos_resource_manager manager;
    duckos_resource_sample sample = memory_sample(1U, 500U);
    duckos_resource_decision decision;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);
    assert(manager.config.automatic_apply_enabled == 0U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_NORMAL);
    assert(decision.memory_pressure_valid == 1U);
    assert(decision.memory_pressure_permille == 500U);
    assert(decision.memory_reserve_target_pages == 50U);
    assert(duckos_resource_apply(&manager, &decision, 0) == DUCKOS_RESOURCE_ACCESS_DENIED);
    assert(duckos_resource_apply(&manager, &decision, 1) == DUCKOS_RESOURCE_UNSUPPORTED);
}

static void test_memory_watermarks(void) {
    duckos_resource_manager manager;
    duckos_resource_decision decision;
    duckos_resource_sample sample;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);

    sample = memory_sample(1U, 210U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_NORMAL);

    sample = memory_sample(2U, 200U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_ELEVATED);
    assert((decision.action_flags & DUCKOS_RESOURCE_ACTION_CLEAN_CACHE_RECLAIM_HINT) != 0U);

    sample = memory_sample(3U, 100U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_HIGH);
    assert((decision.action_flags & DUCKOS_RESOURCE_ACTION_PRESERVE_KERNEL_RESERVE) != 0U);
    assert((decision.action_flags & DUCKOS_RESOURCE_ACTION_THROTTLE_OWNED_WORKERS) != 0U);

    sample = memory_sample(4U, 50U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_CRITICAL);
    assert(decision.memory_reserve_target_pages == 50U);
}

static void test_recovery_hysteresis(void) {
    duckos_resource_manager manager;
    duckos_resource_decision decision;
    duckos_resource_sample sample;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);
    sample = memory_sample(1U, 100U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_HIGH);

    sample = memory_sample(2U, 300U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_HIGH);

    sample = memory_sample(3U, 300U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_ELEVATED);

    sample = memory_sample(4U, 300U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_ELEVATED);

    sample = memory_sample(5U, 300U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_NORMAL);
}

static void test_other_pressure_signals(void) {
    duckos_resource_manager manager;
    duckos_resource_sample sample = memory_sample(1U, 500U);
    duckos_resource_decision decision;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);
    sample.valid_metrics |= DUCKOS_RESOURCE_METRIC_CPU;
    sample.cpu_pressure_permille = 950U;
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_HIGH);

    sample = memory_sample(2U, 500U);
    sample.valid_metrics |= DUCKOS_RESOURCE_METRIC_THERMAL;
    sample.thermal_pressure_permille = 980U;
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.pressure == DUCKOS_RESOURCE_CRITICAL);
}

static void test_known_missing_and_unknown_subsystems(void) {
    duckos_resource_manager manager;
    duckos_resource_sample sample = memory_sample(1U, 500U);
    duckos_resource_decision decision;
    const uint32_t known = DUCKOS_RESOURCE_SUBSYSTEM_DISPLAY |
        DUCKOS_RESOURCE_SUBSYSTEM_GPU_ACCEL |
        DUCKOS_RESOURCE_SUBSYSTEM_SWAP |
        DUCKOS_RESOURCE_SUBSYSTEM_NETWORK |
        DUCKOS_RESOURCE_SUBSYSTEM_BLOCK_IO |
        DUCKOS_RESOURCE_SUBSYSTEM_SERVICE_MANAGER;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);
    sample.known_subsystems = known;
    sample.available_subsystems = DUCKOS_RESOURCE_SUBSYSTEM_DISPLAY;
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_HEADLESS) == 0U);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_CPU_RENDER) != 0U);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_NO_SWAP) != 0U);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_OFFLINE) != 0U);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_NO_BLOCK_IO) != 0U);
    assert((decision.degraded_flags & DUCKOS_RESOURCE_DEGRADED_NO_SERVICE_MANAGER) != 0U);

    sample = memory_sample(2U, 500U);
    sample.known_subsystems = DUCKOS_RESOURCE_SUBSYSTEM_RTC |
        DUCKOS_RESOURCE_SUBSYSTEM_IOMMU |
        DUCKOS_RESOURCE_SUBSYSTEM_SECURITY_ACCEL;
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(decision.degraded_flags == 0U);
    assert(decision.action_flags == 0U);
}

static void test_validation_and_stale_samples(void) {
    duckos_resource_manager manager;
    duckos_resource_sample sample = memory_sample(1U, 500U);
    duckos_resource_decision decision;

    assert(duckos_resource_manager_init(&manager, NULL, NULL) == DUCKOS_RESOURCE_OK);
    sample.available_subsystems = DUCKOS_RESOURCE_SUBSYSTEM_NETWORK;
    assert(duckos_resource_evaluate(&manager, &sample, &decision) ==
        DUCKOS_RESOURCE_INVALID_ARGUMENT);

    sample = memory_sample(1U, 1001U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) ==
        DUCKOS_RESOURCE_INVALID_ARGUMENT);

    sample = memory_sample(1U, 500U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) ==
        DUCKOS_RESOURCE_STALE_SAMPLE);
}

static void test_transactional_adapter(void) {
    fake_platform fake;
    duckos_resource_config config;
    duckos_resource_platform_ops ops;
    duckos_resource_manager manager;
    duckos_resource_sample sample;
    duckos_resource_decision decision;

    memset(&fake, 0, sizeof(fake));
    duckos_resource_config_default(&config);
    config.automatic_apply_enabled = 1U;
    ops.context = &fake;
    ops.capabilities = DUCKOS_RESOURCE_CAP_APPLY_POLICY;
    ops.apply_policy = fake_apply;

    assert(duckos_resource_manager_init(&manager, &config, &ops) == DUCKOS_RESOURCE_OK);
    sample = memory_sample(1U, 100U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    assert(duckos_resource_apply(&manager, &decision, 0) == DUCKOS_RESOURCE_OK);
    assert(fake.apply_calls == 1U && fake.applied_pressure == DUCKOS_RESOURCE_HIGH);

    sample = memory_sample(2U, 50U);
    assert(duckos_resource_evaluate(&manager, &sample, &decision) == DUCKOS_RESOURCE_OK);
    fake.fail_apply = 1;
    assert(duckos_resource_apply(&manager, &decision, 0) ==
        DUCKOS_RESOURCE_ADAPTER_FAILURE);
    assert(manager.failsafe_active == 1U);
    assert(manager.last_applied_decision.pressure == DUCKOS_RESOURCE_HIGH);
}

static void test_configuration_validation(void) {
    duckos_resource_manager manager;
    duckos_resource_config config;
    duckos_resource_config_default(&config);
    config.reserve_permille = 300U;
    config.low_watermark_permille = 200U;
    assert(duckos_resource_manager_init(&manager, &config, NULL) ==
        DUCKOS_RESOURCE_INVALID_ARGUMENT);
}

int main(void) {
    test_default_observe_only();
    test_memory_watermarks();
    test_recovery_hysteresis();
    test_other_pressure_signals();
    test_known_missing_and_unknown_subsystems();
    test_validation_and_stale_samples();
    test_transactional_adapter();
    test_configuration_validation();
    puts("DAK kernel resource manager tests passed");
    return 0;
}
