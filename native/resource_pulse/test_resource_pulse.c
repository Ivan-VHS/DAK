#include "resource_pulse.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void setup(dak_resource_pulse_v1 *pulse, dak_event_journal *journal,
                  dak_fault_guard_v1 *guard, dak_event_record *storage,
                  size_t capacity) {
    dak_resource_pulse_config_v1 config;
    dak_resource_pulse_default_config(&config);
    assert(dak_event_journal_init(journal, storage, capacity) == DAK_EVENT_JOURNAL_OK);
    assert(dak_fault_guard_init(guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    assert(dak_resource_pulse_init(pulse, journal, guard, &config) == DAK_RESOURCE_PULSE_OK);
}

static dak_resource_pulse_sample_v1 full_sample(uint64_t ticks) {
    dak_resource_pulse_sample_v1 sample;
    memset(&sample, 0, sizeof(sample));
    sample.struct_size = (uint32_t)sizeof(sample);
    sample.version = DAK_RESOURCE_PULSE_VERSION;
    sample.observed_at_ticks = ticks;
    sample.valid_metrics = DAK_RESOURCE_PULSE_ALL_METRICS;
    sample.cpu_load_permille = 350u;
    sample.memory_total_bytes = UINT64_C(8) * UINT64_C(1024) * UINT64_C(1024) * UINT64_C(1024);
    sample.memory_available_bytes = UINT64_C(4) * UINT64_C(1024) * UINT64_C(1024) * UINT64_C(1024);
    sample.io_queue_depth = 10u;
    sample.io_queue_capacity = 100u;
    sample.thermal_millicelsius = 52000;
    return sample;
}

static void test_healthy_then_warning_then_critical(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[8];
    dak_resource_pulse_result_v1 result;
    dak_resource_pulse_sample_v1 sample;
    setup(&pulse, &journal, &guard, storage, 8u);

    sample = full_sample(10u);
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.health_state == DAK_RESOURCE_HEALTH_HEALTHY);
    assert(result.coverage_mask == DAK_RESOURCE_PULSE_ALL_METRICS);
    assert(result.event_recorded == 1u && result.event_sequence == 1u);
    assert(result.recommended_actions == 0u);

    sample = full_sample(20u);
    sample.cpu_load_permille = 850u;
    sample.memory_available_bytes = sample.memory_total_bytes / 10u;
    sample.io_queue_depth = 80u;
    sample.thermal_millicelsius = 90000;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.health_state == DAK_RESOURCE_HEALTH_DEGRADED);
    assert((result.warning_flags & DAK_FAULT_WARNING_CPU_SATURATED) != 0u);
    assert((result.warning_flags & DAK_FAULT_WARNING_MEMORY_LOW) != 0u);
    assert((result.warning_flags & DAK_FAULT_WARNING_IO_SATURATED) != 0u);
    assert((result.warning_flags & DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT) != 0u);
    assert((result.recommended_actions & DAK_FAULT_ACTION_THROTTLE_BACKGROUND) != 0u);
    assert(result.event_recorded == 1u && result.event_sequence == 2u);

    sample = full_sample(30u);
    sample.cpu_load_permille = 980u;
    sample.memory_available_bytes = sample.memory_total_bytes / 100u;
    sample.io_queue_depth = 99u;
    sample.thermal_millicelsius = 97000;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.health_state == DAK_RESOURCE_HEALTH_CRITICAL);
    assert(result.memory_state == DAK_RESOURCE_METRIC_CRITICAL);
    assert((result.recommended_actions & DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE) != 0u);
    assert((result.recommended_actions & DAK_FAULT_ACTION_STOP_NONCRITICAL) != 0u);
    assert((result.recommended_actions & DAK_FAULT_ACTION_THERMAL_THROTTLE) != 0u);
    assert(result.event_recorded == 1u && result.event_sequence == 3u);
    assert(journal.count == 3u);
}

static void test_partial_coverage_and_no_duplicate_transition_events(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[8];
    dak_resource_pulse_result_v1 result;
    dak_resource_pulse_sample_v1 sample;
    setup(&pulse, &journal, &guard, storage, 8u);

    sample = full_sample(10u);
    sample.valid_metrics = DAK_RESOURCE_PULSE_METRIC_CPU;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.health_state == DAK_RESOURCE_HEALTH_UNKNOWN);
    assert(result.coverage_mask == DAK_RESOURCE_PULSE_METRIC_CPU);
    assert(result.memory_state == DAK_RESOURCE_METRIC_UNAVAILABLE);
    assert(journal.count == 1u);

    sample.observed_at_ticks = 11u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.event_recorded == 0u);
    assert(journal.count == 1u);
    assert(result.sequence == 2u);

    sample.observed_at_ticks = 12u;
    sample.valid_metrics = DAK_RESOURCE_PULSE_METRIC_CPU | DAK_RESOURCE_PULSE_METRIC_MEMORY;
    sample.memory_total_bytes = UINT64_C(1024) * UINT64_C(1024) * UINT64_C(1024);
    sample.memory_available_bytes = sample.memory_total_bytes / 2u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.health_state == DAK_RESOURCE_HEALTH_UNKNOWN);
    assert(result.event_recorded == 1u);
    assert(journal.count == 2u);
    assert(strcmp(journal.records[1].event.message, "resource pulse: coverage changed") == 0);
}

static void test_invalid_samples_and_time_regression_are_rejected(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[8];
    dak_resource_pulse_result_v1 result;
    dak_resource_pulse_sample_v1 sample;
    setup(&pulse, &journal, &guard, storage, 8u);

    sample = full_sample(20u);
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    sample = full_sample(19u);
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_TIME_REGRESSION);
    assert(pulse.next_sequence == 2u);
    sample = full_sample(21u);
    sample.cpu_load_permille = 1001u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_INVALID_ARGUMENT);
    sample = full_sample(21u);
    sample.memory_available_bytes = sample.memory_total_bytes + 1u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_INVALID_ARGUMENT);
    assert(pulse.next_sequence == 2u);
}

static void test_journal_overflow_does_not_lose_the_sample(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[1];
    dak_resource_pulse_result_v1 result;
    dak_resource_pulse_sample_v1 sample;
    setup(&pulse, &journal, &guard, storage, 1u);

    sample = full_sample(10u);
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    sample = full_sample(20u);
    sample.cpu_load_permille = 900u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_JOURNAL_FULL);
    assert(result.health_state == DAK_RESOURCE_HEALTH_DEGRADED);
    assert(pulse.next_sequence == 3u);
    assert(journal.count == 1u && journal.dropped_count == 1u);
}

static void test_threshold_math_handles_large_memory_values(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[4];
    dak_resource_pulse_result_v1 result;
    dak_resource_pulse_sample_v1 sample;
    setup(&pulse, &journal, &guard, storage, 4u);

    memset(&sample, 0, sizeof(sample));
    sample.struct_size = (uint32_t)sizeof(sample);
    sample.version = DAK_RESOURCE_PULSE_VERSION;
    sample.observed_at_ticks = 5u;
    sample.valid_metrics = DAK_RESOURCE_PULSE_METRIC_MEMORY;
    sample.memory_total_bytes = UINT64_MAX;
    sample.memory_available_bytes = UINT64_MAX / 100u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.memory_state == DAK_RESOURCE_METRIC_CRITICAL);

    memset(&sample, 0, sizeof(sample));
    sample.struct_size = (uint32_t)sizeof(sample);
    sample.version = DAK_RESOURCE_PULSE_VERSION;
    sample.observed_at_ticks = 6u;
    sample.valid_metrics = DAK_RESOURCE_PULSE_METRIC_IO;
    sample.io_queue_capacity = 1u;
    sample.io_queue_depth = 1u;
    assert(dak_resource_pulse_observe(&pulse, &sample, &result) == DAK_RESOURCE_PULSE_OK);
    assert(result.io_state == DAK_RESOURCE_METRIC_CRITICAL);
}

static void test_invalid_config_is_rejected(void) {
    dak_resource_pulse_v1 pulse;
    dak_event_journal journal;
    dak_fault_guard_v1 guard;
    dak_event_record storage[4];
    dak_resource_pulse_config_v1 config;
    dak_resource_pulse_default_config(&config);
    assert(dak_event_journal_init(&journal, storage, 4u) == DAK_EVENT_JOURNAL_OK);
    assert(dak_fault_guard_init(&guard, 3u, 1000u, 10u, 80u) == DAK_FAULT_GUARD_OK);
    config.cpu_critical_permille = config.cpu_warning_permille;
    assert(dak_resource_pulse_init(&pulse, &journal, &guard, &config) == DAK_RESOURCE_PULSE_INVALID_ARGUMENT);
}

int main(void) {
    test_healthy_then_warning_then_critical();
    test_partial_coverage_and_no_duplicate_transition_events();
    test_invalid_samples_and_time_regression_are_rejected();
    test_journal_overflow_does_not_lose_the_sample();
    test_threshold_math_handles_large_memory_values();
    test_invalid_config_is_rejected();
    return 0;
}
