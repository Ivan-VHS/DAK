#include "dak/agent/task_queue.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakAgentTaskSpec spec(uint64_t id, uint64_t key) {
    DakAgentTaskSpec value;
    memset(&value, 0, sizeof(value));
    value.task_id = id;
    value.idempotency_key = key;
    value.required_capabilities = DAK_AGENT_CAP_CONTEXT_READ | DAK_AGENT_CAP_LOCAL_MODEL;
    value.max_steps = 1200u;
    value.max_memory_bytes = 8u * 1024u * 1024u;
    value.max_attempts = 2u;
    value.deadline_tick = 10000u;
    return value;
}

static void test_idempotency_and_conflict(void) {
    DakAgentTaskQueue queue;
    DakAgentTaskSpec value = spec(1u, 11u);
    uint64_t existing = 0u;
    assert(dak_agent_task_queue_init(&queue) == DAK_AGENT_OK);
    assert(dak_agent_task_submit(&queue, &value, &existing) == DAK_AGENT_OK);
    assert(existing == value.task_id);
    assert(dak_agent_task_submit(&queue, &value, &existing) == DAK_AGENT_OK);
    value.max_steps += 1u;
    assert(dak_agent_task_submit(&queue, &value, &existing) == DAK_AGENT_IDEMPOTENCY_CONFLICT);
}

static void test_dependency_and_capability_gates(void) {
    DakAgentTaskQueue queue;
    DakAgentTaskSpec parent = spec(1u, 11u);
    DakAgentTaskSpec child = spec(2u, 22u);
    DakAgentLease lease;
    assert(dak_agent_task_queue_init(&queue) == DAK_AGENT_OK);
    assert(dak_agent_task_submit(&queue, &parent, NULL) == DAK_AGENT_OK);
    child.dependency_task_id = parent.task_id;
    assert(dak_agent_task_submit(&queue, &child, NULL) == DAK_AGENT_OK);
    assert(dak_agent_task_claim(&queue, 1u, DAK_AGENT_CAP_CONTEXT_READ, 10u, 100u, &lease) == DAK_AGENT_NO_READY_TASK);
    assert(dak_agent_task_claim(&queue, 1u, parent.required_capabilities, 10u, 100u, &lease) == DAK_AGENT_OK);
    assert(lease.task_id == parent.task_id);
    assert(dak_agent_task_complete(&queue, &lease, 100u, 1024u, 20u) == DAK_AGENT_OK);
    assert(dak_agent_task_claim(&queue, 2u, child.required_capabilities, 21u, 100u, &lease) == DAK_AGENT_OK);
    assert(lease.task_id == child.task_id);
}

static void test_budget_lease_and_replay(void) {
    DakAgentTaskQueue queue;
    DakAgentTaskSpec value = spec(1u, 11u);
    DakAgentLease lease;
    assert(dak_agent_task_queue_init(&queue) == DAK_AGENT_OK);
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_OK);
    assert(dak_agent_task_claim(&queue, 7u, value.required_capabilities, 10u, 100u, &lease) == DAK_AGENT_OK);
    assert(dak_agent_task_complete(&queue, &lease, 1201u, 1024u, 11u) == DAK_AGENT_BUDGET_EXCEEDED);
    assert(dak_agent_task_complete(&queue, &lease, 100u, 1024u, 12u) == DAK_AGENT_INVALID_LEASE);

    assert(dak_agent_task_queue_init(&queue) == DAK_AGENT_OK);
    value = spec(2u, 22u);
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_OK);
    assert(dak_agent_task_claim(&queue, 7u, value.required_capabilities, 10u, 100u, &lease) == DAK_AGENT_OK);
    assert(dak_agent_task_complete(&queue, &lease, 100u, 1024u, 110u) == DAK_AGENT_LEASE_EXPIRED);
    assert(dak_agent_task_claim(&queue, 7u, value.required_capabilities, 111u, 100u, &lease) == DAK_AGENT_OK);
    assert(dak_agent_task_complete(&queue, &lease, 100u, 1024u, 212u) == DAK_AGENT_LEASE_EXPIRED);
}

static void test_invalid_specs_and_bounds(void) {
    DakAgentTaskQueue queue;
    DakAgentTaskSpec value = spec(1u, 11u);
    assert(dak_agent_task_queue_init(&queue) == DAK_AGENT_OK);
    value.required_capabilities = UINT64_MAX;
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_INVALID_SPEC);
    value = spec(1u, 11u);
    value.dependency_task_id = 999u;
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_UNKNOWN_DEPENDENCY);
    value = spec(1u, 11u);
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_OK);
    value = spec(2u, 11u);
    assert(dak_agent_task_submit(&queue, &value, NULL) == DAK_AGENT_IDEMPOTENCY_CONFLICT);
}

int main(void) {
    test_idempotency_and_conflict();
    test_dependency_and_capability_gates();
    test_budget_lease_and_replay();
    test_invalid_specs_and_bounds();
    puts("DAK native agent task queue tests passed");
    return 0;
}
