#include "duck/system_monitor.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static duck_monitor_sample sample(uint64_t time, uint64_t total, uint64_t busy)
{
    duck_monitor_sample value;
    (void)memset(&value, 0, sizeof(value));
    value.timestamp_ms = time;
    value.cpu_total_ticks = total;
    value.cpu_busy_ticks = busy;
    value.memory_total_bytes = 4096u;
    value.memory_used_bytes = 2048u;
    value.process_count = 7u;
    value.runnable_process_count = 3u;
    return value;
}

static int test_history(void)
{
    duck_system_monitor monitor;
    duck_monitor_sample current;
    uint32_t index;

    CHECK(duck_system_monitor_init(&monitor) == DUCK_MONITOR_OK);
    current = sample(1u, 100u, 50u);
    CHECK(duck_system_monitor_record(&monitor, &current) == DUCK_MONITOR_OK);
    CHECK(duck_system_monitor_record(&monitor, &current) ==
          DUCK_MONITOR_TIME_NOT_MONOTONIC);

    for (index = 2u; index <= 70u; ++index) {
        current = sample(index, (uint64_t)index * 100u,
                         (uint64_t)index * 40u);
        CHECK(duck_system_monitor_record(&monitor, &current) == DUCK_MONITOR_OK);
    }
    CHECK(monitor.sample_count == DUCK_MONITOR_HISTORY_CAPACITY);
    CHECK(duck_system_monitor_recent(&monitor, 0u, &current) == DUCK_MONITOR_OK);
    CHECK(current.timestamp_ms == 70u);
    CHECK(duck_system_monitor_recent(&monitor, 63u, &current) == DUCK_MONITOR_OK);
    CHECK(current.timestamp_ms == 7u);
    CHECK(duck_system_monitor_recent(&monitor, 64u, &current) ==
          DUCK_MONITOR_HISTORY_EMPTY);
    return 0;
}

static int test_utilization(void)
{
    duck_monitor_sample older = sample(10u, 1000u, 400u);
    duck_monitor_sample newer = sample(20u, 2000u, 1400u);
    uint16_t permille = 0u;

    CHECK(duck_system_monitor_cpu_permille(&older, &newer, &permille) ==
          DUCK_MONITOR_OK);
    CHECK(permille == 1000u);
    newer.cpu_busy_ticks = 900u;
    CHECK(duck_system_monitor_cpu_permille(&older, &newer, &permille) ==
          DUCK_MONITOR_OK);
    CHECK(permille == 500u);
    CHECK(duck_system_monitor_memory_permille(&newer, &permille) ==
          DUCK_MONITOR_OK);
    CHECK(permille == 500u);
    newer.cpu_total_ticks = 10u;
    CHECK(duck_system_monitor_cpu_permille(&older, &newer, &permille) ==
          DUCK_MONITOR_COUNTER_ROLLBACK);
    return 0;
}

static int test_rejects_invalid_sample(void)
{
    duck_system_monitor monitor;
    duck_monitor_sample current = sample(1u, 2u, 3u);

    CHECK(duck_system_monitor_init(&monitor) == DUCK_MONITOR_OK);
    CHECK(duck_system_monitor_record(&monitor, &current) ==
          DUCK_MONITOR_INVALID_SAMPLE);
    return 0;
}

int main(void)
{
    CHECK(test_history() == 0);
    CHECK(test_utilization() == 0);
    CHECK(test_rejects_invalid_sample() == 0);
    (void)puts("Duck system monitor contracts: PASS");
    return 0;
}
