#include "aether_power.h"

_Static_assert(sizeof(pl_aether_snapshot) == 64U, "AETHER telemetry ABI must be 64 bytes");
_Static_assert(offsetof(pl_aether_snapshot, power_package_uw) == 24U, "AETHER package power offset mismatch");
_Static_assert(offsetof(pl_aether_snapshot, battery_percent) == 56U, "AETHER battery offset mismatch");
_Static_assert(offsetof(pl_aether_snapshot, online_cpu_count) == 60U, "AETHER CPU count offset mismatch");

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static pl_aether_snapshot make_snapshot(uint32_t flags) {
    pl_aether_snapshot snapshot;
    memset(&snapshot, 0, sizeof snapshot);
    snapshot.abi_version = PL_AETHER_ABI_VERSION;
    snapshot.struct_size = (uint32_t)sizeof snapshot;
    snapshot.sample_monotonic_ns = UINT64_C(987654321);
    snapshot.flags = flags;
    snapshot.battery_percent = 45U;
    snapshot.online_cpu_count = 8U;
    return snapshot;
}

static void test_snapshot_contract(void) {
    pl_aether_snapshot snapshot = make_snapshot(
        PL_AETHER_FLAG_BATTERY_PRESENT |
        PL_AETHER_FLAG_BATTERY_PERCENT_VALID |
        PL_AETHER_FLAG_ON_BATTERY |
        PL_AETHER_FLAG_CPU_COUNT_VALID
    );
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_OK);
    snapshot.battery_percent = 101U;
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_INVALID_SNAPSHOT);
    snapshot = make_snapshot(PL_AETHER_FLAG_AC_ONLINE | PL_AETHER_FLAG_ON_BATTERY);
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_INVALID_SNAPSHOT);
    snapshot = make_snapshot(PL_AETHER_FLAG_ON_BATTERY |
                             PL_AETHER_FLAG_BATTERY_PRESENT |
                             PL_AETHER_FLAG_DISCHARGE_POWER_VALID);
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_INVALID_SNAPSHOT);
    snapshot.valid_metrics = PL_AETHER_METRIC_BATTERY_DISCHARGE;
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_OK);
    snapshot.package_c10_basis_points = 10001U;
    snapshot.valid_metrics |= PL_AETHER_METRIC_PACKAGE_C10;
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_INVALID_SNAPSHOT);
    snapshot = make_snapshot(0U);
    snapshot.abi_version++;
    assert(pl_aether_snapshot_validate(&snapshot) == PL_AETHER_INVALID_ABI);
}

static void test_policy(void) {
    pl_aether_snapshot snapshot = make_snapshot(PL_AETHER_FLAG_ON_BATTERY);
    pl_aether_context context = {
        0U, 1000U, 1000U, 3000U, PL_AETHER_THERMAL_NORMAL
    };
    pl_aether_decision decision;
    assert(pl_aether_policy_evaluate(&snapshot, &context, &decision) == PL_AETHER_OK);
    assert(decision.profile == PL_AETHER_PROFILE_ULTRA_SURVIVAL);
    assert(decision.tier == PL_AETHER_TIER_BACKGROUND_QUANTIZED);
    assert(decision.wake_window_ms == 200U);

    context.flags = PL_AETHER_CONTEXT_AUDIO_ACTIVE;
    assert(pl_aether_policy_evaluate(&snapshot, &context, &decision) == PL_AETHER_OK);
    assert(decision.profile == PL_AETHER_PROFILE_BALANCED);
    assert(decision.wake_window_ms == 16U);
    assert(decision.tier == PL_AETHER_TIER_INTERACTIVE);

    context.flags = 0U;
    context.thermal_state = PL_AETHER_THERMAL_CRITICAL;
    assert(pl_aether_policy_evaluate(&snapshot, &context, &decision) == PL_AETHER_OK);
    assert(decision.profile == PL_AETHER_PROFILE_QUIET);
    assert(decision.tier == PL_AETHER_TIER_BACKGROUND_ACTIVE);

    context.flags = PL_AETHER_CONTEXT_AUDIO_ACTIVE;
    assert(pl_aether_policy_evaluate(&snapshot, &context, &decision) == PL_AETHER_OK);
    assert(decision.profile == PL_AETHER_PROFILE_QUIET);
    assert(decision.tier == PL_AETHER_TIER_INTERACTIVE);
    assert(decision.wake_window_ms == 16U);
    assert((decision.flags & PL_AETHER_DECISION_BATCH_BACKGROUND) == 0U);
}

static void test_thread_placement_argument_guards(void) {
    assert(pl_aether_place_current_thread(0U, 0U, NULL) != 0);
    assert(pl_aether_restore_current_thread(NULL) != 0);
}

int main(void) {
    test_snapshot_contract();
    test_policy();
    test_thread_placement_argument_guards();
    puts("Pytyliki AETHER power tests passed");
    return 0;
}
