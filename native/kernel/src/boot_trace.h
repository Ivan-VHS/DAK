#ifndef DUCKOS_BOOT_TRACE_H
#define DUCKOS_BOOT_TRACE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_BOOT_TRACE_CAPACITY 128u
#define DUCK_BOOT_STAGE_CAP 48u
#define DUCK_BOOT_DETAIL_CAP 112u

typedef enum duck_boot_level {
    DUCK_BOOT_INFO = 0,
    DUCK_BOOT_WARNING,
    DUCK_BOOT_ERROR,
    DUCK_BOOT_FATAL
} duck_boot_level;

typedef enum duck_boot_state {
    DUCK_BOOT_PENDING = 0,
    DUCK_BOOT_STARTED,
    DUCK_BOOT_COMPLETED,
    DUCK_BOOT_SKIPPED,
    DUCK_BOOT_FAILED
} duck_boot_state;

typedef enum duck_boot_code {
    DUCK_BOOT_OK = 0,
    DUCK_BOOT_INVALID_ARGUMENT,
    DUCK_BOOT_INVALID_TEXT,
    DUCK_BOOT_CAPACITY,
    DUCK_BOOT_DUPLICATE_STAGE,
    DUCK_BOOT_UNKNOWN_STAGE,
    DUCK_BOOT_BAD_TRANSITION,
    DUCK_BOOT_SEQUENCE_EXHAUSTED
} duck_boot_code;

typedef struct duck_boot_event {
    uint64_t sequence;
    uint64_t timestamp;
    char stage[DUCK_BOOT_STAGE_CAP];
    char detail[DUCK_BOOT_DETAIL_CAP];
    duck_boot_level level;
    duck_boot_state state;
} duck_boot_event;

typedef struct duck_boot_trace {
    duck_boot_event events[DUCK_BOOT_TRACE_CAPACITY];
    size_t count;
    size_t head;
    uint64_t next_sequence;
    uint64_t dropped_events;
    uint8_t fatal_seen;
} duck_boot_trace;

void duck_boot_trace_init(duck_boot_trace *trace);
duck_boot_code duck_boot_trace_record(
    duck_boot_trace *trace,
    const char *stage,
    duck_boot_state state,
    duck_boot_level level,
    uint64_t timestamp,
    const char *detail
);
const duck_boot_event *duck_boot_trace_find(
    const duck_boot_trace *trace,
    const char *stage
);
size_t duck_boot_trace_copy(
    const duck_boot_trace *trace,
    duck_boot_event *output,
    size_t capacity
);
size_t duck_boot_trace_failed_count(const duck_boot_trace *trace);
const char *duck_boot_code_name(duck_boot_code code);

#ifdef __cplusplus
}
#endif

#endif
