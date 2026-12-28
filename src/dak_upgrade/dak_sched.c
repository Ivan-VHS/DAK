#include "dak_sched.h"

#include <string.h>

static int task_name_valid(const char name[DAK_SCHED_NAME_CAPACITY])
{
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    for (size_t index = 0u; index < DAK_SCHED_NAME_CAPACITY; ++index) {
        const unsigned char value = (unsigned char)name[index];
        if (value == 0u) {
            return 1;
        }
        if (value < 0x21u || value > 0x7eu) {
            return 0;
        }
    }
    return 0;
}

void dak_sched_init(DakScheduler *scheduler)
{
    if (scheduler != NULL) {
        (void)memset(scheduler, 0, sizeof(*scheduler));
    }
}

DakSchedStatus dak_sched_add(DakScheduler *scheduler, DakTask task)
{
    if (scheduler == NULL || !task_name_valid(task.name) || task.fn == NULL ||
        task.period_ticks == 0u || task.budget_us == 0u ||
        task.critical > 1u || task.enabled > 1u ||
        task.reserved[0] != 0u || task.reserved[1] != 0u ||
        scheduler->task_count > DAK_SCHED_MAX_TASKS) {
        return DAK_SCHED_INVALID_ARGUMENT;
    }
    if (scheduler->task_count == DAK_SCHED_MAX_TASKS) {
        return DAK_SCHED_FULL;
    }
    for (size_t index = 0u; index < scheduler->task_count; ++index) {
        if (strcmp(scheduler->tasks[index].name, task.name) == 0) {
            return DAK_SCHED_DUPLICATE;
        }
    }

    task.last_run_tick = scheduler->tick;
    task.run_count = 0u;
    task.last_result = 0;
    scheduler->tasks[scheduler->task_count] = task;
    ++scheduler->task_count;
    return DAK_SCHED_OK;
}

DakSchedStatus dak_sched_step(DakScheduler *scheduler, uint64_t delta_ticks)
{
    if (scheduler == NULL || delta_ticks == 0u ||
        scheduler->task_count > DAK_SCHED_MAX_TASKS) {
        return DAK_SCHED_INVALID_ARGUMENT;
    }
    if (UINT64_MAX - scheduler->tick < delta_ticks) {
        return DAK_SCHED_TICK_OVERFLOW;
    }

    scheduler->tick += delta_ticks;
    for (size_t index = 0u; index < scheduler->task_count; ++index) {
        DakTask *task = &scheduler->tasks[index];
        uint64_t elapsed;
        uint64_t skipped;

        if (task->enabled == 0u) {
            continue;
        }
        elapsed = scheduler->tick - task->last_run_tick;
        if (elapsed < task->period_ticks) {
            continue;
        }

        skipped = (elapsed / task->period_ticks) - 1u;
        if (UINT64_MAX - scheduler->coalesced_ticks < skipped) {
            scheduler->coalesced_ticks = UINT64_MAX;
        } else {
            scheduler->coalesced_ticks += skipped;
        }
        task->last_run_tick = scheduler->tick;
        task->last_result = task->fn(task->user_data, scheduler->tick);
        if (task->run_count != UINT64_MAX) {
            ++task->run_count;
        }
        if (task->last_result != 0) {
            if (scheduler->failed_tasks != UINT64_MAX) {
                ++scheduler->failed_tasks;
            }
            if (task->critical != 0u) {
                return DAK_SCHED_TASK_FAILED;
            }
        }
    }
    return DAK_SCHED_OK;
}
