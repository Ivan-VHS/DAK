#include "dak/system/pulse.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_empty_snapshot_is_unknown(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_init(&state, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_make_snapshot(&state, 1200U, &snapshot) == DAK_PULSE_OK);
    CHECK(snapshot.overall_status == DAK_PULSE_STATUS_UNKNOWN);
    CHECK(snapshot.metric_count == 0U);
    CHECK(snapshot.service_count == 0U);
    CHECK(snapshot.struct_size == (uint32_t)sizeof(snapshot));
    return 1;
}

static int test_resource_and_service_samples_compose(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_init(&state, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        620U, 750U, 900U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_MEMORY_PRESSURE,
        820U, 800U, 950U, 1100U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_STORAGE_PRESSURE,
        440U, 800U, 950U, 1100U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_service(&state, 10U, DAK_PULSE_SERVICE_RUNNING,
        2U, 1150U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_service(&state, 11U, DAK_PULSE_SERVICE_RUNNING,
        0U, 1150U) == DAK_PULSE_OK);

    CHECK(dak_pulse_make_snapshot(&state, 1200U, &snapshot) == DAK_PULSE_OK);
    CHECK(snapshot.overall_status == DAK_PULSE_STATUS_WARNING);
    CHECK(snapshot.metric_count == 3U);
    CHECK(snapshot.service_count == 2U);
    CHECK(snapshot.nominal_metric_count == 2U);
    CHECK(snapshot.warning_metric_count == 1U);
    CHECK(snapshot.critical_metric_count == 0U);
    CHECK(snapshot.running_service_count == 2U);
    CHECK(snapshot.max_metric_id == DAK_PULSE_METRIC_MEMORY_PRESSURE);
    CHECK(snapshot.max_metric_permille == 820U);
    CHECK(strcmp(dak_pulse_status_name(snapshot.overall_status), "warning") == 0);
    CHECK(strcmp(dak_pulse_metric_name(DAK_PULSE_METRIC_CPU_LOAD), "cpu-load") == 0);
    return 1;
}

static int test_critical_resource_and_stopped_service_win(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_init(&state, 500U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        960U, 750U, 900U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_service(&state, 20U, DAK_PULSE_SERVICE_STOPPED,
        4U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_make_snapshot(&state, 5000U, &snapshot) == DAK_PULSE_OK);
    CHECK(snapshot.overall_status == DAK_PULSE_STATUS_CRITICAL);
    CHECK(snapshot.critical_metric_count == 0U);
    CHECK(snapshot.stale_metric_count == 1U);
    CHECK(snapshot.stopped_service_count == 1U);
    CHECK(snapshot.stale_service_count == 0U);
    CHECK(snapshot.restart_total == 4U);
    return 1;
}

static int test_stale_data_never_looks_healthy(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_init(&state, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_MEMORY_PRESSURE,
        200U, 700U, 900U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_service(&state, 30U, DAK_PULSE_SERVICE_RUNNING,
        0U, 1000U) == DAK_PULSE_OK);
    CHECK(dak_pulse_make_snapshot(&state, 2001U, &snapshot) == DAK_PULSE_OK);
    CHECK(snapshot.overall_status == DAK_PULSE_STATUS_UNKNOWN);
    CHECK(snapshot.stale_metric_count == 1U);
    CHECK(snapshot.stale_service_count == 1U);
    CHECK(snapshot.nominal_metric_count == 0U);
    CHECK(snapshot.running_service_count == 0U);
    return 1;
}

static int test_invalid_inputs_and_monotonic_clocks_fail_closed(void)
{
    dak_pulse_state_v1 state;
    dak_pulse_snapshot_v1 snapshot;

    CHECK(dak_pulse_init(NULL, 10U) == DAK_PULSE_INVALID_ARGUMENT);
    CHECK(dak_pulse_init(&state, 0U) == DAK_PULSE_INVALID_ARGUMENT);
    CHECK(dak_pulse_init(&state, 100U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, 99U, 1U, 2U, 3U, 10U) == DAK_PULSE_INVALID_ARGUMENT);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        1001U, 700U, 900U, 10U) == DAK_PULSE_OUT_OF_RANGE);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        100U, 900U, 800U, 10U) == DAK_PULSE_INVALID_ARGUMENT);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        100U, 700U, 900U, 20U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_metric(&state, DAK_PULSE_METRIC_CPU_LOAD,
        100U, 700U, 900U, 19U) == DAK_PULSE_TIME_REGRESSION);
    CHECK(dak_pulse_record_service(&state, 0U, DAK_PULSE_SERVICE_RUNNING,
        0U, 20U) == DAK_PULSE_INVALID_ARGUMENT);
    CHECK(dak_pulse_record_service(&state, 1U, DAK_PULSE_SERVICE_RUNNING,
        0U, 20U) == DAK_PULSE_OK);
    CHECK(dak_pulse_record_service(&state, 1U, DAK_PULSE_SERVICE_RUNNING,
        0U, 19U) == DAK_PULSE_TIME_REGRESSION);
    CHECK(dak_pulse_make_snapshot(&state, 18U, &snapshot) == DAK_PULSE_TIME_REGRESSION);
    CHECK(dak_pulse_make_snapshot(&state, 20U, NULL) == DAK_PULSE_INVALID_ARGUMENT);
    state.struct_size = 0U;
    CHECK(!dak_pulse_state_validate(&state));
    CHECK(dak_pulse_make_snapshot(&state, 20U, &snapshot) == DAK_PULSE_INVALID_STATE);
    return 1;
}

static int test_service_capacity_is_fixed_and_reported(void)
{
    dak_pulse_state_v1 state;
    uint32_t index;

    CHECK(dak_pulse_init(&state, 100U) == DAK_PULSE_OK);
    for (index = 1U; index <= DAK_PULSE_MAX_SERVICES; ++index) {
        CHECK(dak_pulse_record_service(&state, index, DAK_PULSE_SERVICE_RUNNING,
            0U, 100U) == DAK_PULSE_OK);
    }
    CHECK(state.service_count == DAK_PULSE_MAX_SERVICES);
    CHECK(dak_pulse_record_service(&state, DAK_PULSE_MAX_SERVICES + 1U,
        DAK_PULSE_SERVICE_RUNNING, 0U, 100U) == DAK_PULSE_CAPACITY);
    CHECK(dak_pulse_state_validate(&state));
    return 1;
}

int main(void)
{
    if (!test_empty_snapshot_is_unknown() ||
        !test_resource_and_service_samples_compose() ||
        !test_critical_resource_and_stopped_service_win() ||
        !test_stale_data_never_looks_healthy() ||
        !test_invalid_inputs_and_monotonic_clocks_fail_closed() ||
        !test_service_capacity_is_fixed_and_reported()) {
        return 1;
    }

    puts("Mora Pulse contract tests passed");
    return 0;
}
