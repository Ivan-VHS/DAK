#include "flow_contract.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <string.h>

static void set_stage(pl_flow_stage_v1 *stage, uint32_t id, uint32_t kind,
                      uint32_t input_type, uint32_t output_type,
                      uint32_t input_ownership, uint32_t output_ownership,
                      uint32_t next_stage, uint32_t alternate_stage,
                      uint64_t effects, uint64_t iterations,
                      uint64_t memory_bytes, uint64_t source_offset,
                      uint64_t source_length) {
    memset(stage, 0, sizeof(*stage));
    stage->struct_size = (uint32_t)sizeof(*stage);
    stage->abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
    stage->stage_id = id;
    stage->kind = kind;
    stage->input_type = input_type;
    stage->output_type = output_type;
    stage->input_ownership = input_ownership;
    stage->output_ownership = output_ownership;
    stage->next_stage = next_stage;
    stage->alternate_stage = alternate_stage;
    stage->required_effects = effects;
    stage->max_iterations = iterations;
    stage->memory_bytes = memory_bytes;
    stage->source_offset = source_offset;
    stage->source_length = source_length;
}

static void set_linear_plan(pl_flow_plan_v1 *plan, pl_flow_stage_v1 stages[3]) {
    memset(plan, 0, sizeof(*plan));
    set_stage(&stages[0], 0u, PL_FLOW_STAGE_SOURCE,
              PL_FLOW_TYPE_NONE, PL_FLOW_TYPE_STREAM,
              PL_FLOW_OWNERSHIP_NONE, PL_FLOW_OWNERSHIP_HELD,
              1u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 0u, 6u);
    set_stage(&stages[1], 1u, PL_FLOW_STAGE_FOLD,
              PL_FLOW_TYPE_STREAM, PL_FLOW_TYPE_I64,
              PL_FLOW_OWNERSHIP_HELD, PL_FLOW_OWNERSHIP_STONE,
              2u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 8u, 16u, 7u, 4u);
    set_stage(&stages[2], 2u, PL_FLOW_STAGE_SINK,
              PL_FLOW_TYPE_I64, PL_FLOW_TYPE_NONE,
              PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_NONE,
              PL_FLOW_CONTRACT_NO_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
              0u, 0u, 0u, 12u, 4u);
    plan->struct_size = (uint32_t)sizeof(*plan);
    plan->abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
    plan->stage_count = 3u;
    plan->entry_stage = 0u;
    plan->flags = PL_FLOW_PLAN_DETERMINISTIC;
    plan->max_steps = 16u;
    plan->max_memory_bytes = 64u;
    plan->stages = stages;
}

static int32_t validate(pl_flow_plan_v1 *plan, pl_flow_error_v1 *error) {
    pl_flow_error_init(error);
    return pl_flow_contract_validate(plan, error);
}

static void test_valid_linear_flow(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    assert(validate(&plan, &error) == PL_FLOW_OK);
    assert(error.status == PL_FLOW_OK);
    assert(error.stage_index == PL_FLOW_CONTRACT_NO_STAGE);
}

static void test_valid_branching_flow(void) {
    pl_flow_stage_v1 stages[5];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    memset(&plan, 0, sizeof(plan));
    set_stage(&stages[0], 0u, PL_FLOW_STAGE_SOURCE,
              PL_FLOW_TYPE_NONE, PL_FLOW_TYPE_BOOL,
              PL_FLOW_OWNERSHIP_NONE, PL_FLOW_OWNERSHIP_STONE,
              1u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 0u, 6u);
    set_stage(&stages[1], 1u, PL_FLOW_STAGE_GATE,
              PL_FLOW_TYPE_BOOL, PL_FLOW_TYPE_BOOL,
              PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              2u, 3u, 0u, 0u, 0u, 7u, 4u);
    set_stage(&stages[2], 2u, PL_FLOW_STAGE_TRANSFORM,
              PL_FLOW_TYPE_BOOL, PL_FLOW_TYPE_I64,
              PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              4u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 12u, 5u);
    set_stage(&stages[3], 3u, PL_FLOW_STAGE_TRANSFORM,
              PL_FLOW_TYPE_BOOL, PL_FLOW_TYPE_I64,
              PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              4u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 18u, 5u);
    set_stage(&stages[4], 4u, PL_FLOW_STAGE_SINK,
              PL_FLOW_TYPE_I64, PL_FLOW_TYPE_NONE,
              PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_NONE,
              PL_FLOW_CONTRACT_NO_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
              0u, 0u, 0u, 24u, 4u);
    plan.struct_size = (uint32_t)sizeof(plan);
    plan.abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
    plan.stage_count = 5u;
    plan.entry_stage = 0u;
    plan.flags = PL_FLOW_PLAN_DETERMINISTIC;
    plan.max_steps = 8u;
    plan.stages = stages;

    pl_flow_error_init(&error);
    assert(pl_flow_contract_validate(&plan, &error) == PL_FLOW_OK);
}

static void test_abi_and_arguments(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    assert(validate(NULL, &error) == PL_FLOW_INVALID_ARGUMENT);
    plan.abi_version++;
    assert(validate(&plan, &error) == PL_FLOW_UNSUPPORTED_ABI);

    set_linear_plan(&plan, stages);
    plan.struct_size = 1u;
    assert(validate(&plan, &error) == PL_FLOW_UNSUPPORTED_ABI);

    set_linear_plan(&plan, stages);
    plan.stages = NULL;
    assert(validate(&plan, &error) == PL_FLOW_LIMIT_EXCEEDED);

    set_linear_plan(&plan, stages);
    plan.stage_count = PL_FLOW_CONTRACT_MAX_STAGES + 1u;
    assert(validate(&plan, &error) == PL_FLOW_LIMIT_EXCEEDED);

    set_linear_plan(&plan, stages);
    error.struct_size = 0u;
    assert(pl_flow_contract_validate(&plan, &error) == PL_FLOW_INVALID_ARGUMENT);
}

static void test_types_ownership_and_edges(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    stages[2].input_type = PL_FLOW_TYPE_BYTES;
    assert(validate(&plan, &error) == PL_FLOW_TYPE_MISMATCH);

    set_linear_plan(&plan, stages);
    stages[1].input_ownership = PL_FLOW_OWNERSHIP_LENT;
    assert(validate(&plan, &error) == PL_FLOW_OWNERSHIP_MISMATCH);

    set_linear_plan(&plan, stages);
    stages[1].next_stage = 1u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_EDGE);

    set_linear_plan(&plan, stages);
    stages[2].source_offset = 6u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_STAGE);

    set_linear_plan(&plan, stages);
    stages[1].source_offset = UINT64_MAX;
    stages[1].source_length = 2u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_STAGE);

    set_linear_plan(&plan, stages);
    stages[2].input_type = PL_FLOW_TYPE_BYTES;
    assert(pl_flow_contract_validate(&plan, NULL) == PL_FLOW_TYPE_MISMATCH);
}

static void test_gate_and_reachability(void) {
    pl_flow_stage_v1 stages[5];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    memset(&plan, 0, sizeof(plan));
    set_stage(&stages[0], 0u, PL_FLOW_STAGE_SOURCE, PL_FLOW_TYPE_NONE,
              PL_FLOW_TYPE_BOOL, PL_FLOW_OWNERSHIP_NONE, PL_FLOW_OWNERSHIP_STONE,
              1u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 0u, 4u);
    set_stage(&stages[1], 1u, PL_FLOW_STAGE_GATE, PL_FLOW_TYPE_BOOL,
              PL_FLOW_TYPE_BOOL, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              2u, 3u, 0u, 0u, 0u, 5u, 4u);
    set_stage(&stages[2], 2u, PL_FLOW_STAGE_TRANSFORM, PL_FLOW_TYPE_BOOL,
              PL_FLOW_TYPE_I64, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              4u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 10u, 4u);
    set_stage(&stages[3], 3u, PL_FLOW_STAGE_TRANSFORM, PL_FLOW_TYPE_BOOL,
              PL_FLOW_TYPE_I64, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
              4u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 15u, 4u);
    set_stage(&stages[4], 4u, PL_FLOW_STAGE_SINK, PL_FLOW_TYPE_I64,
              PL_FLOW_TYPE_NONE, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_NONE,
              PL_FLOW_CONTRACT_NO_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
              0u, 0u, 0u, 20u, 4u);
    plan.struct_size = (uint32_t)sizeof(plan);
    plan.abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
    plan.stage_count = 5u;
    plan.entry_stage = 0u;
    plan.flags = PL_FLOW_PLAN_DETERMINISTIC;
    plan.max_steps = 8u;
    plan.stages = stages;

    stages[1].alternate_stage = PL_FLOW_CONTRACT_NO_STAGE;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_STAGE);

    stages[1].alternate_stage = 3u;
    stages[3].next_stage = 3u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_EDGE);

    stages[3].next_stage = 4u;
    assert(validate(&plan, &error) == PL_FLOW_OK);

    {
        pl_flow_stage_v1 disconnected[4];
        pl_flow_plan_v1 disconnected_plan;

        set_stage(&disconnected[0], 0u, PL_FLOW_STAGE_SOURCE, PL_FLOW_TYPE_NONE,
                  PL_FLOW_TYPE_I64, PL_FLOW_OWNERSHIP_NONE, PL_FLOW_OWNERSHIP_STONE,
                  1u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 0u, 3u);
        set_stage(&disconnected[1], 1u, PL_FLOW_STAGE_TRANSFORM, PL_FLOW_TYPE_I64,
                  PL_FLOW_TYPE_I64, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_STONE,
                  2u, PL_FLOW_CONTRACT_NO_STAGE, 0u, 0u, 0u, 4u, 3u);
        set_stage(&disconnected[2], 2u, PL_FLOW_STAGE_SINK, PL_FLOW_TYPE_I64,
                  PL_FLOW_TYPE_NONE, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_NONE,
                  PL_FLOW_CONTRACT_NO_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, 0u, 0u, 8u, 3u);
        set_stage(&disconnected[3], 3u, PL_FLOW_STAGE_SINK, PL_FLOW_TYPE_I64,
                  PL_FLOW_TYPE_NONE, PL_FLOW_OWNERSHIP_STONE, PL_FLOW_OWNERSHIP_NONE,
                  PL_FLOW_CONTRACT_NO_STAGE, PL_FLOW_CONTRACT_NO_STAGE,
                  0u, 0u, 0u, 12u, 3u);
        memset(&disconnected_plan, 0, sizeof(disconnected_plan));
        disconnected_plan.struct_size = (uint32_t)sizeof(disconnected_plan);
        disconnected_plan.abi_version = PL_FLOW_CONTRACT_ABI_VERSION;
        disconnected_plan.stage_count = 4u;
        disconnected_plan.entry_stage = 0u;
        disconnected_plan.flags = PL_FLOW_PLAN_DETERMINISTIC;
        disconnected_plan.max_steps = 8u;
        disconnected_plan.stages = disconnected;
        assert(validate(&disconnected_plan, &error) == PL_FLOW_UNREACHABLE_STAGE);
    }
}

static void test_effects_and_capabilities(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    plan.flags = 0u;
    plan.declared_effects = PL_FLOW_EFFECT_FILE_READ;
    plan.granted_effects = PL_FLOW_EFFECT_FILE_READ;
    stages[0].required_effects = PL_FLOW_EFFECT_FILE_READ;
    assert(validate(&plan, &error) == PL_FLOW_OK);

    plan.granted_effects = 0u;
    assert(validate(&plan, &error) == PL_FLOW_CAPABILITY_DENIED);

    plan.granted_effects = PL_FLOW_EFFECT_FILE_READ;
    stages[1].required_effects = PL_FLOW_EFFECT_NETWORK;
    assert(validate(&plan, &error) == PL_FLOW_EFFECT_NOT_DECLARED);

    stages[1].required_effects = 0u;
    plan.flags = PL_FLOW_PLAN_DETERMINISTIC;
    assert(validate(&plan, &error) == PL_FLOW_NONDETERMINISTIC_EFFECT);
}

static void test_fold_and_budgets(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    stages[1].max_iterations = 0u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_FOLD);

    set_linear_plan(&plan, stages);
    plan.max_steps = 10u;
    assert(validate(&plan, &error) == PL_FLOW_BUDGET_EXCEEDED);

    set_linear_plan(&plan, stages);
    stages[1].memory_bytes = 65u;
    assert(validate(&plan, &error) == PL_FLOW_BUDGET_EXCEEDED);

    set_linear_plan(&plan, stages);
    plan.max_steps = UINT64_MAX;
    stages[1].max_iterations = UINT64_MAX;
    assert(validate(&plan, &error) == PL_FLOW_BUDGET_EXCEEDED);
}

static void test_stage_and_plan_flags(void) {
    pl_flow_stage_v1 stages[3];
    pl_flow_plan_v1 plan;
    pl_flow_error_v1 error;

    set_linear_plan(&plan, stages);
    plan.flags |= UINT32_C(0x80000000);
    assert(validate(&plan, &error) == PL_FLOW_INVALID_ARGUMENT);

    set_linear_plan(&plan, stages);
    plan.declared_effects = UINT64_C(1) << 63;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_ARGUMENT);

    set_linear_plan(&plan, stages);
    stages[1].reserved = 1u;
    assert(validate(&plan, &error) == PL_FLOW_INVALID_STAGE);
}

int main(void) {
    test_valid_linear_flow();
    test_valid_branching_flow();
    test_abi_and_arguments();
    test_types_ownership_and_edges();
    test_gate_and_reachability();
    test_effects_and_capabilities();
    test_fold_and_budgets();
    test_stage_and_plan_flags();
    return 0;
}
