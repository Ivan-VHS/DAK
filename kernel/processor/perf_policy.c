#include "perf_policy.h"

#include <limits.h>
#include <stddef.h>

#define DAKOS_PERF_Q8_ONE 256u
#define DAKOS_PERF_MAX_WEIGHT 1000000u

static const uint32_t nice_weights[40] = {
    88761u, 71755u, 56483u, 46273u, 36291u, 29154u, 23254u, 18705u,
    14949u, 11916u, 9548u, 7620u, 6100u, 4904u, 3906u, 3121u,
    2501u, 1991u, 1586u, 1277u, 1024u, 820u, 655u, 526u,
    423u, 335u, 272u, 215u, 172u, 137u, 110u, 87u,
    70u, 56u, 45u, 36u, 29u, 23u, 18u, 15u
};

static uint64_t mul_div_sat(uint64_t value, uint64_t multiplier,
                            uint64_t divisor)
{
    uint64_t quotient;
    uint64_t remainder;
    uint64_t whole;
    uint64_t fraction;

    if (divisor == 0u) return UINT64_MAX;
    quotient = value / divisor;
    remainder = value % divisor;
    if (multiplier != 0u && quotient > UINT64_MAX / multiplier)
        return UINT64_MAX;
    whole = quotient * multiplier;
    if (multiplier != 0u && remainder > UINT64_MAX / multiplier)
        return UINT64_MAX;
    fraction = (remainder * multiplier) / divisor;
    if (UINT64_MAX - whole < fraction) return UINT64_MAX;
    return whole + fraction;
}

void dakos_perf_policy_init(dakos_perf_policy *policy, dakos_perf_mode mode)
{
    if (policy == NULL) return;

    policy->mode = (mode >= DAKOS_PERF_MODE_BALANCED &&
                    mode < DAKOS_PERF_MODE_COUNT)
        ? mode : DAKOS_PERF_MODE_BALANCED;
    policy->policy_strength = DAKOS_PERF_POLICY_STRENGTH_X3;
    policy->starvation_age_ticks = 20u;
    policy->interactive_boost_q8 = DAKOS_PERF_Q8_ONE;
    policy->realtime_boost_q8 = DAKOS_PERF_Q8_ONE;
    policy->compute_boost_q8 = DAKOS_PERF_Q8_ONE;
    policy->storage_boost_q8 = DAKOS_PERF_Q8_ONE;
    policy->background_boost_q8 = DAKOS_PERF_Q8_ONE;

    switch (policy->mode) {
    case DAKOS_PERF_MODE_LOW_LATENCY:
        policy->interactive_boost_q8 = 3u * DAKOS_PERF_Q8_ONE;
        policy->realtime_boost_q8 = 3u * DAKOS_PERF_Q8_ONE;
        policy->storage_boost_q8 = 384u;
        policy->background_boost_q8 = 192u;
        break;
    case DAKOS_PERF_MODE_THROUGHPUT:
        policy->compute_boost_q8 = 3u * DAKOS_PERF_Q8_ONE;
        policy->storage_boost_q8 = 384u;
        policy->interactive_boost_q8 = 320u;
        policy->realtime_boost_q8 = 320u;
        policy->background_boost_q8 = 192u;
        break;
    case DAKOS_PERF_MODE_BATTERY_SAVER:
        policy->interactive_boost_q8 = 320u;
        policy->realtime_boost_q8 = 320u;
        policy->compute_boost_q8 = 192u;
        policy->storage_boost_q8 = 192u;
        policy->background_boost_q8 = 160u;
        policy->starvation_age_ticks = 50u;
        break;
    case DAKOS_PERF_MODE_BALANCED:
    default:
        break;
    }
}

uint32_t dakos_perf_task_weight(const dakos_perf_policy *policy,
                                dakos_sched_workload workload,
                                int32_t nice_value,
                                uint64_t waited_ticks)
{
    uint32_t nice_index;
    uint32_t boost_q8 = DAKOS_PERF_Q8_ONE;
    uint64_t weight;
    uint64_t age_q8 = DAKOS_PERF_Q8_ONE;

    if (policy == NULL || workload < DAKOS_SCHED_WORKLOAD_COMPUTE ||
        workload >= DAKOS_SCHED_WORKLOAD_COUNT)
        return 1024u;

    if (nice_value < DAKOS_PERF_NICE_MIN) nice_index = 0u;
    else if (nice_value > DAKOS_PERF_NICE_MAX) nice_index = 39u;
    else nice_index = (uint32_t)(nice_value - DAKOS_PERF_NICE_MIN);

    switch (workload) {
    case DAKOS_SCHED_WORKLOAD_INTERACTIVE:
        boost_q8 = policy->interactive_boost_q8;
        break;
    case DAKOS_SCHED_WORKLOAD_REALTIME:
        boost_q8 = policy->realtime_boost_q8;
        break;
    case DAKOS_SCHED_WORKLOAD_COMPUTE:
        boost_q8 = policy->compute_boost_q8;
        break;
    case DAKOS_SCHED_WORKLOAD_STORAGE:
        boost_q8 = policy->storage_boost_q8;
        break;
    case DAKOS_SCHED_WORKLOAD_BACKGROUND:
        boost_q8 = policy->background_boost_q8;
        break;
    default:
        break;
    }

    weight = mul_div_sat(nice_weights[nice_index], boost_q8,
                         DAKOS_PERF_Q8_ONE);
    if (policy->starvation_age_ticks != 0u &&
        waited_ticks >= policy->starvation_age_ticks)
        age_q8 = 2u * DAKOS_PERF_Q8_ONE;
    weight = mul_div_sat(weight, age_q8, DAKOS_PERF_Q8_ONE);
    if (weight == 0u) weight = 1u;
    if (weight > DAKOS_PERF_MAX_WEIGHT) weight = DAKOS_PERF_MAX_WEIGHT;
    return (uint32_t)weight;
}

uint64_t dakos_perf_vruntime_delta(uint64_t runtime_units, uint32_t weight)
{
    if (weight == 0u) return UINT64_MAX;
    return mul_div_sat(runtime_units, 1024u, weight);
}
