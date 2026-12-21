#include "cycle_sentinel.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_initial_state_and_validation(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_assessment assessment;

    memset(&sentinel, 0, sizeof(sentinel));
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_NOT_INITIALIZED);
    CHECK(dak_cycle_sentinel_init(NULL) == DAK_CYCLE_STATUS_INVALID_ARGUMENT);
    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_state_valid(&sentinel));
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_OK);
    CHECK(assessment.generation == 1u);
    CHECK(assessment.event_count == 0u);
    CHECK(assessment.risk_score == 0u);
    CHECK(assessment.state == DAK_CYCLE_RISK_WATCHING);
    CHECK(assessment.recommendation == DAK_CYCLE_RECOMMEND_NONE);
    return 1;
}

static int test_bounded_event_validation_and_time(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_assessment assessment;

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_record(&sentinel, 10u, 0u, DAK_CYCLE_EVENT_BOOT, 0u) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_record(&sentinel, 12u, 0u, DAK_CYCLE_EVENT_OBSERVATION, 0u) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_record(&sentinel, 11u, 0u, DAK_CYCLE_EVENT_OBSERVATION, 0u) == DAK_CYCLE_STATUS_TIME_REVERSED);
    CHECK(dak_cycle_sentinel_record(&sentinel, 12u, 7u, DAK_CYCLE_EVENT_ACCESS_DENIED, 0u) == DAK_CYCLE_STATUS_INVALID_EVENT);
    CHECK(dak_cycle_sentinel_record(&sentinel, 12u, 0u, DAK_CYCLE_EVENT_ACCESS_DENIED, 500u) == DAK_CYCLE_STATUS_INVALID_EVENT);
    CHECK(dak_cycle_sentinel_record(&sentinel, 12u, 7u, 99u, 500u) == DAK_CYCLE_STATUS_INVALID_EVENT);
    CHECK(dak_cycle_sentinel_record(&sentinel, 12u, 0u, DAK_CYCLE_EVENT_OBSERVATION, 1001u) == DAK_CYCLE_STATUS_INVALID_EVENT);
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_OK);
    CHECK(assessment.event_count == 2u);
    CHECK(assessment.risk_score == 0u);
    return 1;
}

static int test_advisory_thresholds_without_side_effects(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_assessment assessment;

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    for (uint64_t tick = 1u; tick <= 8u; ++tick) {
        CHECK(dak_cycle_sentinel_record(
            &sentinel, tick, 42u, DAK_CYCLE_EVENT_ACCESS_DENIED, 1000u
        ) == DAK_CYCLE_STATUS_OK);
    }
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_OK);
    CHECK(assessment.risk_score == DAK_CYCLE_SENTINEL_REVIEW_THRESHOLD);
    CHECK(assessment.state == DAK_CYCLE_RISK_REVIEW_REQUIRED);
    CHECK(assessment.recommendation == DAK_CYCLE_RECOMMEND_REVIEW);

    for (uint64_t tick = 9u; tick <= 12u; ++tick) {
        CHECK(dak_cycle_sentinel_record(
            &sentinel, tick, 42u, DAK_CYCLE_EVENT_REPLAY_DETECTED, 1000u
        ) == DAK_CYCLE_STATUS_OK);
    }
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_OK);
    CHECK(assessment.risk_score == 7000u);
    CHECK(assessment.state == DAK_CYCLE_RISK_CONTAINMENT_RECOMMENDED);
    CHECK(assessment.recommendation == DAK_CYCLE_RECOMMEND_CONTAINMENT);
    CHECK(sentinel.count == 12u);
    CHECK(dak_cycle_sentinel_state_valid(&sentinel));
    return 1;
}

static int test_ring_retention_and_readback(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_event event;
    dak_cycle_assessment assessment;

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    for (uint64_t tick = 1u; tick <= 4u; ++tick) {
        CHECK(dak_cycle_sentinel_record(
            &sentinel, tick, 88u, DAK_CYCLE_EVENT_REPLAY_DETECTED, 1000u
        ) == DAK_CYCLE_STATUS_OK);
    }
    for (uint64_t tick = 5u; tick <= DAK_CYCLE_SENTINEL_HISTORY_CAPACITY; ++tick) {
        CHECK(dak_cycle_sentinel_record(
            &sentinel, tick, 0u, DAK_CYCLE_EVENT_OBSERVATION, 0u
        ) == DAK_CYCLE_STATUS_OK);
    }
    CHECK(sentinel.count == DAK_CYCLE_SENTINEL_HISTORY_CAPACITY);
    CHECK(dak_cycle_sentinel_event_at(&sentinel, 0u, &event) == DAK_CYCLE_STATUS_OK);
    CHECK(event.sequence == 1u);
    CHECK(event.code == DAK_CYCLE_EVENT_REPLAY_DETECTED);

    CHECK(dak_cycle_sentinel_record(
        &sentinel, DAK_CYCLE_SENTINEL_HISTORY_CAPACITY + 1u, 0u,
        DAK_CYCLE_EVENT_OBSERVATION, 0u
    ) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_event_at(&sentinel, 0u, &event) == DAK_CYCLE_STATUS_OK);
    CHECK(event.sequence == 2u);
    CHECK(event.code == DAK_CYCLE_EVENT_REPLAY_DETECTED);
    CHECK(dak_cycle_sentinel_record(
        &sentinel, DAK_CYCLE_SENTINEL_HISTORY_CAPACITY + 2u, 0u,
        DAK_CYCLE_EVENT_OBSERVATION, 0u
    ) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_event_at(&sentinel, 0u, &event) == DAK_CYCLE_STATUS_OK);
    CHECK(event.sequence == 3u);
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_OK);
    CHECK(assessment.risk_score == 2500u);
    CHECK(assessment.state == DAK_CYCLE_RISK_REVIEW_REQUIRED);
    CHECK(dak_cycle_sentinel_event_at(&sentinel, DAK_CYCLE_SENTINEL_HISTORY_CAPACITY, &event) ==
          DAK_CYCLE_STATUS_INVALID_ARGUMENT);
    return 1;
}

static int test_sequence_exhaustion_and_corrupt_state(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_assessment assessment;

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    sentinel.history[0].sequence = UINT64_MAX - 1u;
    sentinel.history[0].logical_tick = 0u;
    sentinel.history[0].subject_id = 0u;
    sentinel.history[0].code = DAK_CYCLE_EVENT_BOOT;
    sentinel.history[0].impact = 0u;
    sentinel.count = 1u;
    sentinel.next_slot = 1u;
    sentinel.next_sequence = UINT64_MAX;
    CHECK(dak_cycle_sentinel_state_valid(&sentinel));
    CHECK(dak_cycle_sentinel_record(
        &sentinel, 1u, 0u, DAK_CYCLE_EVENT_OBSERVATION, 0u
    ) == DAK_CYCLE_STATUS_SEQUENCE_EXHAUSTED);

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_record(
        &sentinel, 1u, 0u, DAK_CYCLE_EVENT_BOOT, 0u
    ) == DAK_CYCLE_STATUS_OK);
    sentinel.history[0].impact = 1001u;
    CHECK(!dak_cycle_sentinel_state_valid(&sentinel));
    CHECK(dak_cycle_sentinel_assess(&sentinel, &assessment) == DAK_CYCLE_STATUS_CORRUPT_STATE);
    return 1;
}

static int test_recovery_signal_is_non_destructive(void)
{
    dak_cycle_sentinel sentinel;
    dak_cycle_assessment before;
    dak_cycle_assessment after;

    CHECK(dak_cycle_sentinel_init(&sentinel) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_record(
        &sentinel, 1u, 5u, DAK_CYCLE_EVENT_INTEGRITY_FAILURE, 1000u
    ) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_assess(&sentinel, &before) == DAK_CYCLE_STATUS_OK);
    CHECK(before.recommendation == DAK_CYCLE_RECOMMEND_REVIEW);
    CHECK(dak_cycle_sentinel_record(
        &sentinel, 2u, 0u, DAK_CYCLE_EVENT_RECOVERY_VERIFIED, 0u
    ) == DAK_CYCLE_STATUS_OK);
    CHECK(dak_cycle_sentinel_assess(&sentinel, &after) == DAK_CYCLE_STATUS_OK);
    CHECK(after.risk_score == before.risk_score);
    CHECK(after.event_count == before.event_count + 1u);
    CHECK(after.recommendation == DAK_CYCLE_RECOMMEND_REVIEW);
    return 1;
}

int main(void)
{
    CHECK(test_initial_state_and_validation());
    CHECK(test_bounded_event_validation_and_time());
    CHECK(test_advisory_thresholds_without_side_effects());
    CHECK(test_ring_retention_and_readback());
    CHECK(test_sequence_exhaustion_and_corrupt_state());
    CHECK(test_recovery_signal_is_non_destructive());
    puts("DAK Cycle Sentinel contracts passed");
    return 0;
}
