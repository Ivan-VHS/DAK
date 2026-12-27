#include "dak/aether_pulse.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        ++failures; \
    } \
} while (0)

static dak_aether_pulse_sample_v1 make_sample(uint64_t generation,
                                              uint64_t sequence,
                                              uint64_t timestamp_ms)
{
    dak_aether_pulse_sample_v1 sample;
    (void)memset(&sample, 0, sizeof(sample));
    sample.session_generation = generation;
    sample.sequence = sequence;
    sample.monotonic_ms = timestamp_ms;
    sample.valid_mask = DAK_AETHER_PULSE_METRIC_ALL;
    sample.cpu_pressure_permille = 350U;
    sample.memory_pressure_permille = 420U;
    sample.thermal_pressure_permille = 180U;
    sample.io_pressure_permille = 250U;
    return sample;
}

static void test_opt_in_lifecycle(void)
{
    dak_aether_pulse pulse;
    dak_aether_pulse_state_v1 state;
    dak_aether_pulse_sample_v1 sample;

    CHECK(dak_aether_pulse_init(&pulse, 0U) == DAK_AETHER_PULSE_OK);
    CHECK(pulse.sample_interval_ms == DAK_AETHER_PULSE_DEFAULT_INTERVAL_MS);
    CHECK(dak_aether_pulse_start(&pulse, 0U) == DAK_AETHER_PULSE_CONSENT_REQUIRED);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    CHECK(state.collecting == 0U && state.user_opt_in == 0U);

    sample = make_sample(1U, 1U, 1000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_STATE);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_ALREADY_RUNNING);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    CHECK(state.generation == 1U && state.collecting == 1U && state.user_opt_in == 1U);

    sample = make_sample(state.generation, 1U, 1000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_stop(&pulse) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    CHECK(state.collecting == 0U && state.user_opt_in == 0U && state.retained_samples == 0U);
    CHECK(dak_aether_pulse_latest(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_STATE);
    CHECK(dak_aether_pulse_stop(&pulse) == DAK_AETHER_PULSE_NOT_RUNNING);
}

static void test_contract_and_cadence(void)
{
    dak_aether_pulse pulse;
    dak_aether_pulse_state_v1 state;
    dak_aether_pulse_sample_v1 sample;

    CHECK(dak_aether_pulse_init(&pulse, 5000U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_init(&pulse, 999U) == DAK_AETHER_PULSE_INVALID_ARGUMENT);
    CHECK(dak_aether_pulse_init(&pulse, 60001U) == DAK_AETHER_PULSE_INVALID_ARGUMENT);
    CHECK(dak_aether_pulse_init(&pulse, 5000U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);

    sample = make_sample(state.generation, 1U, 1000U);
    sample.valid_mask |= UINT32_C(0x80);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_SAMPLE);

    sample = make_sample(state.generation, 1U, 1000U);
    sample.cpu_pressure_permille = 1001U;
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_SAMPLE);

    sample = make_sample(state.generation, 1U, 1000U);
    sample.valid_mask &= ~DAK_AETHER_PULSE_METRIC_IO;
    sample.io_pressure_permille = 1U;
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_SAMPLE);

    sample = make_sample(state.generation, 1U, 1000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_OK);

    sample = make_sample(state.generation, 2U, 5999U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_SAMPLE_TOO_SOON);
    sample.monotonic_ms = 6000U;
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_OK);

    sample = make_sample(state.generation, 2U, 11000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_SEQUENCE_NOT_MONOTONIC);
    sample = make_sample(state.generation, 3U, 6000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_TIME_NOT_MONOTONIC);
    sample = make_sample(state.generation + 1U, 3U, 11000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_STATE);
}

static void test_history_capacity_and_retention(void)
{
    dak_aether_pulse pulse;
    dak_aether_pulse_state_v1 state;
    dak_aether_pulse_sample_v1 sample;

    CHECK(dak_aether_pulse_init(&pulse, 1000U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);

    for (uint64_t i = 0U; i < 310U; ++i) {
        sample = make_sample(state.generation, i + 1U, i * 1000U);
        CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_OK);
    }

    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    CHECK(state.retained_samples == DAK_AETHER_PULSE_HISTORY_CAPACITY);
    CHECK(dak_aether_pulse_history_at(&pulse, 0U, &sample) == DAK_AETHER_PULSE_OK);
    CHECK(sample.sequence == 11U);
    CHECK(dak_aether_pulse_latest(&pulse, &sample) == DAK_AETHER_PULSE_OK);
    CHECK(sample.sequence == 310U);
    CHECK(dak_aether_pulse_history_at(&pulse, DAK_AETHER_PULSE_HISTORY_CAPACITY, &sample) ==
          DAK_AETHER_PULSE_NOT_FOUND);

    CHECK(dak_aether_pulse_expire(&pulse, UINT64_C(610000)) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    CHECK(state.retained_samples == 0U);
    CHECK(dak_aether_pulse_latest(&pulse, &sample) == DAK_AETHER_PULSE_NOT_FOUND);
    sample = make_sample(state.generation, 311U, UINT64_C(609999));
    CHECK(dak_aether_pulse_publish(&pulse, &sample) ==
          DAK_AETHER_PULSE_TIME_NOT_MONOTONIC);
    CHECK(dak_aether_pulse_expire(&pulse, UINT64_C(609999)) ==
          DAK_AETHER_PULSE_TIME_NOT_MONOTONIC);
}

static void test_generation_invalidates_stale_provider_results(void)
{
    dak_aether_pulse pulse;
    dak_aether_pulse_state_v1 state;
    dak_aether_pulse_sample_v1 sample;
    uint64_t old_generation;

    CHECK(dak_aether_pulse_init(&pulse, 1000U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    old_generation = state.generation;
    CHECK(dak_aether_pulse_stop(&pulse) == DAK_AETHER_PULSE_OK);
    CHECK(dak_aether_pulse_start(&pulse, 1U) == DAK_AETHER_PULSE_OK);

    sample = make_sample(old_generation, 1U, 1000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_INVALID_STATE);
    CHECK(dak_aether_pulse_get_state(&pulse, &state) == DAK_AETHER_PULSE_OK);
    sample = make_sample(state.generation, 1U, 1000U);
    CHECK(dak_aether_pulse_publish(&pulse, &sample) == DAK_AETHER_PULSE_OK);
}

int main(void)
{
    test_opt_in_lifecycle();
    test_contract_and_cadence();
    test_history_capacity_and_retention();
    test_generation_invalidates_stale_provider_results();

    if (failures != 0) {
        (void)fprintf(stderr, "%d AETHER-PULSE test(s) failed.\n", failures);
        return 1;
    }
    (void)puts("AETHER-PULSE native contract tests passed");
    return 0;
}
