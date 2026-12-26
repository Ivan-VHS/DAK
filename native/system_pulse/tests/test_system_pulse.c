#include "dak/system/pulse.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 0; \
        } \
    } while (0)

static dak_system_pulse_sample_v1 make_sample(
    uint32_t component_id,
    uint32_t generation,
    uint64_t observed_at_ms,
    dak_system_pulse_state state,
    const char *name
)
{
    dak_system_pulse_sample_v1 sample;

    (void)memset(&sample, 0, sizeof(sample));
    sample.struct_size = (uint32_t)sizeof(sample);
    sample.abi_version = DAK_SYSTEM_PULSE_ABI_VERSION;
    sample.component_id = component_id;
    sample.generation = generation;
    sample.observed_at_ms = observed_at_ms;
    sample.state = state;
    (void)snprintf(sample.name, sizeof(sample.name), "%s", name);
    return sample;
}

static int test_empty_registry_is_unknown(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_summary_v1 summary;

    CHECK(dak_system_pulse_init(&registry, 5000u) == DAK_SYSTEM_PULSE_OK);
    CHECK(registry.count == 0u);
    CHECK(dak_system_pulse_snapshot(&registry, 100u, &summary) == DAK_SYSTEM_PULSE_OK);
    CHECK(summary.health == DAK_SYSTEM_PULSE_HEALTH_UNKNOWN);
    CHECK(summary.component_count == 0u);
    CHECK(dak_system_pulse_init(&registry, 0u) == DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_init(NULL, 100u) == DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    return 1;
}

static int test_publish_update_and_find(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_summary_v1 summary;
    dak_system_pulse_sample_v1 sample;

    CHECK(dak_system_pulse_init(&registry, 100u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(10u, 1u, 1000u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    CHECK(dak_system_pulse_find(&registry, 10u) != NULL);
    CHECK(strcmp(dak_system_pulse_find(&registry, 10u)->name, "kernel") == 0);
    CHECK(dak_system_pulse_find(&registry, 11u) == NULL);

    sample = make_sample(10u, 1u, 1010u, DAK_SYSTEM_PULSE_STATE_DEGRADED, "kernel");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    CHECK(registry.count == 1u);
    CHECK(dak_system_pulse_snapshot(&registry, 1015u, &summary) == DAK_SYSTEM_PULSE_OK);
    CHECK(summary.degraded_count == 1u);
    CHECK(summary.healthy_count == 0u);
    CHECK(summary.health == DAK_SYSTEM_PULSE_HEALTH_DEGRADED);
    return 1;
}

static int test_aggregation_and_staleness(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_summary_v1 summary;
    dak_system_pulse_sample_v1 sample;

    CHECK(dak_system_pulse_init(&registry, 100u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(1u, 1u, 980u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(2u, 1u, 990u, DAK_SYSTEM_PULSE_STATE_DEGRADED, "storage");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(3u, 1u, 995u, DAK_SYSTEM_PULSE_STATE_FAILED, "network");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);

    CHECK(dak_system_pulse_snapshot(&registry, 1000u, &summary) == DAK_SYSTEM_PULSE_OK);
    CHECK(summary.component_count == 3u);
    CHECK(summary.healthy_count == 1u);
    CHECK(summary.degraded_count == 1u);
    CHECK(summary.failed_count == 1u);
    CHECK(summary.stale_count == 0u);
    CHECK(summary.oldest_sample_at_ms == 980u);
    CHECK(summary.newest_sample_at_ms == 995u);
    CHECK(summary.health == DAK_SYSTEM_PULSE_HEALTH_FAILED);

    CHECK(dak_system_pulse_init(&registry, 50u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(4u, 1u, 100u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "mora");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    CHECK(dak_system_pulse_snapshot(&registry, 151u, &summary) == DAK_SYSTEM_PULSE_OK);
    CHECK(summary.stale_count == 1u);
    CHECK(summary.health == DAK_SYSTEM_PULSE_HEALTH_DEGRADED);
    return 1;
}

static int test_generation_and_timestamp_guards(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_sample_v1 sample;

    CHECK(dak_system_pulse_init(&registry, 100u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(7u, 2u, 200u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "device-fabric");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);

    sample = make_sample(7u, 1u, 300u, DAK_SYSTEM_PULSE_STATE_FAILED, "device-fabric");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_STALE_GENERATION);

    sample = make_sample(7u, 2u, 199u, DAK_SYSTEM_PULSE_STATE_FAILED, "device-fabric");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OUT_OF_ORDER);

    sample = make_sample(7u, 3u, 201u, DAK_SYSTEM_PULSE_STATE_STARTING, "device-fabric");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    CHECK(dak_system_pulse_find(&registry, 7u)->generation == 3u);
    CHECK(dak_system_pulse_find(&registry, 7u)->state == DAK_SYSTEM_PULSE_STATE_STARTING);
    return 1;
}

static int test_capacity_is_fixed(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_sample_v1 sample;
    uint32_t index;

    CHECK(dak_system_pulse_init(&registry, 1000u) == DAK_SYSTEM_PULSE_OK);
    for (index = 0u; index < DAK_SYSTEM_PULSE_COMPONENT_CAPACITY; ++index) {
        char name[DAK_SYSTEM_PULSE_NAME_CAPACITY];
        (void)snprintf(name, sizeof(name), "component-%u", (unsigned)index);
        sample = make_sample(index + 1u, 1u, 1u, DAK_SYSTEM_PULSE_STATE_STARTING, name);
        CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    }
    CHECK(registry.count == DAK_SYSTEM_PULSE_COMPONENT_CAPACITY);
    sample = make_sample(1000u, 1u, 1u, DAK_SYSTEM_PULSE_STATE_STARTING, "overflow");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_FULL);
    return 1;
}

static int test_invalid_samples_fail_closed(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_sample_v1 sample;

    CHECK(dak_system_pulse_init(&registry, 100u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    sample.abi_version = 9u;
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_ABI);

    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    sample.component_id = 0u;
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_SAMPLE);

    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    sample.generation = 0u;
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_SAMPLE);

    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    sample.name[0] = '\0';
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_SAMPLE);

    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    (void)memset(sample.name, 'x', sizeof(sample.name));
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_SAMPLE);

    sample = make_sample(1u, 1u, 10u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    sample.state = (dak_system_pulse_state)99;
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_BAD_SAMPLE);
    CHECK(dak_system_pulse_publish(&registry, NULL) == DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_publish(NULL, &sample) == DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    return 1;
}

static int test_clock_regression_and_status_names(void)
{
    dak_system_pulse_registry_v1 registry;
    dak_system_pulse_summary_v1 summary;
    dak_system_pulse_sample_v1 sample;

    CHECK(dak_system_pulse_init(&registry, 100u) == DAK_SYSTEM_PULSE_OK);
    sample = make_sample(1u, 1u, 500u, DAK_SYSTEM_PULSE_STATE_HEALTHY, "kernel");
    CHECK(dak_system_pulse_publish(&registry, &sample) == DAK_SYSTEM_PULSE_OK);
    CHECK(dak_system_pulse_snapshot(&registry, 499u, &summary) ==
        DAK_SYSTEM_PULSE_CLOCK_REGRESSION);
    CHECK(dak_system_pulse_state_name(DAK_SYSTEM_PULSE_STATE_HEALTHY)[0] == 'h');
    CHECK(strcmp(dak_system_pulse_health_name(DAK_SYSTEM_PULSE_HEALTH_FAILED), "failed") == 0);
    CHECK(strcmp(dak_system_pulse_result_name(DAK_SYSTEM_PULSE_OUT_OF_ORDER), "out-of-order") == 0);
    return 1;
}

int main(void)
{
    if (!test_empty_registry_is_unknown() ||
        !test_publish_update_and_find() ||
        !test_aggregation_and_staleness() ||
        !test_generation_and_timestamp_guards() ||
        !test_capacity_is_fixed() ||
        !test_invalid_samples_fail_closed() ||
        !test_clock_regression_and_status_names()) {
        return 1;
    }

    (void)puts("DAK System Pulse tests passed");
    return 0;
}
