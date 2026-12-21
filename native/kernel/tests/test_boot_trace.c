#ifdef NDEBUG
#undef NDEBUG
#endif

#include "boot_trace.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    duck_boot_trace trace;
    duck_boot_event events[DUCK_BOOT_TRACE_CAPACITY];
    const duck_boot_event *found;
    size_t count;
    size_t index;

    duck_boot_trace_init(&trace);
    assert(trace.next_sequence == 1u);
    assert(duck_boot_trace_record(&trace, "limine", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 10u, "checking protocol") == DUCK_BOOT_OK);
    assert(duck_boot_trace_record(&trace, "memory", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 11u, "reading memory map") == DUCK_BOOT_OK);
    assert(duck_boot_trace_record(&trace, "limine", DUCK_BOOT_COMPLETED,
        DUCK_BOOT_INFO, 12u, "protocol accepted") == DUCK_BOOT_OK);
    assert(duck_boot_trace_record(&trace, "memory", DUCK_BOOT_FAILED,
        DUCK_BOOT_ERROR, 13u, "memory map missing") == DUCK_BOOT_OK);
    assert(trace.fatal_seen == 1u);
    assert(duck_boot_trace_failed_count(&trace) == 1u);

    found = duck_boot_trace_find(&trace, "limine");
    assert(found != NULL);
    assert(found->state == DUCK_BOOT_COMPLETED);
    assert(strcmp(found->detail, "protocol accepted") == 0);

    assert(duck_boot_trace_record(&trace, "limine", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 14u, "duplicate start") == DUCK_BOOT_BAD_TRANSITION);
    assert(duck_boot_trace_record(&trace, "unknown", DUCK_BOOT_COMPLETED,
        DUCK_BOOT_INFO, 14u, "cannot skip start") == DUCK_BOOT_BAD_TRANSITION);
    assert(duck_boot_trace_record(&trace, "clock", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 9u, "clock moved backwards") == DUCK_BOOT_BAD_TRANSITION);
    assert(duck_boot_trace_record(&trace, "bad\nstage", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 14u, "bad stage") == DUCK_BOOT_INVALID_TEXT);
    assert(duck_boot_trace_record(NULL, "stage", DUCK_BOOT_STARTED,
        DUCK_BOOT_INFO, 14u, "null trace") == DUCK_BOOT_INVALID_ARGUMENT);

    for (index = 0u; index < DUCK_BOOT_TRACE_CAPACITY + 8u; ++index) {
        char stage[DUCK_BOOT_STAGE_CAP];
        (void)snprintf(stage, sizeof(stage), "stage-%03u", (unsigned)index);
        assert(duck_boot_trace_record(&trace, stage, DUCK_BOOT_SKIPPED,
            DUCK_BOOT_WARNING, 20u + index, "not required for this boot") == DUCK_BOOT_OK);
    }
    assert(trace.count == DUCK_BOOT_TRACE_CAPACITY);
    assert(trace.dropped_events == 12u);
    count = duck_boot_trace_copy(&trace, events, DUCK_BOOT_TRACE_CAPACITY);
    assert(count == DUCK_BOOT_TRACE_CAPACITY);
    assert(events[0].sequence < events[count - 1u].sequence);
    assert(duck_boot_trace_find(&trace, "stage-135") != NULL);
    assert(strcmp(duck_boot_code_name(DUCK_BOOT_BAD_TRANSITION), "bad_transition") == 0);

    puts("Duck boot trace contracts passed.");
    return 0;
}
