#include "event_journal.h"

#include <string.h>

static int message_valid(const char message[DAK_EVENT_MESSAGE_CAPACITY]) {
    size_t index;
    if (message == NULL) return 0;
    for (index = 0u; index < DAK_EVENT_MESSAGE_CAPACITY; ++index) {
        const unsigned char value = (unsigned char)message[index];
        if (value == 0u) return index != 0u;
        if (value < 0x20u || value > 0x7eu) return 0;
    }
    return 0;
}

static int event_valid(const dak_event_input *event) {
    return event != NULL && event->subsystem != 0u && event->code != 0u &&
        event->severity >= DAK_EVENT_INFO &&
        event->severity <= DAK_EVENT_CRITICAL &&
        message_valid(event->message);
}

static void increment_dropped(dak_event_journal *journal) {
    if (journal->dropped_count != UINT64_MAX) ++journal->dropped_count;
}

dak_event_journal_status dak_event_journal_init(
    dak_event_journal *journal,
    dak_event_record *storage,
    size_t capacity
) {
    if (journal == NULL || storage == NULL || capacity == 0u ||
        capacity > DAK_EVENT_JOURNAL_MAX_RECORDS) {
        return DAK_EVENT_JOURNAL_INVALID_ARGUMENT;
    }
    journal->records = storage;
    journal->count = 0u;
    journal->capacity = capacity;
    journal->next_sequence = 1u;
    journal->dropped_count = 0u;
    return DAK_EVENT_JOURNAL_OK;
}

dak_event_journal_status dak_event_journal_append(
    dak_event_journal *journal,
    const dak_event_input *event,
    uint64_t *assigned_sequence
) {
    dak_event_record *record;
    if (assigned_sequence != NULL) *assigned_sequence = 0u;
    if (journal == NULL || journal->records == NULL || journal->capacity == 0u ||
        journal->capacity > DAK_EVENT_JOURNAL_MAX_RECORDS ||
        journal->count > journal->capacity || journal->next_sequence == 0u) {
        return DAK_EVENT_JOURNAL_INVALID_ARGUMENT;
    }
    if (!event_valid(event)) return DAK_EVENT_JOURNAL_INVALID_EVENT;
    if (journal->count != 0u &&
        event->monotonic_ticks < journal->records[journal->count - 1u].event.monotonic_ticks) {
        return DAK_EVENT_JOURNAL_INVALID_EVENT;
    }
    if (journal->count == journal->capacity) {
        increment_dropped(journal);
        return DAK_EVENT_JOURNAL_FULL;
    }
    if (journal->next_sequence == UINT64_MAX) {
        return DAK_EVENT_JOURNAL_SEQUENCE_EXHAUSTED;
    }
    record = &journal->records[journal->count];
    record->sequence = journal->next_sequence;
    record->event = *event;
    if (assigned_sequence != NULL) *assigned_sequence = record->sequence;
    ++journal->count;
    ++journal->next_sequence;
    return DAK_EVENT_JOURNAL_OK;
}

dak_event_journal_status dak_event_journal_read(
    const dak_event_journal *journal,
    size_t index,
    dak_event_record *out_record
) {
    if (journal == NULL || journal->records == NULL || out_record == NULL ||
        journal->count > journal->capacity || journal->capacity > DAK_EVENT_JOURNAL_MAX_RECORDS) {
        return DAK_EVENT_JOURNAL_INVALID_ARGUMENT;
    }
    if (index >= journal->count) return DAK_EVENT_JOURNAL_NOT_FOUND;
    *out_record = journal->records[index];
    return DAK_EVENT_JOURNAL_OK;
}

const char *dak_event_journal_status_name(dak_event_journal_status status) {
    switch (status) {
        case DAK_EVENT_JOURNAL_OK: return "ok";
        case DAK_EVENT_JOURNAL_INVALID_ARGUMENT: return "invalid argument";
        case DAK_EVENT_JOURNAL_INVALID_EVENT: return "invalid event";
        case DAK_EVENT_JOURNAL_FULL: return "journal full";
        case DAK_EVENT_JOURNAL_SEQUENCE_EXHAUSTED: return "sequence exhausted";
        case DAK_EVENT_JOURNAL_NOT_FOUND: return "record not found";
        default: return "unknown event journal status";
    }
}
