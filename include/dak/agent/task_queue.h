#ifndef DAK_AGENT_TASK_QUEUE_H
#define DAK_AGENT_TASK_QUEUE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AGENT_TASK_QUEUE_ABI_VERSION 1u
#define DAK_AGENT_TASK_QUEUE_CAPACITY 32u
#define DAK_AGENT_TASK_MAX_ATTEMPTS 8u
#define DAK_AGENT_TASK_MAX_LEASE_TICKS UINT64_C(3600000)

#define DAK_AGENT_CAP_CONTEXT_READ (UINT64_C(1) << 0)
#define DAK_AGENT_CAP_MEMORY_READ  (UINT64_C(1) << 1)
#define DAK_AGENT_CAP_MEMORY_WRITE (UINT64_C(1) << 2)
#define DAK_AGENT_CAP_LOCAL_MODEL  (UINT64_C(1) << 3)
#define DAK_AGENT_CAP_TOOL_READ    (UINT64_C(1) << 4)
#define DAK_AGENT_CAP_TOOL_WRITE   (UINT64_C(1) << 5)
#define DAK_AGENT_CAP_KNOWN_MASK   ((UINT64_C(1) << 6) - UINT64_C(1))

typedef enum {
    DAK_AGENT_OK = 0,
    DAK_AGENT_INVALID_ARGUMENT = -1,
    DAK_AGENT_INVALID_SPEC = -2,
    DAK_AGENT_QUEUE_FULL = -3,
    DAK_AGENT_IDEMPOTENCY_CONFLICT = -4,
    DAK_AGENT_UNKNOWN_DEPENDENCY = -5,
    DAK_AGENT_NO_READY_TASK = -6,
    DAK_AGENT_INVALID_LEASE = -7,
    DAK_AGENT_LEASE_EXPIRED = -8,
    DAK_AGENT_BUDGET_EXCEEDED = -9,
    DAK_AGENT_DEADLINE_EXPIRED = -10
} DakAgentStatus;

typedef enum {
    DAK_AGENT_TASK_EMPTY = 0u,
    DAK_AGENT_TASK_QUEUED = 1u,
    DAK_AGENT_TASK_RUNNING = 2u,
    DAK_AGENT_TASK_SUCCEEDED = 3u,
    DAK_AGENT_TASK_FAILED = 4u
} DakAgentTaskState;

typedef struct {
    uint64_t task_id;
    uint64_t idempotency_key;
    uint64_t dependency_task_id;
    uint64_t required_capabilities;
    uint64_t max_steps;
    uint64_t max_memory_bytes;
    uint64_t deadline_tick;
    uint32_t max_attempts;
    uint32_t reserved;
} DakAgentTaskSpec;

typedef struct {
    uint64_t task_id;
    uint64_t lease_token;
    uint64_t worker_id;
    uint64_t expires_at_tick;
    uint64_t max_steps;
    uint64_t max_memory_bytes;
    uint32_t attempt;
    uint32_t reserved;
} DakAgentLease;

typedef struct {
    DakAgentTaskSpec spec;
    DakAgentLease lease;
    uint32_t state;
    uint32_t attempts;
} DakAgentTaskSlot;

/*
 * Fixed-capacity, allocation-free scheduler for one serialized host owner.
 * It admits work; it does not spawn processes, execute models, or sandbox tools.
 */
typedef struct {
    DakAgentTaskSlot slots[DAK_AGENT_TASK_QUEUE_CAPACITY];
    uint64_t next_lease_token;
    uint32_t count;
    uint32_t initialized;
} DakAgentTaskQueue;

DakAgentStatus dak_agent_task_queue_init(DakAgentTaskQueue *queue);
DakAgentStatus dak_agent_task_submit(
    DakAgentTaskQueue *queue,
    const DakAgentTaskSpec *spec,
    uint64_t *task_id_out
);
DakAgentStatus dak_agent_task_claim(
    DakAgentTaskQueue *queue,
    uint64_t worker_id,
    uint64_t worker_capabilities,
    uint64_t now_tick,
    uint64_t lease_duration_ticks,
    DakAgentLease *lease_out
);
DakAgentStatus dak_agent_task_complete(
    DakAgentTaskQueue *queue,
    const DakAgentLease *lease,
    uint64_t steps_used,
    uint64_t peak_memory_bytes,
    uint64_t now_tick
);
DakAgentStatus dak_agent_task_fail(
    DakAgentTaskQueue *queue,
    const DakAgentLease *lease,
    uint64_t now_tick
);
DakAgentStatus dak_agent_task_query(
    const DakAgentTaskQueue *queue,
    uint64_t task_id,
    DakAgentTaskState *state_out,
    uint32_t *attempts_out
);
const char *dak_agent_status_name(DakAgentStatus status);

#ifdef __cplusplus
}
#endif
#endif
