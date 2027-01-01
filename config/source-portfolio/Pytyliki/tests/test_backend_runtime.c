#include "backend_runtime.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned yields_left;
    unsigned calls;
    int32_t failure_code;
} task_script;

typedef struct {
    pl_backend_runtime *runtime;
    pl_brt_status nested_status;
} reentry_context;

static pl_brt_step_result scripted_step(uint64_t task_id, void *context,
                                        uint64_t now_tick, uint64_t deadline_tick,
                                        int32_t *failure_code) {
    task_script *script = (task_script *)context;
    (void)task_id;
    (void)now_tick;
    (void)deadline_tick;
    ++script->calls;
    if (script->yields_left > 0u) {
        --script->yields_left;
        return PL_BRT_STEP_YIELD;
    }
    if (script->failure_code != 0) {
        *failure_code = script->failure_code;
        return PL_BRT_STEP_FAIL;
    }
    return PL_BRT_STEP_COMPLETE;
}

static pl_brt_step_result invalid_result_step(uint64_t task_id, void *context,
                                              uint64_t now_tick, uint64_t deadline_tick,
                                              int32_t *failure_code) {
    (void)task_id; (void)context; (void)now_tick; (void)deadline_tick; (void)failure_code;
    return (pl_brt_step_result)99;
}

static pl_brt_step_result reentrant_step(uint64_t task_id, void *context,
                                         uint64_t now_tick, uint64_t deadline_tick,
                                         int32_t *failure_code) {
    reentry_context *reentry = (reentry_context *)context;
    task_script nested_script = {0u, 0u, 0};
    pl_brt_task_spec nested;
    (void)task_id; (void)now_tick; (void)deadline_tick; (void)failure_code;
    memset(&nested, 0, sizeof(nested));
    nested.id = 900u;
    nested.priority = PL_BRT_PRIORITY_NORMAL;
    nested.step = scripted_step;
    nested.context = &nested_script;
    reentry->nested_status = pl_brt_submit(reentry->runtime, &nested, 0u);
    return PL_BRT_STEP_COMPLETE;
}

static pl_brt_task_spec make_spec(uint64_t id, pl_brt_priority priority,
                                  task_script *script) {
    pl_brt_task_spec spec;
    memset(&spec, 0, sizeof(spec));
    spec.id = id;
    spec.priority = priority;
    spec.deadline_tick = PL_BRT_NO_DEADLINE;
    spec.step = scripted_step;
    spec.context = script;
    return spec;
}

static void test_validation_and_bounds(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[2];
    task_script script = {0u, 0u, 0};
    pl_brt_task_spec spec = make_spec(1u, PL_BRT_PRIORITY_NORMAL, &script);
    assert(pl_brt_init(NULL, slots, 2u) == PL_BRT_INVALID);
    assert(pl_brt_init(&runtime, slots, 0u) == PL_BRT_LIMIT);
    assert(pl_brt_init(&runtime, slots, 2u) == PL_BRT_OK);
    assert(pl_brt_init(&runtime, slots, PL_BRT_MAX_CAPACITY + 1u) == PL_BRT_LIMIT);
    assert(pl_brt_submit(&runtime, NULL, 0u) == PL_BRT_INVALID);
    spec.id = 0u;
    assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_INVALID);
    spec.id = 1u;
    spec.priority = (pl_brt_priority)99;
    assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_INVALID);
    spec.priority = PL_BRT_PRIORITY_NORMAL;
    spec.deadline_tick = 5u;
    assert(pl_brt_submit(&runtime, &spec, 5u) == PL_BRT_DEADLINE);
    spec.deadline_tick = PL_BRT_NO_DEADLINE;
    assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_CONFLICT);
    assert(pl_brt_cancel(&runtime, 1u, 1u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 1u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_backpressure_and_retention(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[2];
    task_script scripts[3] = {{0u, 0u, 0}, {0u, 0u, 0}, {0u, 0u, 0}};
    pl_brt_task_spec first = make_spec(1u, PL_BRT_PRIORITY_NORMAL, &scripts[0]);
    pl_brt_task_spec second = make_spec(2u, PL_BRT_PRIORITY_NORMAL, &scripts[1]);
    pl_brt_task_spec third = make_spec(3u, PL_BRT_PRIORITY_NORMAL, &scripts[2]);
    pl_brt_stats stats;
    assert(pl_brt_init(&runtime, slots, 2u) == PL_BRT_OK);
    assert(pl_brt_can_accept(&runtime));
    assert(pl_brt_submit(&runtime, &first, 1u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &second, 1u) == PL_BRT_OK);
    assert(!pl_brt_can_accept(&runtime));
    assert(pl_brt_submit(&runtime, &third, 1u) == PL_BRT_FULL);
    assert(pl_brt_get_stats(&runtime, &stats) == PL_BRT_OK);
    assert(stats.accepted == 2u && stats.rejected_full == 1u);
    assert(stats.queued == 2u && stats.retained == 2u);
    assert(stats.retained_high_water == 2u);
    assert(pl_brt_run_one(&runtime, 2u, NULL) == PL_BRT_OK);
    assert(pl_brt_run_one(&runtime, 2u, NULL) == PL_BRT_OK);
    assert(pl_brt_queue_depth(&runtime) == 0u);
    assert(pl_brt_submit(&runtime, &third, 2u) == PL_BRT_FULL);
    assert(pl_brt_forget(&runtime, 1u) == PL_BRT_OK);
    assert(pl_brt_can_accept(&runtime));
    assert(pl_brt_submit(&runtime, &third, 2u) == PL_BRT_OK);
    assert(pl_brt_cancel(&runtime, 3u, 3u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 2u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 3u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_weighted_priority_and_fifo(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[8];
    task_script scripts[7] = {
        {0u, 0u, 0}, {0u, 0u, 0}, {0u, 0u, 0}, {0u, 0u, 0},
        {0u, 0u, 0}, {0u, 0u, 0}, {0u, 0u, 0}
    };
    const pl_brt_priority priorities[7] = {
        PL_BRT_PRIORITY_HIGH, PL_BRT_PRIORITY_HIGH,
        PL_BRT_PRIORITY_HIGH, PL_BRT_PRIORITY_HIGH,
        PL_BRT_PRIORITY_NORMAL, PL_BRT_PRIORITY_NORMAL,
        PL_BRT_PRIORITY_LOW
    };
    const uint64_t expected[7] = {1u, 2u, 3u, 4u, 5u, 6u, 7u};
    size_t i;
    assert(pl_brt_init(&runtime, slots, 8u) == PL_BRT_OK);
    for (i = 0u; i < 7u; ++i) {
        pl_brt_task_spec spec = make_spec((uint64_t)i + 1u, priorities[i], &scripts[i]);
        assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_OK);
    }
    for (i = 0u; i < 7u; ++i) {
        uint64_t task_id = 0u;
        assert(pl_brt_run_one(&runtime, 1u, &task_id) == PL_BRT_OK);
        assert(task_id == expected[i]);
    }
    for (i = 0u; i < 7u; ++i) assert(pl_brt_forget(&runtime, (uint64_t)i + 1u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_yield_requeues_at_tail(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[3];
    task_script scripts[2] = {{1u, 0u, 0}, {0u, 0u, 0}};
    pl_brt_task_spec first = make_spec(11u, PL_BRT_PRIORITY_NORMAL, &scripts[0]);
    pl_brt_task_spec second = make_spec(12u, PL_BRT_PRIORITY_NORMAL, &scripts[1]);
    uint64_t order[3] = {0u, 0u, 0u};
    pl_brt_stats stats;
    size_t i;
    assert(pl_brt_init(&runtime, slots, 3u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &first, 0u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &second, 0u) == PL_BRT_OK);
    for (i = 0u; i < 3u; ++i) assert(pl_brt_run_one(&runtime, 1u, &order[i]) == PL_BRT_OK);
    assert(order[0] == 11u && order[1] == 12u && order[2] == 11u);
    assert(scripts[0].calls == 2u && scripts[1].calls == 1u);
    assert(pl_brt_get_stats(&runtime, &stats) == PL_BRT_OK);
    assert(stats.yielded == 1u && stats.completed == 2u);
    assert(pl_brt_forget(&runtime, 11u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 12u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_deadlines_cancellation_and_failures(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[5];
    task_script scripts[4] = {
        {0u, 0u, 0}, {0u, 0u, 73}, {0u, 0u, 0}, {0u, 0u, 0}
    };
    pl_brt_task_spec expired = make_spec(21u, PL_BRT_PRIORITY_LOW, &scripts[0]);
    pl_brt_task_spec normal = make_spec(22u, PL_BRT_PRIORITY_HIGH, &scripts[1]);
    pl_brt_task_spec cancelled = make_spec(23u, PL_BRT_PRIORITY_NORMAL, &scripts[2]);
    pl_brt_task_spec invalid_step = make_spec(24u, PL_BRT_PRIORITY_NORMAL, &scripts[3]);
    pl_brt_task_info info;
    pl_brt_stats stats;
    uint64_t task_id = 0u;
    assert(pl_brt_init(&runtime, slots, 5u) == PL_BRT_OK);
    expired.deadline_tick = 10u;
    assert(pl_brt_submit(&runtime, &expired, 1u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &normal, 1u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &cancelled, 1u) == PL_BRT_OK);
    invalid_step.step = invalid_result_step;
    assert(pl_brt_submit(&runtime, &invalid_step, 1u) == PL_BRT_OK);
    assert(pl_brt_cancel(&runtime, 23u, 2u) == PL_BRT_OK);
    assert(pl_brt_run_one(&runtime, 10u, &task_id) == PL_BRT_OK);
    assert(task_id == 21u);
    assert(pl_brt_get(&runtime, 21u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_EXPIRED && info.step_count == 0u);
    assert(pl_brt_run_one(&runtime, 10u, &task_id) == PL_BRT_OK);
    assert(task_id == 22u);
    assert(pl_brt_get(&runtime, 22u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_FAILED && info.failure_code == 73);
    assert(pl_brt_run_one(&runtime, 10u, &task_id) == PL_BRT_OK);
    assert(task_id == 24u);
    assert(pl_brt_get(&runtime, 24u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_FAILED);
    assert(info.failure_code == PL_BRT_FAILURE_INVALID_STEP);
    assert(pl_brt_get_stats(&runtime, &stats) == PL_BRT_OK);
    assert(stats.expired == 1u && stats.failed == 2u && stats.cancelled == 1u);
    assert(pl_brt_forget(&runtime, 21u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 22u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 23u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 24u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_shutdown_pause_and_reentrancy(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[3];
    task_script script = {0u, 0u, 0};
    reentry_context reentry;
    pl_brt_task_spec spec;
    pl_brt_task_info info;
    assert(pl_brt_init(&runtime, slots, 3u) == PL_BRT_OK);
    reentry.runtime = &runtime;
    reentry.nested_status = PL_BRT_OK;
    memset(&spec, 0, sizeof(spec));
    spec.id = 31u;
    spec.priority = PL_BRT_PRIORITY_NORMAL;
    spec.step = reentrant_step;
    spec.context = &reentry;
    assert(pl_brt_submit(&runtime, &spec, 0u) == PL_BRT_OK);
    assert(pl_brt_pause(&runtime) == PL_BRT_OK);
    assert(pl_brt_run_one(&runtime, 1u, NULL) == PL_BRT_PAUSED);
    assert(pl_brt_resume(&runtime) == PL_BRT_OK);
    assert(pl_brt_run_one(&runtime, 1u, NULL) == PL_BRT_OK);
    assert(reentry.nested_status == PL_BRT_BUSY);
    assert(pl_brt_get(&runtime, 31u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_COMPLETED);
    assert(pl_brt_shutdown(&runtime, PL_BRT_SHUTDOWN_DRAIN, 2u) == PL_BRT_OK);
    assert(strcmp(pl_brt_lifecycle_name(PL_BRT_RUNTIME_CLOSED), "closed") == 0);
    assert(pl_brt_submit(&runtime, &(pl_brt_task_spec){32u, PL_BRT_PRIORITY_NORMAL,
        PL_BRT_NO_DEADLINE, scripted_step, &script}, 2u) == PL_BRT_STATE);
    assert(pl_brt_run_one(&runtime, 2u, NULL) == PL_BRT_EMPTY);
    assert(pl_brt_forget(&runtime, 31u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_sequence_exhaustion_fails_closed(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[2];
    task_script scripts[2] = {{0u, 0u, 0}, {0u, 0u, 0}};
    pl_brt_task_spec last = make_spec(91u, PL_BRT_PRIORITY_NORMAL, &scripts[0]);
    pl_brt_task_spec rejected = make_spec(92u, PL_BRT_PRIORITY_NORMAL, &scripts[1]);
    pl_brt_task_info info;
    pl_brt_stats stats;

    assert(pl_brt_init(&runtime, slots, 2u) == PL_BRT_OK);

    /* Test-only boundary injection avoids billions of submissions. */
    runtime.next_sequence = UINT64_MAX;
    assert(pl_brt_submit(&runtime, &last, 0u) == PL_BRT_OK);
    assert(slots[0].sequence == UINT64_MAX);
    assert(runtime.next_sequence == 0u);

    assert(pl_brt_submit(&runtime, &rejected, 0u) == PL_BRT_LIMIT);
    assert(pl_brt_get_stats(&runtime, &stats) == PL_BRT_OK);
    assert(stats.accepted == 1u && stats.retained == 1u);

    assert(pl_brt_run_one(&runtime, 1u, NULL) == PL_BRT_OK);
    assert(pl_brt_get(&runtime, 91u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_COMPLETED);
    assert(pl_brt_forget(&runtime, 91u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

static void test_cancel_shutdown_and_drain_limit(void) {
    pl_backend_runtime runtime;
    pl_brt_task_slot slots[4];
    task_script scripts[3] = {{0u, 0u, 0}, {0u, 0u, 0}, {0u, 0u, 0}};
    pl_brt_task_spec first = make_spec(41u, PL_BRT_PRIORITY_NORMAL, &scripts[0]);
    pl_brt_task_spec second = make_spec(42u, PL_BRT_PRIORITY_NORMAL, &scripts[1]);
    pl_brt_task_spec third = make_spec(43u, PL_BRT_PRIORITY_NORMAL, &scripts[2]);
    pl_brt_task_info info;
    size_t processed = 0u;
    assert(pl_brt_init(&runtime, slots, 4u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &first, 0u) == PL_BRT_OK);
    assert(pl_brt_submit(&runtime, &second, 0u) == PL_BRT_OK);
    assert(pl_brt_drain(&runtime, 1u, 1u, &processed) == PL_BRT_OK);
    assert(processed == 1u);
    assert(pl_brt_submit(&runtime, &third, 1u) == PL_BRT_OK);
    assert(pl_brt_shutdown(&runtime, PL_BRT_SHUTDOWN_CANCEL, 2u) == PL_BRT_OK);
    assert(pl_brt_get(&runtime, 42u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_CANCELLED);
    assert(pl_brt_get(&runtime, 43u, &info) == PL_BRT_OK);
    assert(info.state == PL_BRT_TASK_CANCELLED);
    assert(pl_brt_run_one(&runtime, 3u, NULL) == PL_BRT_EMPTY);
    assert(pl_brt_forget(&runtime, 41u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 42u) == PL_BRT_OK);
    assert(pl_brt_forget(&runtime, 43u) == PL_BRT_OK);
    assert(pl_brt_destroy(&runtime) == PL_BRT_OK);
}

int main(void) {
    test_validation_and_bounds();
    test_backpressure_and_retention();
    test_weighted_priority_and_fifo();
    test_yield_requeues_at_tail();
    test_deadlines_cancellation_and_failures();
    test_shutdown_pause_and_reentrancy();
    test_cancel_shutdown_and_drain_limit();
    test_sequence_exhaustion_fails_closed();
    puts("Pytyliki backend runtime tests passed.");
    return 0;
}
