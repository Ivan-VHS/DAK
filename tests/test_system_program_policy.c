#include "dak/system/program_policy.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

static dak_system_program_descriptor_v1 mutation_descriptor(void)
{
    dak_system_program_descriptor_v1 descriptor = {0};
    descriptor.abi_version = DAK_SYSTEM_PROGRAM_ABI_V1;
    descriptor.program_id = 45u;
    descriptor.effect_class = DAK_SYSTEM_PROGRAM_EFFECT_MUTATION;
    descriptor.maximum_payload_bytes = 4096u;
    descriptor.read_capability_mask = DAK_SYSTEM_PROGRAM_CAP_OBSERVE;
    descriptor.manage_capability_mask = DAK_SYSTEM_PROGRAM_CAP_MANAGE;
    return descriptor;
}

static dak_system_program_request_v1 request_for(uint32_t action, uint32_t flags)
{
    dak_system_program_request_v1 request = {0};
    request.abi_version = DAK_SYSTEM_PROGRAM_ABI_V1;
    request.program_id = 45u;
    request.principal_id = 7u;
    request.principal_generation = 1u;
    request.action = action;
    request.flags = flags;
    request.payload_bytes = 128u;
    request.sequence = 1u;
    return request;
}

static void test_read_and_prepare_are_bounded(void)
{
    dak_system_program_descriptor_v1 descriptor = mutation_descriptor();
    dak_system_program_request_v1 request = request_for(DAK_SYSTEM_PROGRAM_INSPECT, 0u);

    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_OBSERVE, 0u, false) == DAK_SYSTEM_PROGRAM_POLICY_ALLOWED);

    request.action = DAK_SYSTEM_PROGRAM_PREPARE;
    request.flags = DAK_SYSTEM_PROGRAM_FLAG_DRY_RUN;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) == DAK_SYSTEM_PROGRAM_PLAN_READY);

    request.flags = 0u;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) == DAK_SYSTEM_PROGRAM_DENY_FLAGS);
}

static void test_invalid_identity_sequence_and_payload_fail_closed(void)
{
    dak_system_program_descriptor_v1 descriptor = mutation_descriptor();
    dak_system_program_request_v1 request = request_for(DAK_SYSTEM_PROGRAM_INSPECT, 0u);

    request.program_id = 564u;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_OBSERVE, 0u, false) == DAK_SYSTEM_PROGRAM_DENY_ID);

    request.program_id = descriptor.program_id;
    request.principal_generation = 0u;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_OBSERVE, 0u, false) == DAK_SYSTEM_PROGRAM_DENY_PRINCIPAL);

    request.principal_generation = 1u;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_OBSERVE, 1u, false) == DAK_SYSTEM_PROGRAM_DENY_SEQUENCE);

    request.payload_bytes = 4097u;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_OBSERVE, 0u, false) == DAK_SYSTEM_PROGRAM_DENY_PAYLOAD);

    request.payload_bytes = 1u;
    assert(dak_system_program_decide_v1(&descriptor, &request, 0u, 0u, false) ==
        DAK_SYSTEM_PROGRAM_DENY_CAPABILITY);
}

static void test_apply_needs_consent_and_a_qualified_provider(void)
{
    dak_system_program_descriptor_v1 descriptor = mutation_descriptor();
    dak_system_program_request_v1 request = request_for(DAK_SYSTEM_PROGRAM_APPLY, 0u);

    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) ==
        DAK_SYSTEM_PROGRAM_NEEDS_OPERATOR_CONSENT);

    request.flags = DAK_SYSTEM_PROGRAM_FLAG_OPERATOR_CONSENT;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) ==
        DAK_SYSTEM_PROGRAM_NATIVE_PROVIDER_REQUIRED);
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, true) ==
        DAK_SYSTEM_PROGRAM_PROVIDER_DISPATCH_READY);
}

static void test_privileged_and_read_only_effects_have_distinct_gates(void)
{
    dak_system_program_descriptor_v1 descriptor = mutation_descriptor();
    dak_system_program_request_v1 request = request_for(
        DAK_SYSTEM_PROGRAM_APPLY, DAK_SYSTEM_PROGRAM_FLAG_OPERATOR_CONSENT);

    descriptor.effect_class = DAK_SYSTEM_PROGRAM_EFFECT_PRIVILEGED;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) ==
        DAK_SYSTEM_PROGRAM_NEEDS_ELEVATED_CONSENT);

    request.flags |= DAK_SYSTEM_PROGRAM_FLAG_ELEVATED_CONSENT;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) ==
        DAK_SYSTEM_PROGRAM_NATIVE_PROVIDER_REQUIRED);

    descriptor.effect_class = DAK_SYSTEM_PROGRAM_EFFECT_READ_ONLY;
    assert(dak_system_program_decide_v1(&descriptor, &request,
        DAK_SYSTEM_PROGRAM_CAP_MANAGE, 0u, false) ==
        DAK_SYSTEM_PROGRAM_DENY_READ_ONLY_EFFECT);
}

int main(void)
{
    dak_system_program_descriptor_v1 descriptor = mutation_descriptor();
    dak_system_program_request_v1 request = request_for(DAK_SYSTEM_PROGRAM_INSPECT, 0u);

    assert(dak_system_program_decide_v1(NULL, &request, 0u, 0u, false) ==
        DAK_SYSTEM_PROGRAM_DENY_INVALID);
    assert(dak_system_program_decide_v1(&descriptor, NULL, 0u, 0u, false) ==
        DAK_SYSTEM_PROGRAM_DENY_INVALID);
    test_read_and_prepare_are_bounded();
    test_invalid_identity_sequence_and_payload_fail_closed();
    test_apply_needs_consent_and_a_qualified_provider();
    test_privileged_and_read_only_effects_have_distinct_gates();
    puts("DAK system-program policy tests passed");
    return 0;
}
