#ifndef DAK_EVENT_JOURNAL_H
#define DAK_EVENT_JOURNAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_EVENT_JOURNAL_MAX_RECORDS 4096u
#define DAK_EVENT_MESSAGE_CAPACITY 96u

typedef enum {
    DAK_EVENT_INFO = 1,
    DAK_EVENT_WARNING = 2,
    DAK_EVENT_ERROR = 3,
    DAK_EVENT_CRITICAL = 4
} dak_event_severity;

typedef enum {
    DAK_EVENT_JOURNAL_OK = 0,
    DAK_EVENT_JOURNAL_INVALID_ARGUMENT = -1,
    DAK_EVENT_JOURNAL_INVALID_EVENT = -2,
    DAK_EVENT_JOURNAL_FULL = -3,
    DAK_EVENT_JOURNAL_SEQUENCE_EXHAUSTED = -4,
    DAK_EVENT_JOURNAL_NOT_FOUND = -5
} dak_event_journal_status;

typedef struct {
    uint64_t monotonic_ticks;
    uint32_t subsystem;
    uint16_t code;
    uint8_t severity;
    char message[DAK_EVENT_MESSAGE_CAPACITY];
} dak_event_input;

typedef struct {
    uint64_t sequence;
    dak_event_input event;
} dak_event_record;

typedef struct {
    dak_event_record *records;
    size_t count;
    size_t capacity;
    uint64_t next_sequence;
    uint64_t dropped_count;
} dak_event_journal;

/* Fixed-capacity, caller-owned storage. No allocation, I/O, locks or hardware access. */
dak_event_journal_status dak_event_journal_init(
    dak_event_journal *journal,
    dak_event_record *storage,
    size_t capacity
);

/* Appends in sequence order. Monotonic timestamps may stay equal but never regress. */
dak_event_journal_status dak_event_journal_append(
    dak_event_journal *journal,
    const dak_event_input *event,
    uint64_t *assigned_sequence
);

dak_event_journal_status dak_event_journal_read(
    const dak_event_journal *journal,
    size_t index,
    dak_event_record *out_record
);

const char *dak_event_journal_status_name(dak_event_journal_status status);

#ifdef __cplusplus
}
#endif
#endif
