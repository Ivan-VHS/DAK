#ifndef DUCK_SCHEDULER_H
#define DUCK_SCHEDULER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SCHED_MAX_TASKS 128u
#define DUCK_SCHED_MAX_CPUS 64u
#define DUCK_SCHED_DEFAULT_QUANTUM 5u

typedef enum duck_sched_task_state {
    DUCK_SCHED_UNUSED = 0,
    DUCK_SCHED_READY = 1,
    DUCK_SCHED_RUNNING = 2,
    DUCK_SCHED_BLOCKED = 3,
    DUCK_SCHED_ZOMBIE = 4
} duck_sched_task_state;

typedef struct duck_sched_task {
    uint64_t id;
    uint64_t affinity_mask;
    uint64_t context_stack;
    uint64_t runtime_ticks;
    uint32_t quantum_left;
    uint8_t priority;
    uint8_t state;
    uint16_t reserved;
} duck_sched_task;

typedef struct duck_scheduler {
    uint32_t lock_word;
    uint64_t tick_count;
    uint64_t quantum_ticks;
    uint64_t reschedule_pending_mask;
    uint32_t task_count;
    uint32_t cpu_count;
    uint64_t current_task[DUCK_SCHED_MAX_CPUS];
    uint32_t cursor[DUCK_SCHED_MAX_CPUS];
    duck_sched_task tasks[DUCK_SCHED_MAX_TASKS];
} duck_scheduler;

typedef enum duck_sched_status {
    DUCK_SCHED_OK = 0,
    DUCK_SCHED_INVALID_ARGUMENT = 1,
    DUCK_SCHED_CAPACITY = 2,
    DUCK_SCHED_DUPLICATE_ID = 3,
    DUCK_SCHED_NOT_FOUND = 4,
    DUCK_SCHED_INVALID_STATE = 5
} duck_sched_status;

typedef void (*duck_sched_entry_fn)(void *argument);
/* Kernel callers must mask local interrupts before entering any locking API. */
void duck_sched_init(duck_scheduler *scheduler, uint32_t cpu_count, uint32_t quantum_ticks);
uint64_t duck_sched_context_init(
    void *stack_memory, size_t stack_bytes,
    duck_sched_entry_fn entry, duck_sched_entry_fn exit_trampoline
);
duck_sched_status duck_sched_add(
    duck_scheduler *scheduler, uint64_t id, uint8_t priority,
    uint64_t affinity_mask, uint64_t context_stack
);
duck_sched_status duck_sched_wake(duck_scheduler *scheduler, uint64_t id);
duck_sched_status duck_sched_block(duck_scheduler *scheduler, uint32_t cpu_id);
duck_sched_status duck_sched_exit(duck_scheduler *scheduler, uint32_t cpu_id);
duck_sched_status duck_sched_yield(duck_scheduler *scheduler, uint32_t cpu_id);
duck_sched_status duck_sched_tick(
    duck_scheduler *scheduler, uint32_t cpu_id, uint32_t elapsed_ticks,
    uint64_t *previous_task, uint64_t *next_task
);
uint64_t duck_sched_current(duck_scheduler *scheduler, uint32_t cpu_id);
int duck_sched_invariants_valid(duck_scheduler *scheduler);

/* SysV x86_64 callee-saved-register context switch. Called with interrupts masked. */
void duck_x86_64_context_switch(uint64_t *old_stack_pointer, uint64_t new_stack_pointer, uint64_t initial_argument);

#ifdef __cplusplus
}
#endif

#endif
