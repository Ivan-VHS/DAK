#include "hardware_qualification.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_active_host_qualification(void)
{
    const pl_hwq_config config = {
        UINT64_C(10000),
        1u,
        1u,
        0,
        0u
    };
    pl_hwq_result result;

    assert(pl_hwq_run(&config, &result) == PL_HWQ_OK);
    assert(result.status == PL_HWQ_OK);
    assert(result.profile.base.logical_cpus >= 1u);
    assert(result.benchmark.integrity_ok != 0);
    assert(result.memory_bytes_allocated == UINT64_C(1048576));
    assert(result.memory_bytes_verified == UINT64_C(1048576));
    assert(result.memory_passes_completed == 1u);
    assert(result.memory_mismatch_offset == UINT64_MAX);
    assert(result.affinity_requested == 0);
    assert(result.affinity_applied == 0);
    assert(result.affinity_restored == 1);
}

static void test_rejects_unbounded_configuration(void)
{
    const pl_hwq_config config = {
        UINT64_C(1000),
        PL_HWQ_MAX_MEMORY_MIB + 1u,
        1u,
        0,
        0u
    };
    pl_hwq_result result;

    assert(pl_hwq_run(&config, &result) == PL_HWQ_INVALID_ARGUMENT);
    assert(result.status == PL_HWQ_INVALID_ARGUMENT);
    assert(result.affinity_requested == 0);
    assert(result.affinity_applied == 0);
    assert(result.affinity_restored == 1);
}

static void test_affinity_request_is_bounded_to_available_cpu_ids(void)
{
    const pl_hwq_config config = {
        UINT64_C(1000),
        1u,
        1u,
        1,
        UINT32_MAX
    };
    pl_hwq_result result;

    assert(pl_hwq_run(&config, &result) == PL_HWQ_AFFINITY_UNAVAILABLE);
    assert(result.affinity_requested == 1);
    assert(result.affinity_applied == 0);
    assert(result.affinity_restored == 0);
}

int main(void)
{
    test_active_host_qualification();
    test_rejects_unbounded_configuration();
    test_affinity_request_is_bounded_to_available_cpu_ids();

    puts("Pytyliki host hardware qualification tests passed");
    return 0;
}
