#ifndef DUCK_SYSTEM_MONITOR_H
#define DUCK_SYSTEM_MONITOR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_MONITOR_HISTORY_CAPACITY 64u

typedef struct duck_monitor_sample {
    uint64_t timestamp_ms;
    uint64_t cpu_total_ticks;
    uint64_t cpu_busy_ticks;
    uint64_t memory_total_bytes;
    uint64_t memory_used_bytes;
    uint32_t process_count;
    uint32_t runnable_process_count;
} duck_monitor_sample;

typedef struct duck_system_monitor {
    duck_monitor_sample history[DUCK_MONITOR_HISTORY_CAPACITY];
    uint64_t sample_count;
    uint32_t next_slot;
    uint32_t initialized;
} duck_system_monitor;

typedef enum duck_monitor_status {
    DUCK_MONITOR_OK = 0,
    DUCK_MONITOR_INVALID_ARGUMENT = -1,
    DUCK_MONITOR_NOT_INITIALIZED = -2,
    DUCK_MONITOR_INVALID_SAMPLE = -3,
    DUCK_MONITOR_TIME_NOT_MONOTONIC = -4,
    DUCK_MONITOR_HISTORY_EMPTY = -5,
    DUCK_MONITOR_INSUFFICIENT_DELTA = -6,
    DUCK_MONITOR_COUNTER_ROLLBACK = -7
} duck_monitor_status;

duck_monitor_status duck_system_monitor_init(duck_system_monitor *monitor);
duck_monitor_status duck_system_monitor_record(
    duck_system_monitor *monitor,
    const duck_monitor_sample *sample
);
duck_monitor_status duck_system_monitor_recent(
    const duck_system_monitor *monitor,
    size_t newest_offset,
    duck_monitor_sample *out_sample
);

/* Result is 0..1000 (permille); source counters must be monotonically increasing. */
duck_monitor_status duck_system_monitor_cpu_permille(
    const duck_monitor_sample *older,
    const duck_monitor_sample *newer,
    uint16_t *out_permille
);
duck_monitor_status duck_system_monitor_memory_permille(
    const duck_monitor_sample *sample,
    uint16_t *out_permille
);

const char *duck_monitor_status_name(duck_monitor_status status);

#ifdef __cplusplus
}
#endif

#endif
