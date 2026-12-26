#include "dak/system/pulse_history.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_system_pulse_snapshot_v1 make_snapshot(
    uint64_t observed_ticks,
    uint32_t health
)
{
    dak_system_pulse_snapshot_v1 snapshot = {0};

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = health;
    snapshot.observed_ticks = observed_ticks;
    snapshot.services_seen = 2u;
    snapshot.services_online = 2u;
    snapshot.layers_seen = 3u;
    snapshot.layers_integrated = 3u;
    snapshot.layers_target_tested = 2u;
    snapshot.layers_hardware_qualified = 1u;
    return snapshot;
}

static int test_ring_wraps_and_reads_newest_first(void)
{
    dak_system_pulse_history_v1 history;
    dak_system_pulse_snapshot_v1 snapshot;
    uint32_t index;

    CHECK(dak_system_pulse_history_init(&history, 3u) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);

    for (index = 1u; index <= 4u; ++index) {
        snapshot = make_snapshot((uint64_t)index * UINT64_C(100),
            index == 4u ? (uint32_t)DAK_SYSTEM_PULSE_BLOCKED :
                (uint32_t)DAK_SYSTEM_PULSE_HEALTHY);
        CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
            DAK_SYSTEM_PULSE_HISTORY_OK);
    }

    CHECK(history.count == 3u);
    CHECK(history.dropped_count == 1u);
    CHECK(history.last_observed_ticks == 400u);

    CHECK(dak_system_pulse_history_read(&history, 0u, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    CHECK(snapshot.observed_ticks == 400u);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);

    CHECK(dak_system_pulse_history_read(&history, 2u, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    CHECK(snapshot.observed_ticks == 200u);
    CHECK(dak_system_pulse_history_read(&history, 3u, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OUT_OF_RANGE);
    CHECK(dak_system_pulse_history_validate(&history));
    return 1;
}

static int test_rejects_time_regression_and_malformed_snapshots(void)
{
    dak_system_pulse_history_v1 history;
    dak_system_pulse_snapshot_v1 snapshot;

    CHECK(dak_system_pulse_history_init(&history, 4u) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);

    snapshot = make_snapshot(100u, DAK_SYSTEM_PULSE_HEALTHY);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_TIME_REGRESSION);

    snapshot = make_snapshot(200u, DAK_SYSTEM_PULSE_HEALTHY);
    snapshot.services_seen = 3u;
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT);

    snapshot = make_snapshot(200u, DAK_SYSTEM_PULSE_HEALTHY);
    snapshot.flags = UINT32_C(1) << 20;
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT);

    CHECK(history.count == 1u);
    CHECK(history.last_observed_ticks == 100u);
    return 1;
}

static int test_zero_tick_and_capacity_boundaries(void)
{
    dak_system_pulse_history_v1 history;
    dak_system_pulse_snapshot_v1 snapshot;

    CHECK(dak_system_pulse_history_init(NULL, 1u) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_history_init(&history, 0u) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_history_init(&history,
        DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES + 1u) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_ARGUMENT);

    CHECK(dak_system_pulse_history_init(&history, 2u) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    snapshot = make_snapshot(0u, DAK_SYSTEM_PULSE_HEALTHY);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    snapshot = make_snapshot(1u, DAK_SYSTEM_PULSE_DEGRADED);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    CHECK(dak_system_pulse_history_validate(&history));
    return 1;
}

static int test_corrupt_history_fails_closed_and_drop_counter_saturates(void)
{
    dak_system_pulse_history_v1 history;
    dak_system_pulse_snapshot_v1 snapshot;

    CHECK(dak_system_pulse_history_init(&history, 1u) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    snapshot = make_snapshot(10u, DAK_SYSTEM_PULSE_HEALTHY);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);

    history.dropped_count = UINT64_MAX;
    snapshot = make_snapshot(20u, DAK_SYSTEM_PULSE_DEGRADED);
    CHECK(dak_system_pulse_history_append(&history, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_OK);
    CHECK(history.dropped_count == UINT64_MAX);

    history.capacity = DAK_SYSTEM_PULSE_HISTORY_MAX_SAMPLES + 1u;
    CHECK(!dak_system_pulse_history_validate(&history));
    CHECK(dak_system_pulse_history_read(&history, 0u, &snapshot) ==
        DAK_SYSTEM_PULSE_HISTORY_INVALID_STATE);
    return 1;
}

int main(void)
{
    if (!test_ring_wraps_and_reads_newest_first() ||
        !test_rejects_time_regression_and_malformed_snapshots() ||
        !test_zero_tick_and_capacity_boundaries() ||
        !test_corrupt_history_fails_closed_and_drop_counter_saturates()) {
        return 1;
    }

    puts("DAK system pulse history tests passed");
    return 0;
}
