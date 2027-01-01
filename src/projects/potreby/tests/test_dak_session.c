#include "potreby/dak_session.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static PotrebyDakSessionLease valid_lease(void)
{
    PotrebyDakSessionLease lease = {0};
    lease.struct_size = (uint32_t)sizeof(lease);
    lease.abi_major = POTREBY_DAK_SESSION_ABI_MAJOR;
    lease.abi_minor = POTREBY_DAK_SESSION_ABI_MINOR;
    lease.state = POTREBY_DAK_SESSION_ACTIVE;
    lease.tick_rate_hz = 60u;
    lease.session_id = 41u;
    lease.session_generation = 3u;
    lease.authority_epoch = 7u;
    lease.capabilities = POTREBY_DAK_CAP_ACTIVE_REQUIRED |
        POTREBY_DAK_CAP_USER_DATA_READ | POTREBY_DAK_CAP_USER_DATA_WRITE;
    lease.surface_id = 90u;
    lease.surface_generation = 5u;
    lease.surface_width = 1280u;
    lease.surface_height = 720u;
    lease.surface_pitch_bytes = 5120u;
    lease.pixel_format = POTREBY_DAK_SESSION_ARGB8888;
    lease.surface_buffer_bytes = UINT64_C(3686400);
    lease.max_surface_bytes = UINT64_C(16777216);
    lease.max_memory_bytes = UINT64_C(268435456);
    lease.max_input_events_per_tick = 32u;
    lease.max_render_commands = 4096u;
    lease.max_frame_time_us = 20000u;
    lease.max_cpu_time_us_per_tick = 12000u;
    lease.max_workers = 4u;
    return lease;
}

static void test_lease_and_input_replay_guard(void)
{
    PotrebyDakSessionLease lease = valid_lease();
    PotrebyDakSessionGuard guard;
    PotrebyDakInputBatch batch = {41u, 3u, 7u, 1u, 1u, 4u, 0u};
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_OK);
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_OK);
    assert(guard.last_input_sequence == 1u && guard.last_tick_id == 1u);
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_STALE_LEASE);
    batch.sequence = 2u;
    batch.event_count = 33u;
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_QUOTA_EXCEEDED);
    assert(guard.last_input_sequence == 1u && guard.last_tick_id == 1u);
    batch.event_count = 1u;
    batch.authority_epoch = 6u;
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_STALE_LEASE);
    batch.authority_epoch = 7u;
    batch.tick_id = 0u;
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_STALE_LEASE);
}

static void test_surface_generation_and_budgets(void)
{
    PotrebyDakSessionLease lease = valid_lease();
    PotrebyDakSessionGuard guard;
    PotrebyDakPresentRequest request = {
        41u, 3u, 7u, 90u, 5u, 1280u, 720u, 5120u,
        POTREBY_DAK_SESSION_ARGB8888, UINT64_C(3686400), 2000u, 16000u
    };
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_OK);
    assert(potreby_dak_session_admit_present(&guard, &request) == POTREBY_DAK_SESSION_OK);
    request.surface_generation = 4u;
    assert(potreby_dak_session_admit_present(&guard, &request) == POTREBY_DAK_SESSION_STALE_LEASE);
    request.surface_generation = 5u;
    request.render_command_count = 4097u;
    assert(potreby_dak_session_admit_present(&guard, &request) == POTREBY_DAK_SESSION_QUOTA_EXCEEDED);
    request.render_command_count = 100u;
    request.frame_time_us = 20001u;
    assert(potreby_dak_session_admit_present(&guard, &request) == POTREBY_DAK_SESSION_QUOTA_EXCEEDED);
    request.frame_time_us = 10000u;
    request.pitch_bytes = 16u;
    assert(potreby_dak_session_admit_present(&guard, &request) == POTREBY_DAK_SESSION_INVALID_ARGUMENT);
}

static void test_refresh_and_suspend_revoke(void)
{
    PotrebyDakSessionLease lease = valid_lease();
    PotrebyDakSessionLease refreshed;
    PotrebyDakSessionGuard guard;
    PotrebyDakInputBatch batch = {41u, 3u, 7u, 8u, 8u, 1u, 0u};
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_OK);
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_OK);

    refreshed = lease;
    refreshed.input_sequence_floor = 9u;
    refreshed.tick_id_floor = 9u;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_OK);
    batch.sequence = 9u;
    batch.tick_id = 9u;
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_STALE_LEASE);

    refreshed.capabilities &= ~(uint64_t)POTREBY_DAK_CAP_USER_DATA_WRITE;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_STALE_LEASE);
    refreshed = lease;
    refreshed.input_sequence_floor = 9u;
    refreshed.tick_id_floor = 9u;
    refreshed.surface_width = 1920u;
    refreshed.surface_height = 1080u;
    refreshed.surface_pitch_bytes = 7680u;
    refreshed.surface_buffer_bytes = UINT64_C(8294400);
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_STALE_LEASE);
    refreshed.surface_generation = 6u;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_OK);

    refreshed.authority_epoch = 8u;
    refreshed.state = POTREBY_DAK_SESSION_SUSPENDED;
    refreshed.input_sequence_floor = 9u;
    refreshed.tick_id_floor = 9u;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_OK);
    batch.authority_epoch = 8u;
    batch.sequence = 10u;
    batch.tick_id = 10u;
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_BAD_STATE);

    refreshed.state = POTREBY_DAK_SESSION_REVOKED;
    refreshed.capabilities = 0u;
    refreshed.authority_epoch = 9u;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_OK);
    assert(potreby_dak_session_admit_input(&guard, &batch) == POTREBY_DAK_SESSION_STALE_LEASE);
    refreshed.state = POTREBY_DAK_SESSION_ACTIVE;
    refreshed.capabilities = POTREBY_DAK_CAP_ACTIVE_REQUIRED;
    refreshed.authority_epoch = 10u;
    assert(potreby_dak_session_guard_refresh(&guard, &refreshed) == POTREBY_DAK_SESSION_STALE_LEASE);
}
static void test_usage_limits_and_fail_closed_validation(void)
{
    PotrebyDakSessionLease lease = valid_lease();
    PotrebyDakSessionGuard guard;
    PotrebyDakUsageSample sample = {
        41u, 3u, 7u, 0u, UINT64_C(200000000), UINT64_C(8000000), 10000u, 3u
    };
    uint32_t exceeded = UINT32_MAX;
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_OK);
    assert(potreby_dak_session_check_usage(&guard, &sample, &exceeded) == POTREBY_DAK_SESSION_OK);
    assert(exceeded == 0u);
    sample.resident_memory_bytes = UINT64_C(300000000);
    sample.surface_bytes = UINT64_C(20000000);
    sample.cpu_time_us = 13000u;
    sample.worker_count = 5u;
    assert(potreby_dak_session_check_usage(&guard, &sample, &exceeded) == POTREBY_DAK_SESSION_QUOTA_EXCEEDED);
    assert(exceeded == (POTREBY_DAK_USAGE_MEMORY | POTREBY_DAK_USAGE_SURFACE |
                        POTREBY_DAK_USAGE_CPU | POTREBY_DAK_USAGE_WORKERS));
    lease.capabilities |= UINT64_C(1) << 9;
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_ACCESS_DENIED);
    lease = valid_lease();
    lease.tick_rate_hz = 120u;
    assert(potreby_dak_session_guard_init(&guard, &lease) == POTREBY_DAK_SESSION_INVALID_ARGUMENT);
}

int main(void)
{
    test_lease_and_input_replay_guard();
    test_surface_generation_and_budgets();
    test_refresh_and_suspend_revoke();
    test_usage_limits_and_fail_closed_validation();
    puts("POTREBY_DAK_SESSION_V1:PASS");
    return 0;
}
