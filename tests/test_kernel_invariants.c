#include "invariants.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_accounting_and_monotonic_clock(void) {
    CHECK(DAK_kernel_memory_accounting_valid(100u, 60u, 20u, 20u));
    CHECK(!DAK_kernel_memory_accounting_valid(100u, 60u, 20u, 19u));
    CHECK(!DAK_kernel_memory_accounting_valid(UINT64_MAX, UINT64_MAX, 1u, 0u));
    CHECK(!DAK_kernel_memory_accounting_valid(0u, 0u, 0u, 0u));
    CHECK(DAK_kernel_monotonic_step_valid(10u, 10u));
    CHECK(DAK_kernel_monotonic_step_valid(10u, 11u));
    CHECK(!DAK_kernel_monotonic_step_valid(11u, 10u));
    return 1;
}

static int test_resource_bounds_and_alignment(void) {
    CHECK(DAK_kernel_signed_resource_valid(0, 100u));
    CHECK(DAK_kernel_signed_resource_valid(100, 100u));
    CHECK(!DAK_kernel_signed_resource_valid(-1, 100u));
    CHECK(!DAK_kernel_signed_resource_valid(101, 100u));
    CHECK(DAK_kernel_percent_valid(0u));
    CHECK(DAK_kernel_percent_valid(100u));
    CHECK(!DAK_kernel_percent_valid(101u));
    CHECK(DAK_kernel_ratio_valid(4u, 5u));
    CHECK(!DAK_kernel_ratio_valid(6u, 5u));
    CHECK(!DAK_kernel_ratio_valid(0u, 0u));
    CHECK(DAK_kernel_queue_fits(8u, 8u));
    CHECK(!DAK_kernel_queue_fits(9u, 8u));
    CHECK(!DAK_kernel_queue_fits(0u, 0u));
    CHECK(DAK_kernel_aligned_range_valid(0x1000u, 0x2000u, 0x5000u, 0x1000u));
    CHECK(!DAK_kernel_aligned_range_valid(0x1001u, 0x2000u, 0x5000u, 0x1000u));
    CHECK(!DAK_kernel_aligned_range_valid(0x1000u, 0x5000u, 0x5000u, 0x1000u));
    CHECK(!DAK_kernel_aligned_range_valid(0x1000u, 0x1000u, 0x5000u, 3u));
    CHECK(DAK_kernel_slice_valid(100u, 90u, 10u));
    CHECK(!DAK_kernel_slice_valid(100u, 90u, 11u));
    CHECK(!DAK_kernel_slice_valid(100u, 101u, 0u));
    return 1;
}

static int test_half_open_range_overlap(void) {
    CHECK(DAK_kernel_ranges_overlap(0x1000u, 0x2000u, 0x2000u, 0x1000u) == 1);
    CHECK(DAK_kernel_ranges_overlap(0x1000u, 0x1000u, 0x2000u, 0x1000u) == 0);
    CHECK(DAK_kernel_ranges_overlap(0x1000u, 0x2000u, 0x1000u, 0x2000u) == 1);
    CHECK(DAK_kernel_ranges_overlap(0x1000u, 0x1000u, 0x4000u, 0x1000u) == 0);
    CHECK(DAK_kernel_ranges_overlap(UINT64_MAX - 3u, 8u, 0u, 1u) == -1);
    CHECK(DAK_kernel_ranges_overlap(0u, 1u, UINT64_MAX - 3u, 8u) == -1);
    CHECK(DAK_kernel_ranges_overlap(0u, 0u, 0x1000u, 0x1000u) == -1);
    return 1;
}

static int test_wait_graph_and_retry_budget(void) {
    const DAK_kernel_wait_edge acyclic[] = {{0u, 1u}, {1u, 2u}, {0u, 3u}};
    const DAK_kernel_wait_edge cyclic[] = {{0u, 1u}, {1u, 2u}, {2u, 0u}};
    const DAK_kernel_wait_edge self_cycle[] = {{1u, 1u}};
    const DAK_kernel_wait_edge invalid[] = {{0u, 4u}};

    CHECK(DAK_kernel_wait_graph_acyclic(4u, acyclic, 3u));
    CHECK(!DAK_kernel_wait_graph_acyclic(3u, cyclic, 3u));
    CHECK(!DAK_kernel_wait_graph_acyclic(2u, self_cycle, 1u));
    CHECK(!DAK_kernel_wait_graph_acyclic(4u, invalid, 1u));
    CHECK(DAK_kernel_wait_graph_acyclic(0u, NULL, 0u));
    CHECK(!DAK_kernel_wait_graph_acyclic(65u, NULL, 0u));
    CHECK(!DAK_kernel_wait_graph_acyclic(2u, NULL, 1u));
    CHECK(DAK_kernel_retry_allowed(0u, 3u));
    CHECK(DAK_kernel_retry_allowed(2u, 3u));
    CHECK(!DAK_kernel_retry_allowed(3u, 3u));
    CHECK(!DAK_kernel_retry_allowed(0u, 0u));
    CHECK(DAK_kernel_frequency_slew_valid(100u, 110u, 10u));
    CHECK(!DAK_kernel_frequency_slew_valid(100u, 111u, 10u));
    return 1;
}

static int test_interrupt_security_and_identifiers(void) {
    const uint64_t ids[] = {7u, 11u, 19u};
    CHECK(DAK_kernel_interrupt_may_block(0, 1));
    CHECK(DAK_kernel_interrupt_may_block(1, 0));
    CHECK(!DAK_kernel_interrupt_may_block(1, 1));
    CHECK(!DAK_kernel_interrupt_may_block(2, 0));
    CHECK(DAK_kernel_rights_subset(0x03u, 0x07u));
    CHECK(!DAK_kernel_rights_subset(0x08u, 0x07u));
    CHECK(DAK_kernel_user_range_valid(0x1000u, 0x1000u, 0x8000u));
    CHECK(!DAK_kernel_user_range_valid(0x7000u, 0x2000u, 0x8000u));
    CHECK(!DAK_kernel_user_range_valid(0u, 1u, 0x8000u));
    CHECK(DAK_kernel_id_unique(23u, ids, 3u));
    CHECK(!DAK_kernel_id_unique(11u, ids, 3u));
    CHECK(!DAK_kernel_id_unique(0u, ids, 3u));
    CHECK(!DAK_kernel_id_unique(23u, NULL, 1u));
    CHECK(DAK_kernel_cacheline_separated(0x1000u, 0x1040u, 64u));
    CHECK(!DAK_kernel_cacheline_separated(0x1000u, 0x103fu, 64u));
    CHECK(!DAK_kernel_cacheline_separated(0x1000u, 0x2000u, 48u));
    return 1;
}

static int test_idempotent_transition_and_watchdog(void) {
    uint32_t state = 1u;
    CHECK(DAK_kernel_apply_transition(&state, 1u, 2u) ==
        DAK_KERNEL_TRANSITION_APPLIED);
    CHECK(state == 2u);
    CHECK(DAK_kernel_apply_transition(&state, 1u, 2u) ==
        DAK_KERNEL_TRANSITION_ALREADY_APPLIED);
    CHECK(state == 2u);
    CHECK(DAK_kernel_apply_transition(&state, 1u, 3u) ==
        DAK_KERNEL_TRANSITION_INVALID);
    CHECK(DAK_kernel_apply_transition(NULL, 1u, 2u) ==
        DAK_KERNEL_TRANSITION_INVALID);

    CHECK(DAK_kernel_watchdog_decide(100u, 110u, 20u, 0u, 3u) ==
        DAK_KERNEL_WATCHDOG_HEALTHY);
    CHECK(DAK_kernel_watchdog_decide(100u, 120u, 20u, 0u, 3u) ==
        DAK_KERNEL_WATCHDOG_RESTART);
    CHECK(DAK_kernel_watchdog_decide(100u, 120u, 20u, 3u, 3u) ==
        DAK_KERNEL_WATCHDOG_ISOLATE);
    CHECK(DAK_kernel_watchdog_decide(120u, 100u, 20u, 0u, 3u) ==
        DAK_KERNEL_WATCHDOG_CLOCK_ERROR);
    CHECK(DAK_kernel_watchdog_decide(100u, 120u, 0u, 0u, 3u) ==
        DAK_KERNEL_WATCHDOG_CLOCK_ERROR);
    return 1;
}

static int test_smoothing_and_integrity(void) {
    uint64_t average = 0u;
    const char sample[] = "123456789";

    CHECK(DAK_kernel_average_step(100u, 0u, 10u, &average));
    CHECK(average == 90u);
    CHECK(DAK_kernel_average_step(90u, 100u, 10u, &average));
    CHECK(average == 91u);
    CHECK(!DAK_kernel_average_step(1u, 2u, 0u, &average));
    CHECK(!DAK_kernel_average_step(1u, 2u, 1u, NULL));
    CHECK(DAK_kernel_crc32(sample, strlen(sample)) == 0xcbf43926u);
    CHECK(DAK_kernel_crc32(NULL, 0u) == 0u);
    CHECK(DAK_kernel_crc32(NULL, 1u) == 0u);
    return 1;
}
static int test_crash_record_integrity(void) {
    duckos_kernel_crash_record record;
    (void)memset(&record, 0, sizeof record);
    record.cpu_id = 2u;
    record.reason_code = 0x1001u;
    record.flags = 0x05u;
    record.sequence = 17u;
    record.timestamp_ticks = 123456u;
    record.instruction_pointer = UINT64_C(0xffffffff80001000);
    record.stack_pointer = UINT64_C(0xffff900000001000);
    record.fault_address = UINT64_C(0x0000000012345000);

    CHECK(duckos_kernel_crash_record_seal(&record));
    CHECK(record.magic == DUCKOS_KERNEL_CRASH_MAGIC);
    CHECK(record.version == DUCKOS_KERNEL_CRASH_VERSION);
    CHECK(duckos_kernel_crash_record_valid(&record));

    duckos_kernel_crash_record corrupted = record;
    corrupted.fault_address ^= UINT64_C(0x1000);
    CHECK(!duckos_kernel_crash_record_valid(&corrupted));

    corrupted = record;
    corrupted.cpu_id = (uint16_t)DUCKOS_KERNEL_MAX_CRASH_CPUS;
    CHECK(!duckos_kernel_crash_record_valid(&corrupted));
    CHECK(!duckos_kernel_crash_record_seal(&corrupted));

    corrupted = record;
    corrupted.reason_code = 0u;
    CHECK(!duckos_kernel_crash_record_seal(&corrupted));
    CHECK(!duckos_kernel_crash_record_seal(NULL));
    CHECK(!duckos_kernel_crash_record_valid(NULL));
    return 1;
}


int main(void) {
    if (!test_accounting_and_monotonic_clock() ||
        !test_resource_bounds_and_alignment() ||
        !test_half_open_range_overlap() ||
        !test_wait_graph_and_retry_budget() ||
        !test_interrupt_security_and_identifiers() ||
        !test_idempotent_transition_and_watchdog() ||
        !test_smoothing_and_integrity() ||
        !test_crash_record_integrity()) {
        return 1;
    }
    puts("DAK kernel invariant tests passed");
    return 0;
}
