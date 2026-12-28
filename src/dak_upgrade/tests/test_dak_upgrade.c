#include "dak_upgrade.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int heartbeat(void *user_data, uint64_t tick)
{
    uint64_t *count = (uint64_t *)user_data;
    (void)tick;
    ++(*count);
    return 0;
}

static int test_crc32c(void)
{
    static const char sample[] = "123456789";
    CHECK(dak_rb_crc32c(sample, sizeof(sample) - 1u) == UINT32_C(0xe3069283));
    CHECK(dak_rb_crc32c(NULL, 0u) == 0u);
    CHECK(dak_rb_crc32c(NULL, 1u) == 0u);
    return 1;
}

static int test_upgrade_and_rollback(void)
{
    DakUpgradeCtx context;
    uint64_t restored = UINT64_MAX;

    CHECK(dak_upgrade_init(&context, 1u) == DAK_UPGRADE_OK);
    CHECK(dak_rb_verify(&context.rollback) == DAK_RB_OK);
    CHECK(dak_rb_undo_last(&context.rollback, &restored) == DAK_RB_EMPTY);
    CHECK(dak_upgrade_switch_epoch(&context, 2u) == DAK_UPGRADE_OK);
    CHECK(context.active_epoch == 2u);
    CHECK(context.rollback.head_seq == 1u);
    CHECK(dak_upgrade_switch_epoch(&context, 4u) == DAK_UPGRADE_BAD_TRANSITION);
    CHECK(context.active_epoch == 2u);
    CHECK(dak_upgrade_switch_epoch(&context, 3u) == DAK_UPGRADE_OK);
    CHECK(context.rollback.head_seq == 2u);
    CHECK(dak_rb_verify(&context.rollback) == DAK_RB_OK);

    CHECK(dak_rb_undo_last(&context.rollback, &restored) == DAK_RB_OK);
    context.active_epoch = restored;
    CHECK(context.active_epoch == 2u);
    CHECK(context.rollback.head_seq == 1u);
    CHECK(dak_rb_verify(&context.rollback) == DAK_RB_OK);

    /* Sequence numbers are never reused after an undo. */
    CHECK(dak_upgrade_switch_epoch(&context, 3u) == DAK_UPGRADE_OK);
    CHECK(context.rollback.head_seq == 3u);
    CHECK(dak_rb_verify(&context.rollback) == DAK_RB_OK);

    context.rollback.entries[0].crc32c ^= UINT32_C(1);
    CHECK(dak_rb_verify(&context.rollback) == DAK_RB_CORRUPT);
    restored = context.active_epoch;
    CHECK(dak_rb_undo_last(&context.rollback, &restored) == DAK_RB_CORRUPT);
    CHECK(context.active_epoch == 3u);
    return 1;
}

static int test_rollback_capacity_and_epoch_limits(void)
{
    DakRbLog log;
    uint64_t epoch;

    CHECK(dak_rb_init(&log, 0u) == DAK_RB_OK);
    for (uint64_t next = 1u; next <= DAK_RB_CAPACITY; ++next) {
        CHECK(dak_rb_commit_epoch(&log, next) == DAK_RB_OK);
    }
    CHECK(dak_rb_commit_epoch(&log, DAK_RB_CAPACITY + 1u) == DAK_RB_FULL);
    CHECK(dak_rb_verify(&log) == DAK_RB_OK);
    for (size_t count = 0u; count < DAK_RB_CAPACITY; ++count) {
        CHECK(dak_rb_undo_last(&log, &epoch) == DAK_RB_OK);
    }
    CHECK(log.count == 0u);
    CHECK(log.current_epoch == 0u);
    CHECK(log.head_seq == 0u);
    CHECK(dak_rb_verify(&log) == DAK_RB_OK);

    CHECK(dak_rb_init(&log, UINT64_MAX) == DAK_RB_OK);
    CHECK(dak_rb_commit_epoch(&log, 0u) == DAK_RB_BAD_EPOCH);
    return 1;
}

static int test_scheduler(void)
{
    DakScheduler scheduler;
    DakTask task;
    uint64_t calls = 0u;

    dak_sched_init(&scheduler);
    (void)memset(&task, 0, sizeof(task));
    (void)memcpy(task.name, "heartbeat", sizeof("heartbeat"));
    task.fn = heartbeat;
    task.user_data = &calls;
    task.period_ticks = 1u;
    task.budget_us = 200u;
    task.critical = 1u;
    task.enabled = 1u;

    CHECK(dak_sched_add(&scheduler, task) == DAK_SCHED_OK);
    CHECK(dak_sched_add(&scheduler, task) == DAK_SCHED_DUPLICATE);
    CHECK(dak_sched_step(&scheduler, 1u) == DAK_SCHED_OK);
    CHECK(dak_sched_step(&scheduler, 3u) == DAK_SCHED_OK);
    CHECK(calls == 2u);
    CHECK(scheduler.tasks[0].run_count == 2u);
    CHECK(scheduler.coalesced_ticks == 2u);
    CHECK(dak_sched_step(&scheduler, 0u) == DAK_SCHED_INVALID_ARGUMENT);
    return 1;
}

static int test_guard_and_surface(void)
{
    _Alignas(8) uint32_t pixels[8u * 10u] = {0u};
    DakGuardStats stats = {0};
    DakSurface surface = {pixels, 8u, 8u, 10u};

    CHECK(dak_guard_check_span(pixels, sizeof(pixels), 4u,
        sizeof(pixels), &stats) == DAK_GUARD_OK);
    CHECK(dak_guard_check_span((const uint8_t *)pixels + 1u, 8u, 4u,
        sizeof(pixels), &stats) == DAK_GUARD_BAD_ALIGNMENT);
    CHECK(dak_guard_check_span(pixels, sizeof(pixels) + 1u, 4u,
        sizeof(pixels), &stats) == DAK_GUARD_OUT_OF_BOUNDS);
    CHECK(stats.checked_regions == 3u);
    CHECK(stats.accepted_regions == 1u);
    CHECK(stats.rejected_regions == 2u);

    for (size_t index = 0u; index < sizeof(pixels) / sizeof(pixels[0]); ++index) {
        pixels[index] = UINT32_C(0x12345678);
    }
    CHECK(dak_surf_clear(&surface, DAK_COL_BLACK) == DAK_SURFACE_OK);
    CHECK(pixels[0] == DAK_COL_BLACK);
    CHECK(pixels[8] == UINT32_C(0x12345678)); /* Row padding is untouched. */
    CHECK(dak_surf_frame_2px(&surface, 1, 1, 6u, 6u,
        DAK_COL_WHITE, DAK_COL_YELLOW) == DAK_SURFACE_OK);
    CHECK(pixels[1u * 10u + 1u] == DAK_COL_YELLOW);
    CHECK(pixels[3u * 10u + 3u] == DAK_COL_WHITE);
    CHECK(pixels[6u * 10u + 6u] == DAK_COL_YELLOW);
    CHECK(dak_surf_frame_2px(&surface, -2, -2, 4u, 4u,
        DAK_COL_WHITE, DAK_COL_YELLOW) == DAK_SURFACE_OK);
    CHECK(dak_surf_frame_2px(&surface, 0, 0, 0u, 4u,
        DAK_COL_WHITE, DAK_COL_YELLOW) == DAK_SURFACE_INVALID_GEOMETRY);

    surface.stride = 7u;
    CHECK(dak_surf_validate(&surface) == DAK_SURFACE_INVALID_GEOMETRY);
    return 1;
}

int main(void)
{
    if (!test_crc32c() ||
        !test_upgrade_and_rollback() ||
        !test_rollback_capacity_and_epoch_limits() ||
        !test_scheduler() ||
        !test_guard_and_surface()) {
        return 1;
    }
    puts("DAK upgrade harness contracts: PASS");
    return 0;
}
