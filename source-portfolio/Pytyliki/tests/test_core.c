#include "core.h"
#include "pipeline.h"
#include "policy.h"
#include "processor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_cpu_and_benchmark(void)
{
    pl_cpu_info cpu;
    pl_benchmark benchmark;

    assert(pl_cpu_profile(&cpu) == 0);
    assert(cpu.logical_cpus >= 1u);
    assert(cpu.vendor[0] != '\0');
    assert(cpu.model[0] != '\0');

    assert(pl_run_benchmark(UINT64_C(10000), &benchmark) == 0);
    assert(benchmark.iterations == UINT64_C(10000));
    assert(benchmark.elapsed_ms >= 0.0);
    assert(pl_run_benchmark(0u, &benchmark) != 0);
    assert(pl_run_benchmark(UINT64_C(500000001), &benchmark) != 0);
}

static void test_processor_snapshot_and_suite(void)
{
    pl_processor_snapshot snapshot;
    pl_suite_result suite;

    assert(pl_processor_scan(&snapshot) == 0);
    assert(snapshot.architecture[0] != '\0');
    /* Usable vector flags must include CPU and OS-managed register state. */
    assert(!snapshot.avx || (snapshot.avx_hw && snapshot.osxsave && snapshot.avx_os_state));
    assert(!snapshot.avx2 || snapshot.avx);
    assert(!snapshot.fma || snapshot.avx);
    assert(!snapshot.avx512f || (snapshot.avx && snapshot.avx512_os_state));
    assert(!snapshot.avx512_os_state || snapshot.avx_os_state);

    assert(pl_processor_benchmark_suite(UINT64_C(50000), 1u, 2u, &suite) == 0);
    assert(suite.integrity_ok);
    assert(suite.checksum != 0u);
    assert(pl_processor_benchmark_suite(UINT64_C(50000), 0u, 2u, &suite) != 0);
}

static void test_policy(void)
{
    pl_role role;
    pl_action action;

    assert(pl_policy_authorize(PL_ROLE_VIEWER, PL_ACTION_READ));
    assert(pl_policy_authorize(PL_ROLE_VIEWER, PL_ACTION_ANALYZE));
    assert(!pl_policy_authorize(PL_ROLE_VIEWER, PL_ACTION_BENCHMARK));
    assert(pl_policy_authorize(PL_ROLE_CONTRIBUTOR, PL_ACTION_PROPOSE_PATCH));
    assert(pl_policy_authorize(PL_ROLE_MAINTAINER, PL_ACTION_APPLY_PATCH));
    assert(!pl_policy_authorize(PL_ROLE_MAINTAINER, PL_ACTION_MANAGE_ACCESS));
    assert(pl_policy_authorize(PL_ROLE_ADMIN, PL_ACTION_CHANGE_POLICY));
    assert(!pl_policy_authorize(PL_ROLE_ADMIN, PL_ACTION_WRITE_FIRMWARE));
    assert(!pl_policy_authorize(PL_ROLE_ADMIN, PL_ACTION_EXECUTE_INSPECTED_CODE));
    assert(pl_policy_parse_role("analyst", &role) == 0 && role == PL_ROLE_ANALYST);
    assert(pl_policy_parse_action("benchmark", &action) == 0 && action == PL_ACTION_BENCHMARK);
    assert(pl_policy_parse_role("root", &role) != 0);
}

static void test_pipeline(void)
{
    pl_pipeline_plan plan;

    assert(pl_pipeline_build(PL_TARGET_C11, &plan) == 0);
    assert(plan.stage_count == PL_STAGE_COUNT);
    assert(plan.deterministic);
    assert(plan.semantic_equivalence_required);
    assert(plan.human_review_required);
    assert(plan.is_reference_plan);
    assert(plan.stages[0] == PL_STAGE_PARSE);
    assert(plan.stages[PL_STAGE_COUNT - 1] == PL_STAGE_TEST);
    assert(pl_pipeline_build((pl_pipeline_target)99, &plan) != 0);
    assert(pl_pipeline_build(PL_TARGET_C23, &plan) == 0);
}

int main(void)
{
    test_cpu_and_benchmark();
    test_processor_snapshot_and_suite();
    test_policy();
    test_pipeline();
    puts("Processor, policy and pipeline core tests passed.");
    return 0;
}
