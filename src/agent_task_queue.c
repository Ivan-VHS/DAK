#include "dak/agent/task_queue.h"

#include <string.h>

static DakAgentTaskSlot *find_task(DakAgentTaskQueue *queue, uint64_t task_id) {
    uint32_t index;
    for (index = 0u; index < queue->count; ++index) {
        if (queue->slots[index].spec.task_id == task_id) return &queue->slots[index];
    }
    return NULL;
}

static const DakAgentTaskSlot *find_task_const(const DakAgentTaskQueue *queue, uint64_t task_id) {
    uint32_t index;
    for (index = 0u; index < queue->count; ++index) {
        if (queue->slots[index].spec.task_id == task_id) return &queue->slots[index];
    }
    return NULL;
}

static int same_spec(const DakAgentTaskSpec *left, const DakAgentTaskSpec *right) {
    return left->task_id == right->task_id &&
           left->idempotency_key == right->idempotency_key &&
           left->dependency_task_id == right->dependency_task_id &&
           left->required_capabilities == right->required_capabilities &&
           left->max_steps == right->max_steps &&
           left->max_memory_bytes == right->max_memory_bytes &&
           left->deadline_tick == right->deadline_tick &&
           left->max_attempts == right->max_attempts &&
           left->reserved == right->reserved;
}

static int spec_valid(const DakAgentTaskSpec *spec) {
    return spec != NULL &&
           spec->task_id != 0u &&
           spec->idempotency_key != 0u &&
           spec->required_capabilities != 0u &&
           (spec->required_capabilities & ~DAK_AGENT_CAP_KNOWN_MASK) == 0u &&
           spec->max_steps != 0u &&
           spec->max_memory_bytes != 0u &&
           spec->deadline_tick != 0u &&
           spec->max_attempts != 0u &&
           spec->max_attempts <= DAK_AGENT_TASK_MAX_ATTEMPTS &&
           spec->reserved == 0u;
}

static void expire_slot(DakAgentTaskSlot *slot, uint64_t now_tick) {
    if (slot->state != DAK_AGENT_TASK_RUNNING || now_tick < slot->lease.expires_at_tick) return;
    memset(&slot->lease, 0, sizeof(slot->lease));
    if (slot->attempts >= slot->spec.max_attempts || now_tick >= slot->spec.deadline_tick) {
        slot->state = DAK_AGENT_TASK_FAILED;
    } else {
        slot->state = DAK_AGENT_TASK_QUEUED;
    }
}

DakAgentStatus dak_agent_task_queue_init(DakAgentTaskQueue *queue) {
    if (queue == NULL) return DAK_AGENT_INVALID_ARGUMENT;
    memset(queue, 0, sizeof(*queue));
    queue->initialized = 1u;
    queue->next_lease_token = 1u;
    return DAK_AGENT_OK;
}

DakAgentStatus dak_agent_task_submit(
    DakAgentTaskQueue *queue,
    const DakAgentTaskSpec *spec,
    uint64_t *task_id_out
) {
    uint32_t index;
    if (queue == NULL || queue->initialized != 1u || !spec_valid(spec)) {
        return DAK_AGENT_INVALID_SPEC;
    }
    if (spec->dependency_task_id == spec->task_id) return DAK_AGENT_INVALID_SPEC;

    for (index = 0u; index < queue->count; ++index) {
        const DakAgentTaskSpec *existing = &queue->slots[index].spec;
        if (existing->idempotency_key == spec->idempotency_key) {
            if (!same_spec(existing, spec)) return DAK_AGENT_IDEMPOTENCY_CONFLICT;
            if (task_id_out != NULL) *task_id_out = existing->task_id;
            return DAK_AGENT_OK;
        }
        if (existing->task_id == spec->task_id) return DAK_AGENT_IDEMPOTENCY_CONFLICT;
    }

    if (spec->dependency_task_id != 0u &&
        find_task_const(queue, spec->dependency_task_id) == NULL) {
        return DAK_AGENT_UNKNOWN_DEPENDENCY;
    }
    if (queue->count >= DAK_AGENT_TASK_QUEUE_CAPACITY) return DAK_AGENT_QUEUE_FULL;

    queue->slots[queue->count].spec = *spec;
    queue->slots[queue->count].state = DAK_AGENT_TASK_QUEUED;
    queue->slots[queue->count].attempts = 0u;
    memset(&queue->slots[queue->count].lease, 0, sizeof(queue->slots[queue->count].lease));
    ++queue->count;
    if (task_id_out != NULL) *task_id_out = spec->task_id;
    return DAK_AGENT_OK;
}

DakAgentStatus dak_agent_task_claim(
    DakAgentTaskQueue *queue,
    uint64_t worker_id,
    uint64_t worker_capabilities,
    uint64_t now_tick,
    uint64_t lease_duration_ticks,
    DakAgentLease *lease_out
) {
    uint32_t index;
    if (queue == NULL || queue->initialized != 1u || worker_id == 0u ||
        lease_out == NULL || lease_duration_ticks == 0u ||
        lease_duration_ticks > DAK_AGENT_TASK_MAX_LEASE_TICKS ||
        now_tick > UINT64_MAX - lease_duration_ticks ||
        (worker_capabilities & ~DAK_AGENT_CAP_KNOWN_MASK) != 0u) {
        return DAK_AGENT_INVALID_ARGUMENT;
    }

    for (index = 0u; index < queue->count; ++index) {
        DakAgentTaskSlot *slot = &queue->slots[index];
        const DakAgentTaskSlot *dependency = NULL;
        if (slot->state == DAK_AGENT_TASK_RUNNING) expire_slot(slot, now_tick);
        if (slot->state != DAK_AGENT_TASK_QUEUED) continue;
        if (now_tick >= slot->spec.deadline_tick) {
            slot->state = DAK_AGENT_TASK_FAILED;
            continue;
        }
        if ((slot->spec.required_capabilities & worker_capabilities) !=
            slot->spec.required_capabilities) continue;
        if (slot->spec.dependency_task_id != 0u) {
            dependency = find_task_const(queue, slot->spec.dependency_task_id);
            if (dependency == NULL || dependency->state == DAK_AGENT_TASK_FAILED) {
                slot->state = DAK_AGENT_TASK_FAILED;
                continue;
            }
            if (dependency->state != DAK_AGENT_TASK_SUCCEEDED) continue;
        }

        if (queue->next_lease_token == 0u || queue->next_lease_token == UINT64_MAX) {
            return DAK_AGENT_INVALID_ARGUMENT;
        }
        ++slot->attempts;
        slot->state = DAK_AGENT_TASK_RUNNING;
        slot->lease.task_id = slot->spec.task_id;
        slot->lease.lease_token = queue->next_lease_token++;
        slot->lease.worker_id = worker_id;
        slot->lease.expires_at_tick = now_tick + lease_duration_ticks;
        slot->lease.max_steps = slot->spec.max_steps;
        slot->lease.max_memory_bytes = slot->spec.max_memory_bytes;
        slot->lease.attempt = slot->attempts;
        slot->lease.reserved = 0u;
        *lease_out = slot->lease;
        return DAK_AGENT_OK;
    }
    return DAK_AGENT_NO_READY_TASK;
}

static DakAgentStatus validate_lease(
    DakAgentTaskQueue *queue,
    const DakAgentLease *lease,
    uint64_t now_tick,
    DakAgentTaskSlot **slot_out
) {
    DakAgentTaskSlot *slot;
    if (queue == NULL || queue->initialized != 1u || lease == NULL ||
        lease->task_id == 0u || lease->lease_token == 0u || lease->worker_id == 0u) {
        return DAK_AGENT_INVALID_ARGUMENT;
    }
    slot = find_task(queue, lease->task_id);
    if (slot == NULL || slot->state != DAK_AGENT_TASK_RUNNING ||
        slot->lease.lease_token != lease->lease_token ||
        slot->lease.worker_id != lease->worker_id ||
        slot->lease.expires_at_tick != lease->expires_at_tick) {
        return DAK_AGENT_INVALID_LEASE;
    }
    if (now_tick >= slot->lease.expires_at_tick || now_tick >= slot->spec.deadline_tick) {
        expire_slot(slot, now_tick);
        if (now_tick >= slot->spec.deadline_tick) {
            slot->state = DAK_AGENT_TASK_FAILED;
            memset(&slot->lease, 0, sizeof(slot->lease));
        }
        return DAK_AGENT_LEASE_EXPIRED;
    }
    *slot_out = slot;
    return DAK_AGENT_OK;
}

DakAgentStatus dak_agent_task_complete(
    DakAgentTaskQueue *queue,
    const DakAgentLease *lease,
    uint64_t steps_used,
    uint64_t peak_memory_bytes,
    uint64_t now_tick
) {
    DakAgentTaskSlot *slot = NULL;
    DakAgentStatus status = validate_lease(queue, lease, now_tick, &slot);
    if (status != DAK_AGENT_OK) return status;
    if (steps_used > slot->spec.max_steps || peak_memory_bytes > slot->spec.max_memory_bytes) {
        slot->state = DAK_AGENT_TASK_FAILED;
        memset(&slot->lease, 0, sizeof(slot->lease));
        return DAK_AGENT_BUDGET_EXCEEDED;
    }
    slot->state = DAK_AGENT_TASK_SUCCEEDED;
    memset(&slot->lease, 0, sizeof(slot->lease));
    return DAK_AGENT_OK;
}

DakAgentStatus dak_agent_task_fail(
    DakAgentTaskQueue *queue,
    const DakAgentLease *lease,
    uint64_t now_tick
) {
    DakAgentTaskSlot *slot = NULL;
    DakAgentStatus status = validate_lease(queue, lease, now_tick, &slot);
    if (status != DAK_AGENT_OK) return status;
    slot->state = DAK_AGENT_TASK_FAILED;
    memset(&slot->lease, 0, sizeof(slot->lease));
    return DAK_AGENT_OK;
}

DakAgentStatus dak_agent_task_query(
    const DakAgentTaskQueue *queue,
    uint64_t task_id,
    DakAgentTaskState *state_out,
    uint32_t *attempts_out
) {
    const DakAgentTaskSlot *slot;
    if (queue == NULL || queue->initialized != 1u || task_id == 0u ||
        state_out == NULL || attempts_out == NULL) return DAK_AGENT_INVALID_ARGUMENT;
    slot = find_task_const(queue, task_id);
    if (slot == NULL) return DAK_AGENT_INVALID_ARGUMENT;
    *state_out = (DakAgentTaskState)slot->state;
    *attempts_out = slot->attempts;
    return DAK_AGENT_OK;
}

const char *dak_agent_status_name(DakAgentStatus status) {
    switch (status) {
    case DAK_AGENT_OK: return "ok";
    case DAK_AGENT_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_AGENT_INVALID_SPEC: return "invalid-spec";
    case DAK_AGENT_QUEUE_FULL: return "queue-full";
    case DAK_AGENT_IDEMPOTENCY_CONFLICT: return "idempotency-conflict";
    case DAK_AGENT_UNKNOWN_DEPENDENCY: return "unknown-dependency";
    case DAK_AGENT_NO_READY_TASK: return "no-ready-task";
    case DAK_AGENT_INVALID_LEASE: return "invalid-lease";
    case DAK_AGENT_LEASE_EXPIRED: return "lease-expired";
    case DAK_AGENT_BUDGET_EXCEEDED: return "budget-exceeded";
    case DAK_AGENT_DEADLINE_EXPIRED: return "deadline-expired";
    default: return "unknown-status";
    }
}
