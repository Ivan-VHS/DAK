#ifndef DAKOS_PROCESSOR_PERF_POLICY_H
#define DAKOS_PROCESSOR_PERF_POLICY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DAKOS_PERF_MODE_BALANCED = 0,
    DAKOS_PERF_MODE_LOW_LATENCY,
    DAKOS_PERF_MODE_THROUGHPUT,
    DAKOS_PERF_MODE_BATTERY_SAVER,
    DAKOS_PERF_MODE_COUNT
} dakos_perf_mode;

/* Compute is zero so zero-initialized legacy thread descriptors stay neutral. */
typedef enum {
    DAKOS_SCHED_WORKLOAD_COMPUTE = 0,
    DAKOS_SCHED_WORKLOAD_INTERACTIVE,
    DAKOS_SCHED_WORKLOAD_REALTIME,
    DAKOS_SCHED_WORKLOAD_STORAGE,
    DAKOS_SCHED_WORKLOAD_BACKGROUND,
    DAKOS_SCHED_WORKLOAD_COUNT
} dakos_sched_workload;

#define DAKOS_PERF_POLICY_STRENGTH_X3 3u
#define DAKOS_PERF_NICE_MIN (-20)
#define DAKOS_PERF_NICE_MAX 19

typedef struct {
    dakos_perf_mode mode;
    uint32_t policy_strength;
    uint64_t starvation_age_ticks;
    uint32_t interactive_boost_q8;
    uint32_t realtime_boost_q8;
    uint32_t compute_boost_q8;
    uint32_t storage_boost_q8;
    uint32_t background_boost_q8;
} dakos_perf_policy;

void dakos_perf_policy_init(dakos_perf_policy *policy, dakos_perf_mode mode);
uint32_t dakos_perf_task_weight(const dakos_perf_policy *policy,
                                dakos_sched_workload workload,
                                int32_t nice_value,
                                uint64_t waited_ticks);
uint64_t dakos_perf_vruntime_delta(uint64_t runtime_units, uint32_t weight);

#ifdef __cplusplus
}
#endif

#endif
