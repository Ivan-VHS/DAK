#include "pulse_contract.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <string.h>

static void init_grant(pl_pulse_grant_v1 *grant, uint32_t kind,
                       uint32_t access, uint64_t target, uint32_t parameter,
                       uint32_t calls, int64_t min_value, int64_t max_value) {
    memset(grant, 0, sizeof(*grant));
    grant->struct_size = (uint32_t)sizeof(*grant);
    grant->abi_version = PL_PULSE_ABI_VERSION;
    grant->operation_kind = kind;
    grant->access_flags = access;
    grant->target_id = target;
    grant->parameter_id = parameter;
    grant->max_calls = calls;
    grant->min_value = min_value;
    grant->max_value = max_value;
}

static void init_operation(pl_pulse_operation_v1 *operation, uint32_t id,
                           uint32_t kind, uint64_t target, uint32_t parameter,
                           uint32_t calls, int64_t min_value, int64_t max_value,
                           uint64_t effects) {
    memset(operation, 0, sizeof(*operation));
    operation->struct_size = (uint32_t)sizeof(*operation);
    operation->abi_version = PL_PULSE_ABI_VERSION;
    operation->operation_id = id;
    operation->operation_kind = kind;
    operation->target_id = target;
    operation->parameter_id = parameter;
    operation->call_count = calls;
    operation->min_value = min_value;
    operation->max_value = max_value;
    operation->required_effects = effects;
}

static void init_plan(pl_pulse_plan_v1 *plan, uint32_t context,
                      uint32_t target, const pl_pulse_operation_v1 *operations,
                      uint32_t operation_count, const pl_pulse_grant_v1 *grants,
                      uint32_t grant_count, uint64_t effects) {
    memset(plan, 0, sizeof(*plan));
    plan->struct_size = (uint32_t)sizeof(*plan);
    plan->abi_version = PL_PULSE_ABI_VERSION;
    plan->context = context;
    plan->target_kind = target;
    plan->operation_count = operation_count;
    plan->grant_count = grant_count;
    plan->declared_effects = effects;
    plan->granted_effects = effects;
    plan->max_steps = 100u;
    plan->max_memory_bytes = 4096u;
    plan->operations = operations;
    plan->grants = grants;
}

static int32_t validate(pl_pulse_plan_v1 *plan, pl_pulse_error_v1 *error) {
    pl_pulse_error_init(error);
    return pl_pulse_plan_validate(plan, error);
}

static void test_read_only_inspection(void) {
    pl_pulse_operation_v1 operation;
    pl_pulse_grant_v1 grant;
    pl_pulse_plan_v1 plan;
    pl_pulse_error_v1 error;

    init_operation(&operation, 0u, PL_PULSE_OP_READ_IDENTITY, 77u, 0u, 1u,
                   0, 0, PL_PULSE_EFFECT_DEVICE_READ);
    init_grant(&grant, PL_PULSE_OP_READ_IDENTITY, PL_PULSE_ACCESS_READ,
               77u, 0u, 4u, 0, 0);
    init_plan(&plan, PL_PULSE_CONTEXT_INSPECTION,
              PL_PULSE_TARGET_INSPECTION_ONLY, &operation, 1u, &grant, 1u,
              PL_PULSE_EFFECT_DEVICE_READ);
    assert(validate(&plan, &error) == PL_PULSE_OK);
}

static void test_virtual_write_requires_exact_grant(void) {
    pl_pulse_operation_v1 operation;
    pl_pulse_grant_v1 grant;
    pl_pulse_plan_v1 plan;
    pl_pulse_error_v1 error;

    init_operation(&operation, 0u, PL_PULSE_OP_WRITE_VIRTUAL_PARAMETER,
                   12u, 4u, 2u, 10, 40, PL_PULSE_EFFECT_DEVICE_WRITE);
    init_grant(&grant, PL_PULSE_OP_WRITE_VIRTUAL_PARAMETER,
               PL_PULSE_ACCESS_WRITE, 12u, 4u, 4u, 0, 50);
    init_plan(&plan, PL_PULSE_CONTEXT_DRIVER, PL_PULSE_TARGET_VIRTUAL,
              &operation, 1u, &grant, 1u, PL_PULSE_EFFECT_DEVICE_WRITE);
    assert(validate(&plan, &error) == PL_PULSE_OK);

    operation.max_value = 60;
    assert(validate(&plan, &error) == PL_PULSE_RANGE_DENIED);
    assert(error.status == PL_PULSE_RANGE_DENIED);

    operation.max_value = 40;
    operation.target_id = 13u;
    assert(validate(&plan, &error) == PL_PULSE_SCOPE_MISMATCH);
    assert(error.status == PL_PULSE_SCOPE_MISMATCH);

    operation.target_id = 12u;
    operation.call_count = 5u;
    assert(validate(&plan, &error) == PL_PULSE_LIMIT_EXCEEDED);
    assert(error.status == PL_PULSE_LIMIT_EXCEEDED);
}

static void test_physical_device_access_is_denied(void) {
    pl_pulse_operation_v1 operation;
    pl_pulse_grant_v1 grant;
    pl_pulse_plan_v1 plan;
    pl_pulse_error_v1 error;

    init_operation(&operation, 0u, PL_PULSE_OP_READ_STATUS, 1u, 0u, 1u,
                   0, 0, PL_PULSE_EFFECT_DEVICE_READ);
    init_grant(&grant, PL_PULSE_OP_READ_STATUS, PL_PULSE_ACCESS_READ,
               1u, 0u, 1u, 0, 0);
    init_plan(&plan, PL_PULSE_CONTEXT_DRIVER, PL_PULSE_TARGET_PHYSICAL,
              &operation, 1u, &grant, 1u, PL_PULSE_EFFECT_DEVICE_READ);
    assert(validate(&plan, &error) == PL_PULSE_PHYSICAL_ACCESS_DENIED);
}

static void test_audio_rt_contract(void) {
    pl_pulse_operation_v1 operation;
    pl_pulse_plan_v1 plan;
    pl_pulse_error_v1 error;

    init_operation(&operation, 0u, PL_PULSE_OP_RT_PROCESS_BUFFER, 0u, 0u,
                   1u, 0, 0,
                   PL_PULSE_EFFECT_AUDIO_BUFFER_READ |
                   PL_PULSE_EFFECT_AUDIO_BUFFER_WRITE |
                   PL_PULSE_EFFECT_DSP_KERNEL |
                   PL_PULSE_EFFECT_BOUNDED_QUEUE);
    init_plan(&plan, PL_PULSE_CONTEXT_AUDIO_RT, PL_PULSE_TARGET_OFFLINE,
              &operation, 1u, NULL, 0u, operation.required_effects);
    plan.max_memory_bytes = 0u;
    plan.max_queue_items = 64u;
    assert(validate(&plan, &error) == PL_PULSE_OK);

    plan.declared_effects |= PL_PULSE_EFFECT_ALLOCATE;
    plan.granted_effects |= PL_PULSE_EFFECT_ALLOCATE;
    assert(validate(&plan, &error) == PL_PULSE_RT_UNSAFE_EFFECT);

    plan.declared_effects &= ~PL_PULSE_EFFECT_ALLOCATE;
    plan.granted_effects &= ~PL_PULSE_EFFECT_ALLOCATE;
    plan.max_memory_bytes = 64u;
    assert(validate(&plan, &error) == PL_PULSE_RT_UNSAFE_EFFECT);
}

static void test_effect_budget_and_abi(void) {
    pl_pulse_operation_v1 operation;
    pl_pulse_plan_v1 plan;
    pl_pulse_error_v1 error;

    init_operation(&operation, 0u, PL_PULSE_OP_RT_READ_ATOMIC_STATE, 0u, 0u,
                   1u, 0, 0, PL_PULSE_EFFECT_ATOMIC_STATE);
    init_plan(&plan, PL_PULSE_CONTEXT_AUDIO_RT, PL_PULSE_TARGET_OFFLINE,
              &operation, 1u, NULL, 0u, PL_PULSE_EFFECT_ATOMIC_STATE);
    plan.max_memory_bytes = 0u;
    plan.max_queue_items = 8u;
    plan.abi_version++;
    assert(validate(&plan, &error) == PL_PULSE_UNSUPPORTED_ABI);

    plan.abi_version = PL_PULSE_ABI_VERSION;
    plan.granted_effects = 0u;
    assert(validate(&plan, &error) == PL_PULSE_EFFECT_NOT_DECLARED);

    plan.granted_effects = PL_PULSE_EFFECT_ATOMIC_STATE;
    plan.max_steps = 0u;
    assert(validate(&plan, &error) == PL_PULSE_LIMIT_EXCEEDED);
}

int main(void) {
    test_read_only_inspection();
    test_virtual_write_requires_exact_grant();
    test_physical_device_access_is_denied();
    test_audio_rt_contract();
    test_effect_budget_and_abi();
    return 0;
}
