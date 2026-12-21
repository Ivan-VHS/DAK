#include "dak/processor_control.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_topology_and_affinity(void) {
    ReaperLogicalCpu cpus[] = {
        {0U, 0U, 0U, 4U, REAPER_CPU_ONLINE},
        {1U, 0U, 0U, 4U, REAPER_CPU_ONLINE},
        {2U, 1U, 0U, 4U, REAPER_CPU_OFFLINE},
        {3U, 1U, 0U, 4U, REAPER_CPU_ONLINE}
    };
    DakProcessorTopology topology = {4U, 3U, 4U};
    assert(dak_processor_topology_validate(cpus, 4U, &topology) == DAK_PROCESSOR_OK);
    cpus[3].logical_id = 2U;
    assert(dak_processor_topology_validate(cpus, 4U, &topology) == DAK_PROCESSOR_DUPLICATE_CPU);
    cpus[3].logical_id = 3U;
    topology.online_cpu_count = 4U;
    assert(dak_processor_topology_validate(cpus, 4U, &topology) == DAK_PROCESSOR_INVALID_TOPOLOGY);
    assert(dak_processor_affinity_contains(UINT64_C(0x8000000000000001), 63U));
    assert(!dak_processor_affinity_contains(UINT64_C(1), 64U));
}

static void test_scheduler_order_and_round_robin(void) {
    DakProcessorThread threads[] = {
        {11U, 50U, UINT64_C(0x3), 10U, 10, 0U, REAPER_THREAD_READY},
        {12U, 20U, UINT64_C(0x1), 10U, 20, 0U, REAPER_THREAD_READY},
        {13U, 20U, UINT64_C(0x1), 10U, 20, 0U, REAPER_THREAD_READY},
        {14U, 5U, UINT64_C(0x2), 10U, 20, 0U, REAPER_THREAD_READY}
    };
    size_t selected = SIZE_MAX;
    assert(dak_processor_select_next(threads, 4U, 0U, 0U, &selected) == DAK_PROCESSOR_OK);
    assert(threads[selected].thread_id == 12U);
    assert(dak_processor_select_next(threads, 4U, 0U, 12U, &selected) == DAK_PROCESSOR_OK);
    assert(threads[selected].thread_id == 13U);
    assert(dak_processor_select_next(threads, 4U, 1U, 0U, &selected) == DAK_PROCESSOR_OK);
    assert(threads[selected].thread_id == 14U);
    threads[0].state = REAPER_THREAD_BLOCKED;
    threads[1].state = REAPER_THREAD_BLOCKED;
    threads[2].state = REAPER_THREAD_BLOCKED;
    assert(dak_processor_select_next(threads, 4U, 0U, 0U, &selected) == DAK_PROCESSOR_UNSUPPORTED);
}

static void test_thread_and_cpu_lifecycle(void) {
    assert(dak_processor_thread_transition_valid(REAPER_THREAD_CREATED, REAPER_THREAD_READY));
    assert(dak_processor_thread_transition_valid(REAPER_THREAD_RUNNING, REAPER_THREAD_SLEEPING));
    assert(!dak_processor_thread_transition_valid(REAPER_THREAD_ZOMBIE, REAPER_THREAD_READY));
    assert(!dak_processor_core_offline_allowed(REAPER_CPU_ONLINE, 0U, 0U, 0U, 0U, 0U));
    assert(!dak_processor_core_offline_allowed(REAPER_CPU_DRAINING, 0U, 1U, 0U, 0U, 0U));
    assert(dak_processor_core_offline_allowed(REAPER_CPU_DRAINING, 0U, 0U, 0U, 0U, 0U));
}

static void test_ap_startup_context_and_debug(void) {
    assert(dak_processor_ap_startup_validate(1, 1, 1, 1, 1, 1, 1) == DAK_PROCESSOR_OK);
    assert(dak_processor_ap_startup_validate(1, 0, 1, 1, 1, 1, 1) == DAK_PROCESSOR_NOT_QUIESCENT);
    uint8_t stack[512];
    uintptr_t base = (uintptr_t)stack;
    uintptr_t aligned = (base + 15U) & ~(uintptr_t)15U;
    assert(dak_processor_context_frame_validate(aligned, sizeof(stack) - (size_t)(aligned - base), aligned) == DAK_PROCESSOR_OK);
    assert(dak_processor_context_frame_validate(aligned, sizeof(stack) - (size_t)(aligned - base), aligned + 8U) == DAK_PROCESSOR_OK);
    assert(dak_processor_context_frame_validate(aligned, 64U, aligned) == DAK_PROCESSOR_INVALID_ARGUMENT);
    assert(dak_processor_context_frame_validate(aligned, sizeof(stack), aligned + 1U) == DAK_PROCESSOR_INVALID_TOPOLOGY);

    DakProcessorDebugSession session = {1U, 5000U, 4096U, 0U, 1U, 0U};
    assert(dak_processor_debug_session_validate(&session, 4U) == DAK_PROCESSOR_ACCESS_DENIED);
    session.capabilities = 1U;
    assert(dak_processor_debug_session_validate(&session, 4U) == DAK_PROCESSOR_OK);
    session.cpu_id = 4U;
    assert(dak_processor_debug_session_validate(&session, 4U) == DAK_PROCESSOR_INVALID_ARGUMENT);
}

static void test_live_update_and_power(void) {
    DakProcessorRevision active = {1U, 8U, REAPER_REVISION_ACTIVE, {1U}};
    DakProcessorRevision candidate = {1U, 9U, REAPER_REVISION_STAGED, {2U}};
    DakProcessorEvidence evidence = {100U, 100U, 0U, 9500U, {2U}};
    assert(dak_processor_live_update_validate(&active, &candidate, &evidence,
        1, 1, 1, 1, 1) == DAK_PROCESSOR_OK);
    assert(dak_processor_live_update_validate(&active, &candidate, &evidence,
        1, 1, 1, 0, 1) == DAK_PROCESSOR_ACCESS_DENIED);
    candidate.abi_major = 2U;
    assert(dak_processor_live_update_validate(&active, &candidate, &evidence,
        1, 1, 1, 1, 1) == DAK_PROCESSOR_INCOMPATIBLE_ABI);
    assert(dak_processor_power_request_validate(1, 0, 1) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(dak_processor_power_request_validate(1, 1, 0) == DAK_PROCESSOR_UNSUPPORTED);
    assert(dak_processor_power_request_validate(1, 1, 1) == DAK_PROCESSOR_OK);
}

typedef struct {
    uint32_t qualification_calls;
    uint32_t frequency_calls;
    uint32_t power_calls;
    uint32_t debug_calls;
    uint32_t verify_calls;
    uint32_t stage_calls;
    uint32_t activate_calls;
    uint32_t rollback_calls;
    uint64_t staged_generation;
    uint32_t last_qualified_cpu;
    uint32_t last_qualified_generation;
    DakProcessorStatus qualification_status;
} FakeProcessorAdapter;

static DakProcessorStatus fake_qualify_power(
    void *context, uint32_t cpu_id, uint32_t topology_generation
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(cpu_id == 1U);
    assert(topology_generation == 4U);
    ++fake->qualification_calls;
    fake->last_qualified_cpu = cpu_id;
    fake->last_qualified_generation = topology_generation;
    return fake->qualification_status;
}

static DakProcessorStatus fake_frequency(
    void *context, uint32_t cpu_id, uint32_t minimum_khz,
    uint32_t target_khz, uint32_t maximum_khz, uint32_t generation
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(cpu_id == 1U && minimum_khz <= target_khz);
    assert(target_khz <= maximum_khz && generation == 4U);
    ++fake->frequency_calls;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_power_profile(
    void *context, uint32_t cpu_id, DakProcessorPowerProfile profile,
    uint32_t generation
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(cpu_id == 1U && profile == DAK_PROCESSOR_POWER_BALANCED);
    assert(generation == 4U);
    ++fake->power_calls;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_debug(
    void *context, uint32_t cpu_id, uint32_t flags,
    uint32_t timeout_ms, uint8_t *buffer,
    size_t capacity, size_t *written
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(cpu_id == 0U && flags == 1U && timeout_ms == 500U);
    ++fake->debug_calls;
    const size_t count = capacity < 8U ? capacity : 8U;
    for (size_t i = 0U; i < count; ++i) buffer[i] = (uint8_t)(i + 1U);
    *written = count;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_verify(
    void *context, const uint8_t *image, size_t image_size,
    const uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES],
    const uint8_t *signature, size_t signature_size
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    ++fake->verify_calls;
    if (image == NULL || image_size == 0U || signature == NULL ||
        signature_size != 1U || signature[0] != 0xa5U ||
        image[0] != digest[0])
        return DAK_PROCESSOR_ACCESS_DENIED;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_stage(
    void *context, uint64_t generation,
    const uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES],
    const uint8_t *image, size_t image_size, uint64_t *ticket
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(image != NULL && image_size > 0U && image[0] == digest[0]);
    ++fake->stage_calls;
    fake->staged_generation = generation;
    *ticket = UINT64_C(77);
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_activate(
    void *context, uint64_t ticket, uint64_t generation
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(ticket == UINT64_C(77) && generation == fake->staged_generation);
    ++fake->activate_calls;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_rollback(
    void *context, uint64_t ticket, uint64_t known_good_generation
) {
    FakeProcessorAdapter *fake = (FakeProcessorAdapter *)context;
    assert(ticket == UINT64_C(77) && known_good_generation + 1U == fake->staged_generation);
    ++fake->rollback_calls;
    return DAK_PROCESSOR_OK;
}

static void test_capability_gated_platform_adapters(void) {
    FakeProcessorAdapter fake = {0};
    DakProcessorPlatformOps ops = {
        .context = &fake,
        .capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL |
                        DAK_PROCESSOR_CAP_DEBUG_CAPTURE |
                        DAK_PROCESSOR_CAP_PATCH_STAGE |
                        DAK_PROCESSOR_CAP_PATCH_ACTIVATE |
                        DAK_PROCESSOR_CAP_PATCH_ROLLBACK,
        .qualify_power_adapter = fake_qualify_power,
        .set_frequency_cap = fake_frequency,
        .set_power_profile = fake_power_profile,
        .debug_capture = fake_debug,
        .verify_artifact = fake_verify,
        .stage_patch = fake_stage,
        .activate_patch = fake_activate,
        .rollback_patch = fake_rollback
    };

    assert(dak_processor_apply_frequency_cap(
        &ops, 1U, 800000U, 3000000U, 5000000U, 4U
    ) == DAK_PROCESSOR_OK);
    assert(fake.frequency_calls == 1U);
    assert(dak_processor_apply_power_profile(
        &ops, 1U, DAK_PROCESSOR_POWER_BALANCED, 4U
    ) == DAK_PROCESSOR_OK);
    assert(fake.power_calls == 1U);
    assert(fake.qualification_calls == 2U);
    assert(fake.last_qualified_cpu == 1U);
    assert(fake.last_qualified_generation == 4U);

    const uint32_t frequency_calls = fake.frequency_calls;
    const uint32_t power_calls = fake.power_calls;
    fake.qualification_status = DAK_PROCESSOR_STALE_GENERATION;
    assert(dak_processor_apply_frequency_cap(
        &ops, 1U, 800000U, 3000000U, 5000000U, 4U
    ) == DAK_PROCESSOR_STALE_GENERATION);
    assert(dak_processor_apply_power_profile(
        &ops, 1U, DAK_PROCESSOR_POWER_BALANCED, 4U
    ) == DAK_PROCESSOR_STALE_GENERATION);
    assert(fake.frequency_calls == frequency_calls);
    assert(fake.power_calls == power_calls);

    fake.qualification_status = (DakProcessorStatus)99;
    assert(dak_processor_apply_power_profile(
        &ops, 1U, DAK_PROCESSOR_POWER_BALANCED, 4U
    ) == DAK_PROCESSOR_ADAPTER_FAILURE);
    assert(fake.power_calls == power_calls);

    DakProcessorPlatformOps unqualified_ops = ops;
    unqualified_ops.qualify_power_adapter = NULL;
    assert(dak_processor_apply_frequency_cap(
        &unqualified_ops, 1U, 800000U, 3000000U, 5000000U, 4U
    ) == DAK_PROCESSOR_UNSUPPORTED);
    assert(dak_processor_apply_power_profile(
        &unqualified_ops, 1U, DAK_PROCESSOR_POWER_BALANCED, 4U
    ) == DAK_PROCESSOR_UNSUPPORTED);
    assert(fake.frequency_calls == frequency_calls);
    assert(fake.power_calls == power_calls);

    DakProcessorPlatformOps denied_ops = ops;
    denied_ops.capabilities &=
        ~((uint32_t)DAK_PROCESSOR_CAP_POWER_CONTROL);
    assert(dak_processor_apply_frequency_cap(
        &denied_ops, 1U, 800000U, 3000000U, 5000000U, 4U
    ) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(dak_processor_apply_power_profile(
        &denied_ops, 1U, DAK_PROCESSOR_POWER_BALANCED, 4U
    ) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(fake.frequency_calls == frequency_calls);
    assert(fake.power_calls == power_calls);
    assert(dak_processor_apply_power_profile(
        &ops, 1U, (DakProcessorPowerProfile)99, 4U
    ) == DAK_PROCESSOR_INVALID_ARGUMENT);
    assert(dak_processor_apply_frequency_cap(
        &ops, 1U, 4000000U, 3000000U, 5000000U, 4U
    ) == DAK_PROCESSOR_INVALID_ARGUMENT);

    DakProcessorDebugSession session = {
        0U, 500U, 16U, UINT32_C(1), 1U, 0U
    };
    uint8_t capture[32] = {0U};
    size_t written = 0U;
    assert(dak_processor_debug_capture(
        &ops, &session, 2U, capture, sizeof(capture), &written
    ) == DAK_PROCESSOR_OK);
    assert(written == 8U && capture[0] == 1U && fake.debug_calls == 1U);
    session.capture_limit = 100U;
    assert(dak_processor_debug_capture(
        &ops, &session, 2U, capture, sizeof(capture), &written
    ) == DAK_PROCESSOR_OUTPUT_TOO_LARGE);

    const uint8_t active_digest[DAK_PROCESSOR_DIGEST_BYTES] = {1U};
    const uint8_t candidate_digest[DAK_PROCESSOR_DIGEST_BYTES] = {2U};
    const uint8_t image[] = {2U, 3U, 4U, 5U};
    const uint8_t signature[] = {0xa5U};
    DakProcessorRevision active = {
        1U, 8U, REAPER_REVISION_ACTIVE, {1U}
    };
    DakProcessorRevision candidate = {
        1U, 9U, REAPER_REVISION_STAGED, {2U}
    };
    DakProcessorEvidence evidence = {
        100U, 100U, 0U, 9500U, {2U}
    };
    DakProcessorPatchTicket ticket = {0};

    (void)active_digest;
    (void)candidate_digest;
    assert(dak_processor_stage_patch(
        &ops, &active, &candidate, &evidence,
        image, sizeof(image), signature, sizeof(signature),
        1, 1, 1, 1, &ticket
    ) == DAK_PROCESSOR_OK);
    assert(ticket.token == UINT64_C(77));
    assert(fake.verify_calls == 1U && fake.stage_calls == 1U);
    assert(dak_processor_activate_patch(&ops, &ticket, 1, 0)
           == DAK_PROCESSOR_NOT_QUIESCENT);
    assert(dak_processor_activate_patch(&ops, &ticket, 1, 1)
           == DAK_PROCESSOR_OK);
    assert(dak_processor_rollback_patch(&ops, &ticket, 8U)
           == DAK_PROCESSOR_OK);
    assert(fake.activate_calls == 1U && fake.rollback_calls == 1U);

    const uint8_t bad_signature[] = {0U};
    DakProcessorPatchTicket rejected = {0};
    assert(dak_processor_stage_patch(
        &ops, &active, &candidate, &evidence,
        image, sizeof(image), bad_signature, sizeof(bad_signature),
        1, 1, 1, 1, &rejected
    ) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(fake.stage_calls == 1U);
}

int main(void) {
    test_topology_and_affinity();
    test_scheduler_order_and_round_robin();
    test_thread_and_cpu_lifecycle();
    test_ap_startup_context_and_debug();
    test_live_update_and_power();
    test_capability_gated_platform_adapters();
    puts("Reaper native processor-control tests passed");
    return 0;
}
