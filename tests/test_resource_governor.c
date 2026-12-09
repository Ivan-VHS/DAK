#include "resource_governor.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void init_sample(DakResourceSample *s)
{
    s->observed_at_ns = 0U;
    s->metrics_present = 0U;
    s->known_subsystems = 0U;
    s->present_subsystems = 0U;
    s->memory_total_bytes = 0U;
    s->memory_available_bytes = 0U;
    s->memory_psi_some_bps = 0U;
    s->memory_psi_full_bps = 0U;
    s->cpu_utilization_bps = 0U;
    s->cpu_psi_some_bps = 0U;
    s->io_psi_some_bps = 0U;
    s->io_psi_full_bps = 0U;
    s->online_cpu_count = 0U;
    s->runnable_threads = 0U;
    s->temperature_millicelsius = 0;
    s->thermal_limit_millicelsius = 0;
    s->battery_percent = 0U;
}

static void test_watermarks_and_memory_pressure(void)
{
    DakResourceGovernor g;
    DakResourceSample s;
    DakResourceDecision d;
    const uint64_t gib = UINT64_C(1024) * UINT64_C(1024) * UINT64_C(1024);
    init_sample(&s);
    assert(dak_resource_governor_init(&g, NULL) == DAK_RESOURCE_OK);
    s.metrics_present = DAK_METRIC_MEMORY_CAPACITY | DAK_METRIC_MEMORY_AVAILABLE;
    s.memory_total_bytes = gib;
    s.memory_available_bytes = gib / 20U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    assert(d.memory_min_bytes < d.memory_low_bytes);
    assert(d.memory_low_bytes < d.memory_high_bytes);
    assert(d.memory == DAK_RESOURCE_CRITICAL);
    assert((d.actions & DAK_ACTION_COMPRESS_COLD_PAGES) != 0U);
    s.memory_available_bytes = gib / 100U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    assert(d.memory == DAK_RESOURCE_EMERGENCY);
    assert((d.actions & DAK_ACTION_CONTAIN_NONCRITICAL) != 0U);
}

static void test_pressure_signals(void)
{
    DakResourceGovernor g;
    DakResourceSample s;
    DakResourceDecision d;
    init_sample(&s);
    assert(dak_resource_governor_init(&g, NULL) == DAK_RESOURCE_OK);
    s.metrics_present = DAK_METRIC_CPU | DAK_METRIC_IO_PSI |
        DAK_METRIC_THERMAL | DAK_METRIC_BATTERY;
    s.online_cpu_count = 4U;
    s.runnable_threads = 20U;
    s.cpu_utilization_bps = 9900U;
    s.cpu_psi_some_bps = 1000U;
    s.io_psi_some_bps = 800U;
    s.io_psi_full_bps = 500U;
    s.temperature_millicelsius = 90000;
    s.thermal_limit_millicelsius = 90000;
    s.battery_percent = 5U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    assert(d.cpu == DAK_RESOURCE_CRITICAL);
    assert(d.io == DAK_RESOURCE_CRITICAL);
    assert(d.thermal == DAK_RESOURCE_EMERGENCY);
    assert(d.power == DAK_RESOURCE_CRITICAL);
    assert((d.actions & DAK_ACTION_LIMIT_CPU_BUDGET) != 0U);
    assert((d.actions & DAK_ACTION_IO_BACKPRESSURE) != 0U);
    assert((d.actions & DAK_ACTION_THERMAL_THROTTLE) != 0U);
    assert((d.actions & DAK_ACTION_LOW_POWER_PROFILE) != 0U);
}

static void test_missing_subsystems(void)
{
    DakResourceGovernor g;
    DakResourceSample s;
    DakResourceDecision d;
    init_sample(&s);
    assert(dak_resource_governor_init(&g, NULL) == DAK_RESOURCE_OK);
    s.known_subsystems = DAK_SUBSYSTEM_STORAGE | DAK_SUBSYSTEM_NETWORK |
        DAK_SUBSYSTEM_DISPLAY | DAK_SUBSYSTEM_GPU | DAK_SUBSYSTEM_SWAP |
        DAK_SUBSYSTEM_RTC | DAK_SUBSYSTEM_MONOTONIC_CLOCK |
        DAK_SUBSYSTEM_SERVICE_SUPERVISOR | DAK_SUBSYSTEM_HARDWARE_VIRTUALIZATION;
    s.present_subsystems = DAK_SUBSYSTEM_DISPLAY | DAK_SUBSYSTEM_MONOTONIC_CLOCK;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    assert((d.actions & DAK_ACTION_BOUNDED_RAM_LOGS) != 0U);
    assert((d.actions & DAK_ACTION_LOCAL_IPC_ONLY) != 0U);
    assert((d.actions & DAK_ACTION_HEADLESS) == 0U);
    assert((d.actions & DAK_ACTION_SOFTWARE_RENDER) != 0U);
    assert((d.actions & DAK_ACTION_NO_SWAP_PAGEOUT) != 0U);
    assert((d.actions & DAK_ACTION_MONOTONIC_DEADLINES) != 0U);
    assert((d.actions & DAK_ACTION_DEFER_WALLCLOCK_TASKS) == 0U);
    assert((d.actions & DAK_ACTION_ON_DEMAND_SERVICES) != 0U);
    assert((d.actions & DAK_ACTION_SOFTWARE_ISOLATION) != 0U);
}

static void test_validation_clock_and_event_ring(void)
{
    DakResourceGovernor g;
    DakResourceSample s;
    DakResourceDecision d;
    DakResourceEvent event;
    init_sample(&s);
    assert(dak_resource_governor_init(&g, NULL) == DAK_RESOURCE_OK);
    s.observed_at_ns = 100U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    s.observed_at_ns = 99U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_TIME_REGRESSION);
    assert(g.sequence == 1U);
    s.observed_at_ns = 101U;
    s.metrics_present = DAK_METRIC_MEMORY_CAPACITY | DAK_METRIC_MEMORY_AVAILABLE;
    s.memory_total_bytes = 1024U;
    s.memory_available_bytes = 2048U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_INVALID_SAMPLE);
    assert(g.sequence == 1U);
    init_sample(&s);
    s.metrics_present = DAK_METRIC_MEMORY_PSI;
    s.memory_psi_some_bps = 100U;
    s.memory_psi_full_bps = 200U;
    assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_INVALID_SAMPLE);
    init_sample(&s);
    for (uint32_t i = 0U; i < 20U; ++i) {
        s.observed_at_ns = (uint64_t)i + 200U;
        assert(dak_resource_governor_evaluate(&g, &s, &d) == DAK_RESOURCE_OK);
    }
    assert(dak_resource_governor_read_event(&g, 0U, &event) == 1);
    assert(event.sequence == 21U);
    assert(dak_resource_governor_read_event(&g, DAK_RESOURCE_EVENT_CAPACITY - 1U, &event) == 1);
    assert(event.sequence == 6U);
    assert(dak_resource_governor_read_event(&g, DAK_RESOURCE_EVENT_CAPACITY, &event) == 0);
}

static void test_config_validation(void)
{
    DakResourceGovernor g;
    DakResourceConfig c;
    dak_resource_config_default(&c);
    c.memory_high_bps = c.memory_low_bps;
    assert(dak_resource_governor_init(&g, &c) == DAK_RESOURCE_INVALID_CONFIG);
}

int main(void)
{
    test_watermarks_and_memory_pressure();
    test_pressure_signals();
    test_missing_subsystems();
    test_validation_clock_and_event_ring();
    test_config_validation();
    puts("DAK resource governor tests passed");
    return 0;
}
