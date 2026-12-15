#include "cycle_sentinel.h"

#include <stddef.h>
#include <stdint.h>

static uint32_t event_weight(uint32_t event_code)
{
    switch (event_code) {
    case DAK_CYCLE_EVENT_BOOT:
    case DAK_CYCLE_EVENT_OBSERVATION:
    case DAK_CYCLE_EVENT_RECOVERY_VERIFIED:
        return 0u;
    case DAK_CYCLE_EVENT_ACCESS_DENIED:
        return 250u;
    case DAK_CYCLE_EVENT_REPLAY_DETECTED:
        return 1250u;
    case DAK_CYCLE_EVENT_INTEGRITY_FAILURE:
        return 2500u;
    case DAK_CYCLE_EVENT_RESOURCE_PRESSURE:
        return 750u;
    default:
        return UINT32_MAX;
    }
}

static int event_valid(uint64_t subject_id, uint32_t event_code, uint32_t impact)
{
    const uint32_t weight = event_weight(event_code);

    if (weight == UINT32_MAX || impact > DAK_CYCLE_SENTINEL_MAX_IMPACT) {
        return 0;
    }
    if (weight == 0u) {
        return impact == 0u;
    }
    return impact != 0u && subject_id != 0u;
}

int dak_cycle_sentinel_state_valid(const dak_cycle_sentinel *sentinel)
{
    if (sentinel == NULL || sentinel->initialized != 1u ||
        sentinel->generation == 0u || sentinel->next_sequence == 0u ||
        sentinel->count > DAK_CYCLE_SENTINEL_HISTORY_CAPACITY ||
        sentinel->next_slot >= DAK_CYCLE_SENTINEL_HISTORY_CAPACITY ||
        sentinel->reserved != 0u) {
        return 0;
    }
    if (sentinel->count == 0u) {
        return sentinel->next_slot == 0u && sentinel->last_logical_tick == 0u;
    }
    if (sentinel->count < DAK_CYCLE_SENTINEL_HISTORY_CAPACITY &&
        sentinel->next_slot != sentinel->count) {
        return 0;
    }

    const uint32_t oldest =
        (sentinel->next_slot + DAK_CYCLE_SENTINEL_HISTORY_CAPACITY - sentinel->count) %
        DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
    uint64_t previous_sequence = 0u;
    uint64_t previous_tick = 0u;

    for (uint32_t index = 0u; index < sentinel->count; ++index) {
        const uint32_t slot = (oldest + index) % DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
        const dak_cycle_event *event = &sentinel->history[slot];
        if (event->sequence == 0u ||
            (index != 0u && event->sequence != previous_sequence + 1u) ||
            (index != 0u && event->logical_tick < previous_tick) ||
            !event_valid(event->subject_id, event->code, event->impact)) {
            return 0;
        }
        previous_sequence = event->sequence;
        previous_tick = event->logical_tick;
    }

    if (previous_tick != sentinel->last_logical_tick ||
        previous_sequence == UINT64_MAX ||
        sentinel->next_sequence != previous_sequence + 1u) {
        return 0;
    }
    return 1;
}

dak_cycle_status dak_cycle_sentinel_init(dak_cycle_sentinel *sentinel)
{
    if (sentinel == NULL) {
        return DAK_CYCLE_STATUS_INVALID_ARGUMENT;
    }

    sentinel->generation = 1u;
    sentinel->next_sequence = 1u;
    sentinel->last_logical_tick = 0u;
    sentinel->count = 0u;
    sentinel->next_slot = 0u;
    sentinel->initialized = 1u;
    sentinel->reserved = 0u;

    for (uint32_t index = 0u; index < DAK_CYCLE_SENTINEL_HISTORY_CAPACITY; ++index) {
        sentinel->history[index].sequence = 0u;
        sentinel->history[index].logical_tick = 0u;
        sentinel->history[index].subject_id = 0u;
        sentinel->history[index].code = 0u;
        sentinel->history[index].impact = 0u;
    }

    return DAK_CYCLE_STATUS_OK;
}

dak_cycle_status dak_cycle_sentinel_record(
    dak_cycle_sentinel *sentinel,
    uint64_t logical_tick,
    uint64_t subject_id,
    uint32_t event_code,
    uint32_t impact
)
{
    dak_cycle_event *event;

    if (sentinel == NULL) {
        return DAK_CYCLE_STATUS_INVALID_ARGUMENT;
    }
    if (sentinel->initialized != 1u) {
        return DAK_CYCLE_STATUS_NOT_INITIALIZED;
    }
    if (!dak_cycle_sentinel_state_valid(sentinel)) {
        return DAK_CYCLE_STATUS_CORRUPT_STATE;
    }
    if (!event_valid(subject_id, event_code, impact)) {
        return DAK_CYCLE_STATUS_INVALID_EVENT;
    }
    if (sentinel->count != 0u && logical_tick < sentinel->last_logical_tick) {
        return DAK_CYCLE_STATUS_TIME_REVERSED;
    }
    if (sentinel->next_sequence == UINT64_MAX) {
        return DAK_CYCLE_STATUS_SEQUENCE_EXHAUSTED;
    }

    event = &sentinel->history[sentinel->next_slot];
    event->sequence = sentinel->next_sequence;
    event->logical_tick = logical_tick;
    event->subject_id = subject_id;
    event->code = event_code;
    event->impact = impact;

    ++sentinel->next_sequence;
    sentinel->last_logical_tick = logical_tick;
    sentinel->next_slot = (sentinel->next_slot + 1u) % DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
    if (sentinel->count < DAK_CYCLE_SENTINEL_HISTORY_CAPACITY) {
        ++sentinel->count;
    }

    return DAK_CYCLE_STATUS_OK;
}

dak_cycle_status dak_cycle_sentinel_assess(
    const dak_cycle_sentinel *sentinel,
    dak_cycle_assessment *assessment
)
{
    uint64_t score = 0u;
    uint32_t state = DAK_CYCLE_RISK_WATCHING;
    uint32_t recommendation = DAK_CYCLE_RECOMMEND_NONE;

    if (sentinel == NULL || assessment == NULL) {
        return DAK_CYCLE_STATUS_INVALID_ARGUMENT;
    }
    if (sentinel->initialized != 1u) {
        return DAK_CYCLE_STATUS_NOT_INITIALIZED;
    }
    if (!dak_cycle_sentinel_state_valid(sentinel)) {
        return DAK_CYCLE_STATUS_CORRUPT_STATE;
    }

    const uint32_t oldest =
        (sentinel->next_slot + DAK_CYCLE_SENTINEL_HISTORY_CAPACITY - sentinel->count) %
        DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
    for (uint32_t index = 0u; index < sentinel->count; ++index) {
        const uint32_t slot = (oldest + index) % DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
        const dak_cycle_event *event = &sentinel->history[slot];
        const uint64_t weight = (uint64_t)event_weight(event->code);
        const uint64_t points = (weight * (uint64_t)event->impact) / 1000u;
        score += points;
    }

    if (score >= DAK_CYCLE_SENTINEL_CONTAINMENT_THRESHOLD) {
        state = DAK_CYCLE_RISK_CONTAINMENT_RECOMMENDED;
        recommendation = DAK_CYCLE_RECOMMEND_CONTAINMENT;
    } else if (score >= DAK_CYCLE_SENTINEL_REVIEW_THRESHOLD) {
        state = DAK_CYCLE_RISK_REVIEW_REQUIRED;
        recommendation = DAK_CYCLE_RECOMMEND_REVIEW;
    }

    assessment->generation = sentinel->generation;
    assessment->risk_score = score;
    assessment->event_count = sentinel->count;
    assessment->state = state;
    assessment->recommendation = recommendation;
    assessment->reserved = 0u;
    return DAK_CYCLE_STATUS_OK;
}

dak_cycle_status dak_cycle_sentinel_event_at(
    const dak_cycle_sentinel *sentinel,
    uint32_t oldest_first_index,
    dak_cycle_event *event
)
{
    uint32_t oldest;
    uint32_t slot;

    if (sentinel == NULL || event == NULL) {
        return DAK_CYCLE_STATUS_INVALID_ARGUMENT;
    }
    if (sentinel->initialized != 1u) {
        return DAK_CYCLE_STATUS_NOT_INITIALIZED;
    }
    if (!dak_cycle_sentinel_state_valid(sentinel)) {
        return DAK_CYCLE_STATUS_CORRUPT_STATE;
    }
    if (oldest_first_index >= sentinel->count) {
        return DAK_CYCLE_STATUS_INVALID_ARGUMENT;
    }

    oldest = (sentinel->next_slot + DAK_CYCLE_SENTINEL_HISTORY_CAPACITY - sentinel->count) %
        DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
    slot = (oldest + oldest_first_index) % DAK_CYCLE_SENTINEL_HISTORY_CAPACITY;
    *event = sentinel->history[slot];
    return DAK_CYCLE_STATUS_OK;
}
