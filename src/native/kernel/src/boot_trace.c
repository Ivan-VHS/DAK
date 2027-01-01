#include "boot_trace.h"

#include <string.h>

static size_t text_length(const char *value, size_t capacity)
{
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_text(const char *value, size_t capacity, int empty_allowed)
{
    size_t index;
    const size_t length = text_length(value, capacity);
    if (length == capacity || (!empty_allowed && length == 0u)) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u && ch != '\t') return 0;
    }
    return 1;
}

static void copy_text(char *destination, size_t capacity, const char *source)
{
    size_t index = 0u;
    if (destination == NULL || capacity == 0u) return;
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    while (index + 1u < capacity && source[index] != '\0') {
        destination[index] = source[index];
        ++index;
    }
    destination[index] = '\0';
}

static size_t oldest_index(const duck_boot_trace *trace)
{
    return (trace->head + DUCK_BOOT_TRACE_CAPACITY - trace->count) %
           DUCK_BOOT_TRACE_CAPACITY;
}

const duck_boot_event *duck_boot_trace_find(
    const duck_boot_trace *trace,
    const char *stage
)
{
    size_t offset;
    if (trace == NULL || stage == NULL) return NULL;
    for (offset = trace->count; offset > 0u; --offset) {
        const size_t slot = (oldest_index(trace) + offset - 1u) %
                            DUCK_BOOT_TRACE_CAPACITY;
        const duck_boot_event *event = &trace->events[slot];
        if (strcmp(event->stage, stage) == 0) return event;
    }
    return NULL;
}

static int transition_allowed(duck_boot_state previous, duck_boot_state next)
{
    if (previous == DUCK_BOOT_PENDING) {
        return next == DUCK_BOOT_STARTED || next == DUCK_BOOT_SKIPPED;
    }
    if (previous == DUCK_BOOT_STARTED) {
        return next == DUCK_BOOT_COMPLETED || next == DUCK_BOOT_FAILED;
    }
    return 0;
}

void duck_boot_trace_init(duck_boot_trace *trace)
{
    if (trace != NULL) {
        memset(trace, 0, sizeof(*trace));
        trace->next_sequence = 1u;
    }
}

duck_boot_code duck_boot_trace_record(
    duck_boot_trace *trace,
    const char *stage,
    duck_boot_state state,
    duck_boot_level level,
    uint64_t timestamp,
    const char *detail
)
{
    const duck_boot_event *previous;
    duck_boot_event event;
    uint64_t last_timestamp = 0u;

    if (trace == NULL || stage == NULL || detail == NULL) {
        return DUCK_BOOT_INVALID_ARGUMENT;
    }
    if (!valid_text(stage, DUCK_BOOT_STAGE_CAP, 0) ||
        !valid_text(detail, DUCK_BOOT_DETAIL_CAP, 1)) {
        return DUCK_BOOT_INVALID_TEXT;
    }
    if (state < DUCK_BOOT_STARTED || state > DUCK_BOOT_FAILED ||
        level < DUCK_BOOT_INFO || level > DUCK_BOOT_FATAL) {
        return DUCK_BOOT_INVALID_ARGUMENT;
    }
    if (trace->next_sequence == 0u ||
        trace->next_sequence == UINT64_MAX) {
        return DUCK_BOOT_SEQUENCE_EXHAUSTED;
    }
    if (trace->count != 0u) {
        const size_t newest = (trace->head + DUCK_BOOT_TRACE_CAPACITY - 1u) %
                              DUCK_BOOT_TRACE_CAPACITY;
        last_timestamp = trace->events[newest].timestamp;
        if (timestamp < last_timestamp) return DUCK_BOOT_BAD_TRANSITION;
    }

    previous = duck_boot_trace_find(trace, stage);
    if (previous == NULL) {
        if (state != DUCK_BOOT_STARTED && state != DUCK_BOOT_SKIPPED) {
            return DUCK_BOOT_BAD_TRANSITION;
        }
    } else {
        if (!transition_allowed(previous->state, state) ||
            timestamp < previous->timestamp) {
            return DUCK_BOOT_BAD_TRANSITION;
        }
    }

    memset(&event, 0, sizeof(event));
    event.sequence = trace->next_sequence++;
    event.timestamp = timestamp;
    copy_text(event.stage, sizeof(event.stage), stage);
    copy_text(event.detail, sizeof(event.detail), detail);
    event.level = level;
    event.state = state;

    trace->events[trace->head] = event;
    trace->head = (trace->head + 1u) % DUCK_BOOT_TRACE_CAPACITY;
    if (trace->count < DUCK_BOOT_TRACE_CAPACITY) {
        ++trace->count;
    } else {
        ++trace->dropped_events;
    }
    if (level == DUCK_BOOT_FATAL || state == DUCK_BOOT_FAILED) {
        trace->fatal_seen = 1u;
    }
    return DUCK_BOOT_OK;
}

size_t duck_boot_trace_copy(
    const duck_boot_trace *trace,
    duck_boot_event *output,
    size_t capacity
)
{
    size_t amount;
    size_t start;
    size_t index;
    if (trace == NULL || output == NULL || capacity == 0u) return 0u;
    amount = trace->count < capacity ? trace->count : capacity;
    start = oldest_index(trace);
    if (trace->count > amount) {
        start = (start + trace->count - amount) % DUCK_BOOT_TRACE_CAPACITY;
    }
    for (index = 0u; index < amount; ++index) {
        output[index] = trace->events[(start + index) % DUCK_BOOT_TRACE_CAPACITY];
    }
    return amount;
}

size_t duck_boot_trace_failed_count(const duck_boot_trace *trace)
{
    size_t result = 0u;
    size_t index;
    if (trace == NULL) return 0u;
    for (index = 0u; index < trace->count; ++index) {
        const size_t slot = (oldest_index(trace) + index) %
                            DUCK_BOOT_TRACE_CAPACITY;
        const duck_boot_event *event = &trace->events[slot];
        if (event->state == DUCK_BOOT_FAILED || event->level == DUCK_BOOT_FATAL) {
            ++result;
        }
    }
    return result;
}

const char *duck_boot_code_name(duck_boot_code code)
{
    switch (code) {
    case DUCK_BOOT_OK: return "ok";
    case DUCK_BOOT_INVALID_ARGUMENT: return "invalid_argument";
    case DUCK_BOOT_INVALID_TEXT: return "invalid_text";
    case DUCK_BOOT_CAPACITY: return "capacity";
    case DUCK_BOOT_DUPLICATE_STAGE: return "duplicate_stage";
    case DUCK_BOOT_UNKNOWN_STAGE: return "unknown_stage";
    case DUCK_BOOT_BAD_TRANSITION: return "bad_transition";
    case DUCK_BOOT_SEQUENCE_EXHAUSTED: return "sequence_exhausted";
    }
    return "unknown";
}
