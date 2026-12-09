#ifdef NDEBUG
#undef NDEBUG
#endif

#include "power_idle.h"

#include <assert.h>
#include <stdio.h>

static int fake_revalidate(void *context, uint32_t cpu_id, uint64_t deadline) {
    uint32_t *calls = (uint32_t *)context;
    assert(cpu_id == 1U);
    assert(deadline == UINT64_C(9000000));
    ++*calls;
    return 1;
}

static void test_halt_admission_requires_every_wake_path(void) {
    dak_x86_power_idle_backend backend = {
        .context = NULL,
        .logical_cpu_count = 2U,
        .lapic_ready_mask = UINT64_C(3),
        .local_timer_armed_mask = UINT64_C(3),
        .wake_ipi_ready_mask = UINT64_C(3),
        .revalidate = fake_revalidate
    };
    assert(dak_x86_64_idle_admission(
        &backend, 1U, DUCKOS_POWER_IDLE_HALT, UINT64_C(9000000), 0U
    ) == DAK_X86_IDLE_OK);
    backend.lapic_ready_mask = UINT64_C(1);
    assert(dak_x86_64_idle_admission(
        &backend, 1U, DUCKOS_POWER_IDLE_HALT, UINT64_C(9000000), 0U
    ) == DAK_X86_IDLE_UNSUPPORTED);
    backend.lapic_ready_mask = UINT64_C(3);
    backend.local_timer_armed_mask = UINT64_C(1);
    assert(dak_x86_64_idle_admission(
        &backend, 1U, DUCKOS_POWER_IDLE_HALT, UINT64_C(9000000), 0U
    ) == DAK_X86_IDLE_UNSUPPORTED);
    backend.local_timer_armed_mask = UINT64_C(3);
    backend.wake_ipi_ready_mask = UINT64_C(1);
    assert(dak_x86_64_idle_admission(
        &backend, 1U, DUCKOS_POWER_IDLE_HALT, UINT64_C(9000000), 0U
    ) == DAK_X86_IDLE_UNSUPPORTED);
}

static void test_halt_rejects_unsafe_requests(void) {
    dak_x86_power_idle_backend backend = {
        .logical_cpu_count = 1U,
        .lapic_ready_mask = UINT64_C(1),
        .local_timer_armed_mask = UINT64_C(1),
        .wake_ipi_ready_mask = UINT64_C(1),
        .revalidate = fake_revalidate
    };
    assert(dak_x86_64_idle_admission(
        &backend, 0U, DUCKOS_POWER_IDLE_DEEP, UINT64_C(1000), 0U
    ) == DAK_X86_IDLE_UNSUPPORTED);
    assert(dak_x86_64_idle_admission(
        &backend, 0U, DUCKOS_POWER_IDLE_HALT, UINT64_C(1000), UINT64_C(1) << 9U
    ) == DAK_X86_IDLE_INVALID_STATE);
    assert(dak_x86_64_idle_admission(
        &backend, 0U, DUCKOS_POWER_IDLE_HALT, 0U, 0U
    ) == DAK_X86_IDLE_INVALID_ARGUMENT);
    assert(dak_x86_64_idle_admission(
        &backend, 64U, DUCKOS_POWER_IDLE_HALT, UINT64_C(1000), 0U
    ) == DAK_X86_IDLE_INVALID_ARGUMENT);
}

static void test_admission_does_not_run_privileged_idle_in_hosted_tests(void) {
    uint32_t revalidation_calls = 0U;
    dak_x86_power_idle_backend backend = {
        .context = &revalidation_calls,
        .logical_cpu_count = 2U,
        .lapic_ready_mask = UINT64_C(3),
        .local_timer_armed_mask = UINT64_C(3),
        .wake_ipi_ready_mask = UINT64_C(3),
        .revalidate = fake_revalidate
    };
    assert(dak_x86_64_idle_admission(
        &backend, 1U, DUCKOS_POWER_IDLE_HALT, UINT64_C(9000000), 0U
    ) == DAK_X86_IDLE_OK);
    assert(revalidation_calls == 0U);
}

int main(void) {
    test_halt_admission_requires_every_wake_path();
    test_halt_rejects_unsafe_requests();
    test_admission_does_not_run_privileged_idle_in_hosted_tests();
    puts("DAK x86_64 power idle admission tests passed");
    return 0;
}
