#include "perf_policy.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    dakos_perf_policy policy;
    dakos_perf_policy_init(&policy, DAKOS_PERF_MODE_LOW_LATENCY);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_INTERACTIVE, 0, 0u) == 3072u);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_REALTIME, 0, 0u) == 3072u);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_COMPUTE, 0, 0u) == 1024u);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_BACKGROUND, 0, 0u) == 768u);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_BACKGROUND, 0,
                                  policy.starvation_age_ticks) == 1536u);

    dakos_perf_policy_init(&policy, DAKOS_PERF_MODE_THROUGHPUT);
    assert(dakos_perf_task_weight(&policy, DAKOS_SCHED_WORKLOAD_COMPUTE, 0, 0u) == 3072u);
    assert(dakos_perf_vruntime_delta(1024u, 1024u) == 1024u);
    assert(dakos_perf_vruntime_delta(1024u, 3072u) == 341u);

    puts("DAK processor performance policy tests passed");
    return 0;
}
