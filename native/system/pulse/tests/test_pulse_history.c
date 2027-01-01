#include "dak/system/pulse_history.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int make_snapshot(
    uint64_t timestamp,
    uint16_t cpu_usage,
    dak_pulse_snapshot_v1 *snapshot
)
{
    dak_pulse_state_v1 state;

    if (dak_pulse_init(&state, 2000U) != DAK_PULSE_OK) {
        return 0;
    }
    if (dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
            cpu_usage, 700U, 900U, timestamp) != DAK_PULSE_OK ||
        dak_pulse_record_metric(&state, DAK_PULSE_METRIC_MEMORY_PRESSURE,
            420U, 800U, 950U, timestamp) != DAK_PULSE_OK ||
        dak_pulse_record_service(&state, 10U, DAK_PULSE_SERVICE_RUNNING,
            1U, timestamp) != DAK_PULSE_OK ||
        dak_pulse_record_service(&state, 11U, DAK_PULSE_SERVICE_DEGRADED,
            2U, timestamp) != DAK_PULSE_OK) {
        return 0;
    }

    return dak_pulse_make_snapshot(&state, timestamp, snapshot) == DAK_PULSE_OK;
}

static int test_ring_overwrites_oldest_and_reads_newest_first(void)
{
    dak_pulse_history_v1 history;
    dak_pulse_snapshot_v1 snapshot;
    dak_pulse_history_sample_v1 sample;
    uint32_t index;

    CHECK(dak_pulse_history_init(&history, 3U) == DAK_PULSE_HISTORY_OK);
    for (index = 1U; index <= 4U; ++index) {
        CHECK(make_snapshot((uint64_t)index * UINT64_C(1000),
            (uint16_t)(index * 100U), &snapshot));
        CHECK(dak_pulse_history_append(&history, &snapshot) == DAK_PULSE_HISTORY_OK);
    }

    CHECK(history.count == 3U);
    CHECK(history.dropped_count == 1U);
    CHECK(history.last_captured_at_ms == 4000U);
    CHECK(dak_pulse_history_read(&history, 0U, &sample) == DAK_PULSE_HISTORY_OK);
    CHECK(sample.captured_at_ms == 4000U);
    CHECK(sample.metric_value_permille[0] == 400U);
    CHECK(sample.metric_mask == 3U);
    CHECK(sample.running_service_count == 1U);
    CHECK(sample.degraded_service_count == 1U);
    CHECK(sample.restart_total == 3U);

    CHECK(dak_pulse_history_read(&history, 2U, &sample) == DAK_PULSE_HISTORY_OK);
    CHECK(sample.captured_at_ms == 2000U);
    CHECK(dak_pulse_history_read(&history, 3U, &sample) ==
        DAK_PULSE_HISTORY_OUT_OF_RANGE);
    CHECK(dak_pulse_history_validate(&history));
    return 1;
}

static int test_rejects_non_monotonic_and_malformed_snapshots(void)
{
    dak_pulse_history_v1 history;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_history_init(&history, 4U) == DAK_PULSE_HISTORY_OK);
    CHECK(make_snapshot(1000U, 300U, &snapshot));
    CHECK(dak_pulse_history_append(&history, &snapshot) == DAK_PULSE_HISTORY_OK);
    CHECK(dak_pulse_history_append(&history, &snapshot) ==
        DAK_PULSE_HISTORY_TIME_REGRESSION);

    CHECK(make_snapshot(900U, 250U, &snapshot));
    CHECK(dak_pulse_history_append(&history, &snapshot) ==
        DAK_PULSE_HISTORY_TIME_REGRESSION);

    CHECK(make_snapshot(2000U, 350U, &snapshot));
    snapshot.metric_count = DAK_PULSE_MAX_METRICS + 1U;
    CHECK(dak_pulse_history_append(&history, &snapshot) ==
        DAK_PULSE_HISTORY_INVALID_ARGUMENT);
    CHECK(history.count == 1U);
    CHECK(history.last_captured_at_ms == 1000U);
    return 1;
}

static int test_capacity_and_empty_reads_fail_closed(void)
{
    dak_pulse_history_v1 history;
    dak_pulse_history_sample_v1 sample;

    CHECK(dak_pulse_history_init(NULL, 1U) ==
        DAK_PULSE_HISTORY_INVALID_ARGUMENT);
    CHECK(dak_pulse_history_init(&history, 0U) ==
        DAK_PULSE_HISTORY_INVALID_ARGUMENT);
    CHECK(dak_pulse_history_init(&history,
        DAK_PULSE_HISTORY_MAX_SAMPLES + 1U) ==
        DAK_PULSE_HISTORY_INVALID_ARGUMENT);

    CHECK(dak_pulse_history_init(&history, 1U) == DAK_PULSE_HISTORY_OK);
    CHECK(dak_pulse_history_read(&history, 0U, &sample) ==
        DAK_PULSE_HISTORY_OUT_OF_RANGE);
    history.capacity = DAK_PULSE_HISTORY_MAX_SAMPLES + 1U;
    CHECK(!dak_pulse_history_validate(&history));
    CHECK(dak_pulse_history_read(&history, 0U, &sample) ==
        DAK_PULSE_HISTORY_INVALID_STATE);
    return 1;
}


static int test_zero_value_metric_is_a_valid_history_sample(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;
    dak_pulse_history_v1 history;
    dak_pulse_history_sample_v1 sample;

    CHECK(dak_pulse_init(&state, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        0U, 700U, 900U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_make_snapshot(&state, 1000U, &snapshot) == DAK_PULSE_OK);
    CHECK(snapshot.max_metric_id == DAK_PULSE_METRIC_CPU_LOAD);
    CHECK(snapshot.max_metric_permille == 0U);

    CHECK(dak_pulse_history_init(&history, 2U) == DAK_PULSE_HISTORY_OK);
    CHECK(dak_pulse_history_append(&history, &snapshot) == DAK_PULSE_HISTORY_OK);
    CHECK(dak_pulse_history_read(&history, 0U, &sample) == DAK_PULSE_HISTORY_OK);
    CHECK(sample.max_metric_id == DAK_PULSE_METRIC_CPU_LOAD);
    CHECK(sample.max_metric_permille == 0U);
    CHECK(sample.metric_value_permille[0] == 0U);
    return 1;
}

int main(void)
{
    if (!test_ring_overwrites_oldest_and_reads_newest_first() ||
        !test_rejects_non_monotonic_and_malformed_snapshots() ||
        !test_capacity_and_empty_reads_fail_closed() ||
        !test_zero_value_metric_is_a_valid_history_sample()) {
        return 1;
    }

    puts("DAK Mora Pulse history tests passed");
    return 0;
}
