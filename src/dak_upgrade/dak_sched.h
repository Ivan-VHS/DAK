#ifndef DAK_SCHED_H
#define DAK_SCHED_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SCHED_MAX_TASKS 8u
#define DAK_SCHED_NAME_CAPACITY 32u

typedef enum DakSchedStatus {
    DAK_SCHED_OK = 0,
    DAK_SCHED_INVALID_ARGUMENT = -1,
    DAK_SCHED_FULL = -2,
    DAK_SCHED_DUPLICATE = -3,
    DAK_SCHED_TASK_FAILED = -4,
    DAK_SCHED_TICK_OVERFLOW = -5
} DakSchedStatus;

typedef int (*DakTaskFn)(void *user_data, uint64_t tick);

typedef struct DakTask {
    char name[DAK_SCHED_NAME_CAPACITY];
    DakTaskFn fn;
    void *user_data;
    uint64_t period_ticks;
    uint32_t budget_us;
    uint8_t critical;
    uint8_t enabled;
    uint8_t reserved[2];
    uint64_t last_run_tick;
    uint64_t run_count;
    int last_result;
} DakTask;

typedef struct DakScheduler {
    DakTask tasks[DAK_SCHED_MAX_TASKS];
    size_t task_count;
    uint64_t tick;
    uint64_t failed_tasks;
    uint64_t coalesced_ticks;
} DakScheduler;

void dak_sched_init(DakScheduler *scheduler);
DakSchedStatus dak_sched_add(DakScheduler *scheduler, DakTask task);
/* Advances logical time and runs each due task at most once; missed periods coalesce. */
DakSchedStatus dak_sched_step(DakScheduler *scheduler, uint64_t delta_ticks);

#ifdef __cplusplus
}
#endif

#endif
