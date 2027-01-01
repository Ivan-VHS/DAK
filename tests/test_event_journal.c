#include "event_journal.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

static dak_event_input event_at(uint64_t ticks, uint32_t subsystem, uint16_t code,
                                uint8_t severity, const char *message) {
    dak_event_input event;
    memset(&event, 0, sizeof event);
    event.monotonic_ticks = ticks;
    event.subsystem = subsystem;
    event.code = code;
    event.severity = severity;
    size_t index = 0u;
    while (index + 1u < sizeof event.message && message[index] != '\0') {
        event.message[index] = message[index];
        ++index;
    }
    event.message[index] = '\0';
    return event;
}

int main(void) {
    dak_event_record storage[2];
    dak_event_journal journal;
    dak_event_record readback;
    dak_event_input first = event_at(10u, 1u, 100u, DAK_EVENT_INFO, "boot handoff accepted");
    dak_event_input second = event_at(10u, 2u, 200u, DAK_EVENT_WARNING, "memory region skipped");
    dak_event_input third = event_at(11u, 2u, 201u, DAK_EVENT_ERROR, "allocator exhausted");
    uint64_t sequence = 0u;

    assert(dak_event_journal_init(&journal, storage, 2u) == DAK_EVENT_JOURNAL_OK);
    assert(dak_event_journal_append(&journal, &first, &sequence) == DAK_EVENT_JOURNAL_OK);
    assert(sequence == 1u && journal.count == 1u);
    assert(dak_event_journal_append(&journal, &second, &sequence) == DAK_EVENT_JOURNAL_OK);
    assert(sequence == 2u && journal.count == 2u);
    assert(dak_event_journal_read(&journal, 0u, &readback) == DAK_EVENT_JOURNAL_OK);
    assert(readback.sequence == 1u && strcmp(readback.event.message, first.message) == 0);
    assert(dak_event_journal_append(&journal, &third, &sequence) == DAK_EVENT_JOURNAL_FULL);
    assert(sequence == 0u && journal.dropped_count == 1u && journal.count == 2u);
    assert(dak_event_journal_read(&journal, 2u, &readback) == DAK_EVENT_JOURNAL_NOT_FOUND);

    third.monotonic_ticks = 9u;
    assert(dak_event_journal_append(&journal, &third, NULL) == DAK_EVENT_JOURNAL_INVALID_EVENT);
    third.monotonic_ticks = 11u;
    third.severity = 9u;
    assert(dak_event_journal_append(&journal, &third, NULL) == DAK_EVENT_JOURNAL_INVALID_EVENT);
    third.severity = DAK_EVENT_ERROR;
    third.message[0] = '\n';
    assert(dak_event_journal_append(&journal, &third, NULL) == DAK_EVENT_JOURNAL_INVALID_EVENT);

    assert(dak_event_journal_init(NULL, storage, 2u) == DAK_EVENT_JOURNAL_INVALID_ARGUMENT);
    assert(dak_event_journal_init(&journal, storage, 0u) == DAK_EVENT_JOURNAL_INVALID_ARGUMENT);
    assert(strcmp(dak_event_journal_status_name(DAK_EVENT_JOURNAL_OK), "ok") == 0);
    return 0;
}
