#include "duck_scheduler.h"

#include <limits.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif


static void lock_scheduler(duck_scheduler *scheduler)
{
#if defined(_MSC_VER)
    while (_InterlockedExchange((volatile long *)&scheduler->lock_word, 1L) != 0L) {
#else
    while (__atomic_exchange_n(&scheduler->lock_word, 1u, __ATOMIC_ACQUIRE) != 0u) {
#endif
#if defined(_MSC_VER)
        _mm_pause();
#else
        __asm__ volatile ("pause");
#endif
    }
}

static void unlock_scheduler(duck_scheduler *scheduler)
{
#if defined(_MSC_VER)
    (void)_InterlockedExchange((volatile long *)&scheduler->lock_word, 0L);
#else
    __atomic_store_n(&scheduler->lock_word, 0u, __ATOMIC_RELEASE);
#endif
}

static duck_sched_task *find_task(duck_scheduler *scheduler, uint64_t id)
{
    uint32_t index;
    for (index = 0u; index < scheduler->task_count; ++index) {
        if (scheduler->tasks[index].id == id &&
            scheduler->tasks[index].state != DUCK_SCHED_UNUSED) return &scheduler->tasks[index];
    }
    return NULL;
}

static duck_sched_task *find_current(duck_scheduler *scheduler, uint32_t cpu_id)
{
    if (cpu_id >= scheduler->cpu_count || scheduler->current_task[cpu_id] == 0u) return NULL;
    return find_task(scheduler, scheduler->current_task[cpu_id]);
}

static duck_sched_task *pick_ready(duck_scheduler *scheduler, uint32_t cpu_id)
{
    uint64_t cpu_bit = UINT64_C(1) << cpu_id;
    duck_sched_task *best = NULL;
    uint32_t step;
    for (step = 0u; step < scheduler->task_count; ++step) {
        const uint32_t index = (scheduler->cursor[cpu_id] + step) % scheduler->task_count;
        duck_sched_task *candidate = &scheduler->tasks[index];
        if (candidate->state != DUCK_SCHED_READY ||
            (candidate->affinity_mask & cpu_bit) == 0u) continue;
        if (best == NULL || candidate->priority > best->priority) best = candidate;
    }
    if (best != NULL) {
        const uint32_t index = (uint32_t)(best - scheduler->tasks);
        scheduler->cursor[cpu_id] = (index + 1u) % scheduler->task_count;
    }
    return best;
}

static uint64_t reschedule_locked(duck_scheduler *scheduler, uint32_t cpu_id)
{
    duck_sched_task *next = pick_ready(scheduler, cpu_id);
    if (next == NULL) {
        scheduler->current_task[cpu_id] = 0u;
        return 0u;
    }
    next->state = (uint8_t)DUCK_SCHED_RUNNING;
    if (next->quantum_left == 0u)
        next->quantum_left = (uint32_t)scheduler->quantum_ticks;
    scheduler->current_task[cpu_id] = next->id;
    return next->id;
}

void duck_sched_init(duck_scheduler *scheduler, uint32_t cpu_count, uint32_t quantum_ticks)
{
    uint8_t *bytes;
    size_t index;
    if (scheduler == NULL) return;
    bytes = (uint8_t *)scheduler;
    for (index = 0u; index < sizeof(*scheduler); ++index) bytes[index] = 0u;
    scheduler->cpu_count = cpu_count > DUCK_SCHED_MAX_CPUS ? DUCK_SCHED_MAX_CPUS : cpu_count;
    scheduler->quantum_ticks = quantum_ticks == 0u ? DUCK_SCHED_DEFAULT_QUANTUM :
        (quantum_ticks > UINT32_MAX ? UINT32_MAX : quantum_ticks);
}

uint64_t duck_sched_context_init(
    void *stack_memory, size_t stack_bytes,
    duck_sched_entry_fn entry, duck_sched_entry_fn exit_trampoline
)
{
    uintptr_t top;
    uintptr_t frame_address;
    uint64_t *frame;
    if (stack_memory == NULL || entry == NULL || exit_trampoline == NULL ||
        stack_bytes < 8u * sizeof(uint64_t)) return 0u;
    if ((uintptr_t)stack_memory > UINTPTR_MAX - stack_bytes) return 0u;
    top = ((uintptr_t)stack_memory + stack_bytes) & ~(uintptr_t)15u;
    if (top < (uintptr_t)stack_memory + 8u * sizeof(uint64_t)) return 0u;
    frame_address = top - 8u * sizeof(uint64_t);
    frame = (uint64_t *)frame_address;
    frame[0] = 0u;
    frame[1] = 0u;
    frame[2] = 0u;
    frame[3] = 0u;
    frame[4] = 0u;
    frame[5] = 0u;
    frame[6] = (uint64_t)(uintptr_t)entry;
    frame[7] = (uint64_t)(uintptr_t)exit_trampoline;
    return (uint64_t)frame_address;
}

duck_sched_status duck_sched_add(
    duck_scheduler *scheduler, uint64_t id, uint8_t priority,
    uint64_t affinity_mask, uint64_t context_stack
)
{
    duck_sched_task *task;
    if (scheduler == NULL || id == 0u || affinity_mask == 0u ||
        scheduler->cpu_count == 0u || (scheduler->cpu_count < 64u &&
        (affinity_mask >> scheduler->cpu_count) != 0u)) return DUCK_SCHED_INVALID_ARGUMENT;
    lock_scheduler(scheduler);
    if (find_task(scheduler, id) != NULL) {
        unlock_scheduler(scheduler);
        return DUCK_SCHED_DUPLICATE_ID;
    }
    if (scheduler->task_count >= DUCK_SCHED_MAX_TASKS) {
        unlock_scheduler(scheduler);
        return DUCK_SCHED_CAPACITY;
    }
    task = &scheduler->tasks[scheduler->task_count++];
    task->id = id;
    task->priority = priority;
    task->affinity_mask = affinity_mask;
    task->context_stack = context_stack;
    task->quantum_left = (uint32_t)scheduler->quantum_ticks;
    task->state = (uint8_t)DUCK_SCHED_READY;
    {
        uint32_t cpu;
        for (cpu = 0u; cpu < scheduler->cpu_count; ++cpu) {
            duck_sched_task *running = find_current(scheduler, cpu);
            if (running != NULL && (affinity_mask & (UINT64_C(1) << cpu)) != 0u &&
                priority > running->priority)
                scheduler->reschedule_pending_mask |= UINT64_C(1) << cpu;
        }
    }
    unlock_scheduler(scheduler);
    return DUCK_SCHED_OK;
}

duck_sched_status duck_sched_wake(duck_scheduler *scheduler, uint64_t id)
{
    duck_sched_task *task;
    if (scheduler == NULL || id == 0u) return DUCK_SCHED_INVALID_ARGUMENT;
    lock_scheduler(scheduler);
    task = find_task(scheduler, id);
    if (task == NULL) {
        unlock_scheduler(scheduler);
        return DUCK_SCHED_NOT_FOUND;
    }
    if (task->state != DUCK_SCHED_BLOCKED) {
        unlock_scheduler(scheduler);
        return DUCK_SCHED_INVALID_STATE;
    }
    task->state = DUCK_SCHED_READY;
    task->quantum_left = (uint32_t)scheduler->quantum_ticks;
    {
        uint32_t cpu;
        for (cpu = 0u; cpu < scheduler->cpu_count; ++cpu) {
            duck_sched_task *running = find_current(scheduler, cpu);
            if (running != NULL && (task->affinity_mask & (UINT64_C(1) << cpu)) != 0u &&
                task->priority > running->priority)
                scheduler->reschedule_pending_mask |= UINT64_C(1) << cpu;
        }
    }
    unlock_scheduler(scheduler);
    return DUCK_SCHED_OK;
}

static duck_sched_status end_current(duck_scheduler *scheduler, uint32_t cpu_id,
                                     duck_sched_task_state state)
{
    duck_sched_task *task;
    if (scheduler == NULL || cpu_id >= scheduler->cpu_count) return DUCK_SCHED_INVALID_ARGUMENT;
    lock_scheduler(scheduler);
    task = find_current(scheduler, cpu_id);
    if (task == NULL) {
        unlock_scheduler(scheduler);
        return DUCK_SCHED_INVALID_STATE;
    }
    task->state = (uint8_t)state;
    if (state == DUCK_SCHED_READY)
        task->quantum_left = (uint32_t)scheduler->quantum_ticks;
    scheduler->current_task[cpu_id] = 0u;
    (void)reschedule_locked(scheduler, cpu_id);
    unlock_scheduler(scheduler);
    return DUCK_SCHED_OK;
}

duck_sched_status duck_sched_block(duck_scheduler *scheduler, uint32_t cpu_id)
{
    return end_current(scheduler, cpu_id, DUCK_SCHED_BLOCKED);
}

duck_sched_status duck_sched_exit(duck_scheduler *scheduler, uint32_t cpu_id)
{
    return end_current(scheduler, cpu_id, DUCK_SCHED_ZOMBIE);
}

duck_sched_status duck_sched_yield(duck_scheduler *scheduler, uint32_t cpu_id)
{
    return end_current(scheduler, cpu_id, DUCK_SCHED_READY);
}

duck_sched_status duck_sched_tick(
    duck_scheduler *scheduler, uint32_t cpu_id, uint32_t elapsed_ticks,
    uint64_t *previous_task, uint64_t *next_task
)
{
    duck_sched_task *current;
    uint64_t old_id;
    if (previous_task != NULL) *previous_task = 0u;
    if (next_task != NULL) *next_task = 0u;
    if (scheduler == NULL || cpu_id >= scheduler->cpu_count || elapsed_ticks == 0u ||
        previous_task == NULL || next_task == NULL) return DUCK_SCHED_INVALID_ARGUMENT;
    lock_scheduler(scheduler);
    old_id = scheduler->current_task[cpu_id];
    current = find_current(scheduler, cpu_id);
    if (current == NULL) scheduler->current_task[cpu_id] = 0u;
    scheduler->tick_count = UINT64_MAX - scheduler->tick_count < elapsed_ticks
        ? UINT64_MAX : scheduler->tick_count + elapsed_ticks;
    if (current != NULL) {
        current->runtime_ticks = UINT64_MAX - current->runtime_ticks < elapsed_ticks
            ? UINT64_MAX : current->runtime_ticks + elapsed_ticks;
        if (elapsed_ticks >= current->quantum_left) {
            current->state = (uint8_t)DUCK_SCHED_READY;
            current->quantum_left = (uint32_t)scheduler->quantum_ticks;
            scheduler->current_task[cpu_id] = 0u;
        } else {
            current->quantum_left -= elapsed_ticks;
            if ((scheduler->reschedule_pending_mask & (UINT64_C(1) << cpu_id)) != 0u) {
                current->state = DUCK_SCHED_READY;
                scheduler->current_task[cpu_id] = 0u;
            }
        }
    }
    scheduler->reschedule_pending_mask &= ~(UINT64_C(1) << cpu_id);
    if (scheduler->current_task[cpu_id] == 0u)
        (void)reschedule_locked(scheduler, cpu_id);
    *previous_task = old_id;
    *next_task = scheduler->current_task[cpu_id];
    unlock_scheduler(scheduler);
    return DUCK_SCHED_OK;
}

uint64_t duck_sched_current(duck_scheduler *scheduler, uint32_t cpu_id)
{
    uint64_t current;
    if (scheduler == NULL || cpu_id >= scheduler->cpu_count) return 0u;
    lock_scheduler(scheduler);
    current = scheduler->current_task[cpu_id];
    unlock_scheduler(scheduler);
    return current;
}

int duck_sched_invariants_valid(duck_scheduler *scheduler)
{
    uint32_t cpu, index;
    int valid = 1;
    if (scheduler == NULL) return 0;
    lock_scheduler(scheduler);
    if (scheduler->cpu_count > DUCK_SCHED_MAX_CPUS ||
        scheduler->task_count > DUCK_SCHED_MAX_TASKS || scheduler->quantum_ticks == 0u)
        valid = 0;
    for (cpu = 0u; valid != 0 && cpu < scheduler->cpu_count; ++cpu) {
        const uint64_t id = scheduler->current_task[cpu];
        if (id != 0u) {
            uint32_t running_count = 0u;
            for (index = 0u; index < scheduler->task_count; ++index) {
                const duck_sched_task *task = &scheduler->tasks[index];
                if (task->state == DUCK_SCHED_RUNNING && task->id == id) ++running_count;
            }
            if (running_count != 1u) valid = 0;
        }
    }
    for (index = 0u; valid != 0 && index < scheduler->task_count; ++index) {
        const duck_sched_task *task = &scheduler->tasks[index];
        uint32_t cpu_matches = 0u;
        uint32_t other;
        if (task->id == 0u || task->state < DUCK_SCHED_READY ||
            task->state > DUCK_SCHED_ZOMBIE || task->affinity_mask == 0u) {
            valid = 0;
            break;
        }
        for (other = index + 1u; other < scheduler->task_count; ++other) {
            if (scheduler->tasks[other].id == task->id) {
                valid = 0;
                break;
            }
        }
        if (valid == 0) break;
        if (task->state == DUCK_SCHED_RUNNING) {
            for (cpu = 0u; cpu < scheduler->cpu_count; ++cpu)
                if (scheduler->current_task[cpu] == task->id) ++cpu_matches;
            if (cpu_matches != 1u) valid = 0;
        }
    }
    unlock_scheduler(scheduler);
    return valid;
}
