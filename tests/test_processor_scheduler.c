#include "scheduler.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_scheduler_lifecycle_and_startup(void) {
    duckos_scheduler scheduler;
    assert(duckos_scheduler_init(&scheduler, 4U, 1U, NULL) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_start(&scheduler, 1U) == DUCKOS_SCHED_INVALID_STATE);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_start(&scheduler, 1U) == DUCKOS_SCHED_OK);
    duckos_ap_startup_evidence missing = {1U, 1U, 1U, 1U, 0U, 1U};
    assert(duckos_scheduler_complete_cpu_start(&scheduler, 1U, &missing) == DUCKOS_SCHED_STARTUP_INCOMPLETE);
    duckos_ap_startup_evidence ready = {1U, 1U, 1U, 1U, 1U, 1U};
    assert(duckos_scheduler_complete_cpu_start(&scheduler, 1U, &ready) == DUCKOS_SCHED_OK);
    assert(scheduler.cpus[1].state == DUCKOS_CPU_ONLINE);
}

static duckos_sched_thread make_thread(
    uint64_t tid, int32_t priority, uint64_t deadline,
    uint64_t affinity, duckos_thread_state state
) {
    duckos_sched_thread thread;
    memset(&thread, 0, sizeof(thread));
    thread.tid = tid;
    thread.pid = 1U;
    thread.priority = priority;
    thread.deadline_ns = deadline;
    thread.affinity_mask[0] = affinity;
    thread.stack_bytes = 32768U;
    thread.quantum_ticks = 2U;
    thread.state = state;
    return thread;
}

static void test_scheduling_affinity_deadline_and_round_robin(void) {
    duckos_scheduler scheduler;
    assert(duckos_scheduler_init(&scheduler, 2U, 1U, NULL) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_start(&scheduler, 1U) == DUCKOS_SCHED_OK);
    duckos_ap_startup_evidence ready = {1U, 1U, 1U, 1U, 1U, 1U};
    assert(duckos_scheduler_complete_cpu_start(&scheduler, 1U, &ready) == DUCKOS_SCHED_OK);

    duckos_sched_thread a = make_thread(11U, 20, 0U, 3U, DUCKOS_THREAD_CREATED);
    duckos_sched_thread b = make_thread(12U, 20, 10U, 1U, DUCKOS_THREAD_CREATED);
    duckos_sched_thread c = make_thread(13U, 20, 10U, 1U, DUCKOS_THREAD_CREATED);
    duckos_sched_thread d = make_thread(14U, 30, 5U, 2U, DUCKOS_THREAD_CREATED);
    assert(duckos_scheduler_register_thread(&scheduler, &a) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &b) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &c) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &d) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 11U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 12U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 13U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 14U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);

    duckos_sched_thread selected;
    assert(duckos_scheduler_pick_next(&scheduler, 0U, 0, &selected) == DUCKOS_SCHED_OK);
    assert(selected.tid == 12U);
    int reschedule = 0;
    assert(duckos_scheduler_tick(&scheduler, 0U, &reschedule) == DUCKOS_SCHED_OK && !reschedule);
    assert(duckos_scheduler_tick(&scheduler, 0U, &reschedule) == DUCKOS_SCHED_OK && reschedule);
    assert(duckos_scheduler_pick_next(&scheduler, 0U, 1, &selected) == DUCKOS_SCHED_OK);
    assert(selected.tid == 13U);
    assert(duckos_scheduler_pick_next(&scheduler, 1U, 0, &selected) == DUCKOS_SCHED_OK);
    assert(selected.tid == 14U);
}

static void test_core_drain_and_topology_generation(void) {
    duckos_scheduler scheduler;
    assert(duckos_scheduler_init(&scheduler, 2U, 7U, NULL) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_start(&scheduler, 1U) == DUCKOS_SCHED_OK);
    duckos_ap_startup_evidence ready = {1U, 1U, 1U, 1U, 1U, 1U};
    assert(duckos_scheduler_complete_cpu_start(&scheduler, 1U, &ready) == DUCKOS_SCHED_OK);
    duckos_sched_thread pinned = make_thread(81U, 20, 0U, UINT64_C(1) << 1U, DUCKOS_THREAD_CREATED);
    assert(duckos_scheduler_register_thread(&scheduler, &pinned) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 81U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 81U, DUCKOS_THREAD_RUNNING) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 81U, DUCKOS_THREAD_BLOCKED) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_drain(&scheduler, 1U) == DUCKOS_SCHED_OK);
    assert(!duckos_scheduler_core_offline_allowed(&scheduler, 1U));
    assert(duckos_scheduler_update_cpu_critical(&scheduler, 1U, 0U, 0U, 0U, 0U) == DUCKOS_SCHED_OK);
    assert(!duckos_scheduler_core_offline_allowed(&scheduler, 1U));
    scheduler.threads[0].affinity_mask[0] |= UINT64_C(1);
    assert(duckos_scheduler_core_offline_allowed(&scheduler, 1U));
    assert(duckos_scheduler_release_cpu(&scheduler, 1U) == DUCKOS_SCHED_OK);
    assert(scheduler.generation == 8U);
    assert(scheduler.cpus[0].generation == 8U);
}

typedef struct {
    uint32_t switch_calls;
    uint32_t restore_calls;
    uintptr_t last_new_stack;
} FakeContextSwitch;

static uint64_t fake_irq_save(void *context) {
    (void)context;
    return UINT64_C(0x202);
}

static void fake_irq_restore(void *context, uint64_t state) {
    FakeContextSwitch *fake = (FakeContextSwitch *)context;
    assert(state == UINT64_C(0x202));
    ++fake->restore_calls;
}

static void fake_context_switch(
    void *context, uintptr_t *old_stack_pointer, uintptr_t new_stack_pointer
) {
    FakeContextSwitch *fake = (FakeContextSwitch *)context;
    assert(old_stack_pointer != NULL && new_stack_pointer != 0U);
    *old_stack_pointer = (uintptr_t)0x1000U +
                         (uintptr_t)(fake->switch_calls * 0x100U);
    fake->last_new_stack = new_stack_pointer;
    ++fake->switch_calls;
}

static void test_sparse_topology_and_full_affinity_capacity(void) {
    static duckos_scheduler scheduler;
    static duckos_scheduler malformed_scheduler;
    uint32_t logical_ids[DUCKOS_PROCESSOR_MAX_CPUS];
    for (uint32_t i = 0U; i < DUCKOS_PROCESSOR_MAX_CPUS; ++i) {
        logical_ids[i] = DUCKOS_PROCESSOR_MAX_LOGICAL_ID - (i * 63U);
    }

    assert(duckos_scheduler_init_topology(
        &scheduler, logical_ids, DUCKOS_PROCESSOR_MAX_CPUS, 12U, NULL
    ) == DUCKOS_SCHED_OK);
    assert(scheduler.cpu_count == 1024U);
    assert(scheduler.cpus[0].logical_id == 65535U);
    assert(scheduler.cpus[1023].logical_id == 1086U);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 65535U) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_INVALID_STATE);

    const uint32_t cpu_65 = logical_ids[65U];
    const uint32_t cpu_1023 = logical_ids[1023U];
    const duckos_ap_startup_evidence ready = {1U, 1U, 1U, 1U, 1U, 1U};
    assert(duckos_scheduler_begin_cpu_start(&scheduler, cpu_65) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_complete_cpu_start(&scheduler, cpu_65, &ready) ==
           DUCKOS_SCHED_OK);
    assert(duckos_scheduler_begin_cpu_start(&scheduler, cpu_1023) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_complete_cpu_start(&scheduler, cpu_1023, &ready) ==
           DUCKOS_SCHED_OK);

    duckos_sched_thread task_65 = make_thread(
        1065U, 30, 0U, 0U, DUCKOS_THREAD_CREATED
    );
    duckos_sched_thread task_1023 = make_thread(
        2023U, 30, 0U, 0U, DUCKOS_THREAD_CREATED
    );
    assert(duckos_scheduler_affinity_add_cpu(&scheduler, &task_65, cpu_65) ==
           DUCKOS_SCHED_OK);
    assert(duckos_scheduler_affinity_add_cpu(&scheduler, &task_1023, cpu_1023) ==
           DUCKOS_SCHED_OK);
    assert(task_65.affinity_mask[1] == (UINT64_C(1) << 1U));
    assert(task_1023.affinity_mask[15] == (UINT64_C(1) << 63U));
    assert(duckos_scheduler_affinity_add_cpu(&scheduler, &task_1023, 42U) ==
           DUCKOS_SCHED_INVALID_ARGUMENT);

    assert(duckos_scheduler_register_thread(&scheduler, &task_65) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &task_1023) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 1065U, DUCKOS_THREAD_READY) ==
           DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 2023U, DUCKOS_THREAD_READY) ==
           DUCKOS_SCHED_OK);

    duckos_sched_thread selected;
    assert(duckos_scheduler_pick_next(&scheduler, cpu_65, 0, &selected) ==
           DUCKOS_SCHED_OK);
    assert(selected.tid == 1065U && selected.cpu_id == cpu_65);
    assert(duckos_scheduler_pick_next(&scheduler, cpu_1023, 0, &selected) ==
           DUCKOS_SCHED_OK);
    assert(selected.tid == 2023U && selected.cpu_id == cpu_1023);

    uint32_t duplicate_ids[2] = {7U, 7U};
    assert(duckos_scheduler_init_topology(
        &malformed_scheduler, duplicate_ids, 2U, 1U, NULL
    ) == DUCKOS_SCHED_DUPLICATE_ID);

    uint32_t oversized_id[1] = {65536U};
    assert(duckos_scheduler_init_topology(
        &malformed_scheduler, oversized_id, 1U, 1U, NULL
    ) == DUCKOS_SCHED_INVALID_ARGUMENT);

    assert(duckos_scheduler_init(
        &malformed_scheduler, 1025U, 1U, NULL
    ) == DUCKOS_SCHED_INVALID_ARGUMENT);
    assert(duckos_scheduler_init(
        &malformed_scheduler, 65U, 1U, NULL
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&malformed_scheduler, 0U) ==
           DUCKOS_SCHED_OK);

    duckos_sched_thread invalid_affinity = make_thread(
        3001U, 20, 0U, 0U, DUCKOS_THREAD_CREATED
    );
    invalid_affinity.affinity_mask[1] = UINT64_C(1) << 1U;
    assert(duckos_scheduler_register_thread(
        &malformed_scheduler, &invalid_affinity
    ) == DUCKOS_SCHED_INVALID_ARGUMENT);
}

static void test_scheduler_context_dispatch(void) {
    FakeContextSwitch fake = {0};
    duckos_sched_platform platform = {
        .irq_context = &fake,
        .irq_save = fake_irq_save,
        .irq_restore = fake_irq_restore,
        .switch_context = &fake,
        .context_switch = fake_context_switch
    };
    duckos_scheduler scheduler;
    assert(duckos_scheduler_init(&scheduler, 1U, 1U, &platform) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_OK);

    duckos_sched_thread task = make_thread(
        91U, 40, 0U, UINT64_C(1), DUCKOS_THREAD_CREATED
    );
    task.saved_stack_pointer = (uintptr_t)0x2000U;
    assert(duckos_scheduler_register_thread(&scheduler, &task) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(&scheduler, 91U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);

    duckos_sched_thread selected;
    assert(duckos_scheduler_switch(&scheduler, 0U, &selected) == DUCKOS_SCHED_OK);
    assert(selected.tid == 91U);
    assert(fake.last_new_stack == (uintptr_t)0x2000U);
    assert(scheduler.cpus[0].idle_stack_pointer == (uintptr_t)0x1000U);
    assert(scheduler.cpus[0].current_tid == 91U);

    assert(duckos_scheduler_transition_thread(&scheduler, 91U, DUCKOS_THREAD_BLOCKED) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_switch(&scheduler, 0U, &selected) == DUCKOS_SCHED_OK);
    assert(fake.last_new_stack == (uintptr_t)0x1000U);
    assert(scheduler.cpus[0].current_tid == 0U);

    assert(duckos_scheduler_transition_thread(&scheduler, 91U, DUCKOS_THREAD_READY) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_switch(&scheduler, 0U, &selected) == DUCKOS_SCHED_OK);
    assert(fake.last_new_stack == scheduler.threads[0].saved_stack_pointer);
    assert(scheduler.cpus[0].current_tid == 91U);
    assert(fake.switch_calls == 3U);
    /* IRQ restore also runs for lock-protected scheduler state changes. */
    assert(fake.restore_calls >= fake.switch_calls);
}


static void test_weighted_workload_fairness(void) {
    duckos_scheduler scheduler;
    duckos_sched_thread interactive = make_thread(
        101U, 20, 0U, UINT64_C(1), DUCKOS_THREAD_CREATED
    );
    duckos_sched_thread compute = make_thread(
        102U, 20, 0U, UINT64_C(1), DUCKOS_THREAD_CREATED
    );
    duckos_sched_thread selected;
    uint32_t interactive_ticks = 0U;
    uint32_t compute_ticks = 0U;

    interactive.quantum_ticks = 1U;
    compute.quantum_ticks = 1U;
    assert(duckos_scheduler_init(&scheduler, 1U, 1U, NULL) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_bootstrap_cpu(&scheduler, 0U) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_set_tuning_mode(
        &scheduler, DAKOS_PERF_MODE_LOW_LATENCY
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &interactive) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_register_thread(&scheduler, &compute) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_set_thread_workload(
        &scheduler, 101U, DUCKOS_SCHED_WORKLOAD_INTERACTIVE, 0
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_set_thread_workload(
        &scheduler, 102U, DUCKOS_SCHED_WORKLOAD_COMPUTE, 0
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(
        &scheduler, 101U, DUCKOS_THREAD_READY
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_transition_thread(
        &scheduler, 102U, DUCKOS_THREAD_READY
    ) == DUCKOS_SCHED_OK);

    assert(duckos_scheduler_pick_next(&scheduler, 0U, 0, &selected) == DUCKOS_SCHED_OK);
    for (uint32_t tick = 0U; tick < 400U; ++tick) {
        int reschedule = 0;
        if (selected.tid == 101U) ++interactive_ticks;
        else if (selected.tid == 102U) ++compute_ticks;
        else assert(0 && "unexpected task dispatched");

        assert(duckos_scheduler_tick(&scheduler, 0U, &reschedule) == DUCKOS_SCHED_OK);
        assert(reschedule != 0);
        assert(duckos_scheduler_pick_next(
            &scheduler, 0U, 1, &selected
        ) == DUCKOS_SCHED_OK);
    }

    /* The 3x policy changes service share, while base priority/deadline stay hard gates. */
    assert(interactive_ticks > compute_ticks * 2U);
    assert(interactive_ticks < compute_ticks * 4U);
    assert(duckos_scheduler_set_tuning_mode(
        &scheduler, DAKOS_PERF_MODE_THROUGHPUT
    ) == DUCKOS_SCHED_OK);
    assert(duckos_scheduler_set_thread_workload(
        &scheduler, 101U, DUCKOS_SCHED_WORKLOAD_BACKGROUND, 0
    ) == DUCKOS_SCHED_INVALID_STATE);
}

int main(void) {
    test_scheduler_lifecycle_and_startup();
    test_scheduling_affinity_deadline_and_round_robin();
    test_core_drain_and_topology_generation();
    test_sparse_topology_and_full_affinity_capacity();
    test_scheduler_context_dispatch();
    test_weighted_workload_fairness();
    puts("DAK bounded SMP scheduler tests passed");
    return 0;
}
