#ifndef PYTYLIKI_BACKEND_RUNTIME_H
#define PYTYLIKI_BACKEND_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_BRT_MAX_CAPACITY 4096u
#define PL_BRT_NO_DEADLINE UINT64_C(0)

#define PL_BRT_FAILURE_CALLBACK (-1)
#define PL_BRT_FAILURE_INVALID_STEP (-2)
#define PL_BRT_FAILURE_SEQUENCE_EXHAUSTED (-3)
#define PL_BRT_FAILURE_STEP_LIMIT (-4)

typedef enum {
    PL_BRT_OK = 0,
    PL_BRT_INVALID = 1,
    PL_BRT_LIMIT = 2,
    PL_BRT_FULL = 3,
    PL_BRT_NOT_FOUND = 4,
    PL_BRT_STATE = 5,
    PL_BRT_CONFLICT = 6,
    PL_BRT_BUSY = 7,
    PL_BRT_EMPTY = 8,
    PL_BRT_PAUSED = 9,
    PL_BRT_DEADLINE = 10
} pl_brt_status;

typedef enum {
    PL_BRT_RUNTIME_RUNNING = 0,
    PL_BRT_RUNTIME_CLOSING = 1,
    PL_BRT_RUNTIME_CLOSED = 2
} pl_brt_lifecycle;

typedef enum {
    PL_BRT_PRIORITY_HIGH = 0,
    PL_BRT_PRIORITY_NORMAL = 1,
    PL_BRT_PRIORITY_LOW = 2
} pl_brt_priority;

typedef enum {
    PL_BRT_TASK_FREE = 0,
    PL_BRT_TASK_QUEUED = 1,
    PL_BRT_TASK_RUNNING = 2,
    PL_BRT_TASK_COMPLETED = 3,
    PL_BRT_TASK_FAILED = 4,
    PL_BRT_TASK_CANCELLED = 5,
    PL_BRT_TASK_EXPIRED = 6
} pl_brt_task_state;

typedef enum {
    PL_BRT_STEP_COMPLETE = 0,
    PL_BRT_STEP_YIELD = 1,
    PL_BRT_STEP_FAIL = 2,
    PL_BRT_STEP_CANCELLED = 3
} pl_brt_step_result;

typedef enum {
    PL_BRT_SHUTDOWN_DRAIN = 0,
    PL_BRT_SHUTDOWN_CANCEL = 1
} pl_brt_shutdown_mode;

/* One callback is one cooperative quantum; the runtime never preempts it. */
typedef pl_brt_step_result (*pl_brt_step_fn)(
    uint64_t task_id, void *context, uint64_t now_tick,
    uint64_t deadline_tick, int32_t *failure_code);

typedef struct {
    uint64_t id;
    pl_brt_priority priority;
    uint64_t deadline_tick;
    pl_brt_step_fn step;
    void *context;
} pl_brt_task_spec;

/* Caller-provided fixed-capacity slot storage; fields are runtime-owned. */
typedef struct {
    uint64_t id;
    uint64_t sequence;
    uint64_t submitted_tick;
    uint64_t completed_tick;
    uint64_t deadline_tick;
    uint32_t step_count;
    int32_t failure_code;
    pl_brt_priority priority;
    pl_brt_task_state state;
    pl_brt_step_fn step;
    void *context;
} pl_brt_task_slot;

typedef struct {
    uint64_t id;
    uint64_t submitted_tick;
    uint64_t completed_tick;
    uint64_t deadline_tick;
    uint32_t step_count;
    int32_t failure_code;
    pl_brt_priority priority;
    pl_brt_task_state state;
} pl_brt_task_info;

typedef struct {
    uint64_t accepted;
    uint64_t rejected_full;
    uint64_t completed;
    uint64_t failed;
    uint64_t cancelled;
    uint64_t expired;
    uint64_t yielded;
    size_t queued;
    size_t retained;
    size_t capacity;
    size_t retained_high_water;
    pl_brt_lifecycle lifecycle;
    int paused;
} pl_brt_stats;

/* Caller-owned and single-thread-confined. Do not edit fields after init. */
typedef struct {
    pl_brt_task_slot *slots;
    size_t capacity;
    size_t retained;
    size_t retained_high_water;
    uint64_t next_sequence;
    uint64_t accepted;
    uint64_t rejected_full;
    uint64_t completed;
    uint64_t failed;
    uint64_t cancelled;
    uint64_t expired;
    uint64_t yielded;
    uint32_t priority_cursor;
    pl_brt_lifecycle lifecycle;
    pl_brt_shutdown_mode shutdown_mode;
    int paused;
    int callback_active;
} pl_backend_runtime;

/* storage remains caller-owned and valid until destroy; capacity is 1..4096. */
pl_brt_status pl_brt_init(pl_backend_runtime *runtime,
                          pl_brt_task_slot *storage, size_t capacity);
pl_brt_status pl_brt_destroy(pl_backend_runtime *runtime);
pl_brt_status pl_brt_submit(pl_backend_runtime *runtime,
                            const pl_brt_task_spec *spec, uint64_t now_tick);
pl_brt_status pl_brt_run_one(pl_backend_runtime *runtime,
                             uint64_t now_tick, uint64_t *task_id);
pl_brt_status pl_brt_drain(pl_backend_runtime *runtime, uint64_t now_tick,
                           size_t max_items, size_t *items_processed);
pl_brt_status pl_brt_cancel(pl_backend_runtime *runtime,
                            uint64_t task_id, uint64_t now_tick);
pl_brt_status pl_brt_forget(pl_backend_runtime *runtime, uint64_t task_id);
pl_brt_status pl_brt_pause(pl_backend_runtime *runtime);
pl_brt_status pl_brt_resume(pl_backend_runtime *runtime);
pl_brt_status pl_brt_shutdown(pl_backend_runtime *runtime,
                               pl_brt_shutdown_mode mode, uint64_t now_tick);
pl_brt_status pl_brt_get(const pl_backend_runtime *runtime,
                         uint64_t task_id, pl_brt_task_info *info);
pl_brt_status pl_brt_get_stats(const pl_backend_runtime *runtime,
                               pl_brt_stats *stats);
size_t pl_brt_queue_depth(const pl_backend_runtime *runtime);
int pl_brt_can_accept(const pl_backend_runtime *runtime);
const char *pl_brt_status_name(pl_brt_status status);
const char *pl_brt_lifecycle_name(pl_brt_lifecycle lifecycle);
const char *pl_brt_task_state_name(pl_brt_task_state state);
const char *pl_brt_priority_name(pl_brt_priority priority);

#ifdef __cplusplus
}
#endif
#endif
