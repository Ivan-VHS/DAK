#include <dak/arena.h>
#include <dak/capability.h>
#include <dak/inspector.h>
#include <dak/ring.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_arena(void)
{
    unsigned char backing[64];
    dak_arena_t arena;
    dak_arena_mark_t mark;
    void *p = NULL;

    assert(dak_arena_init(&arena, backing, sizeof(backing)) == DAK_OK);
    assert(dak_arena_alloc(&arena, 8u, 8u, &p) == DAK_OK);
    assert(((uintptr_t)p & 7u) == 0u);
    mark = dak_arena_mark(&arena);
    assert(dak_arena_alloc_zeroed(&arena, 16u, 16u, &p) == DAK_OK);
    assert(((uintptr_t)p & 15u) == 0u);
    for (size_t i = 0u; i < 16u; ++i) assert(((unsigned char *)p)[i] == 0u);
    assert(dak_arena_reset_to(&arena, mark, 1) == DAK_OK);
    assert(dak_arena_remaining(&arena) > 0u);
    assert(dak_arena_alloc(&arena, 100u, 1u, &p) == DAK_ERR_CAPACITY);
    assert(dak_arena_alloc(&arena, 1u, 3u, &p) == DAK_ERR_INVALID);
}

static void test_ring(void)
{
    dak_ring_t ring;
    dak_ring_slot_t slots[4];
    uint32_t in[4] = {10u, 20u, 30u, 40u};
    uint32_t out = 0u;

    assert(dak_ring_init(&ring, slots, 4u, sizeof(uint32_t)) == DAK_OK);
    assert(dak_ring_pop(&ring, &out) == DAK_ERR_EMPTY);
    for (size_t i = 0u; i < 4u; ++i) assert(dak_ring_push(&ring, &in[i]) == DAK_OK);
    assert(dak_ring_push(&ring, &in[0]) == DAK_ERR_FULL);
    assert(dak_ring_count(&ring) == 4u && dak_ring_space(&ring) == 0u);
    for (size_t i = 0u; i < 4u; ++i) {
        assert(dak_ring_pop(&ring, &out) == DAK_OK);
        assert(out == in[i]);
    }
    assert(dak_ring_count(&ring) == 0u);
}

static void test_capabilities(void)
{
    dak_cap_table_t table;
    dak_cap_entry_t entries[2];
    dak_cap_handle_t handle = 0u;
    uint64_t resource = 0u;

    assert(dak_cap_table_init(&table, entries, 2u) == DAK_OK);
    assert(dak_cap_issue(&table, 4u, UINT64_C(0x1234), DAK_CAP_RIGHT_READ,
                         &handle) == DAK_OK);
    assert(dak_cap_check(&table, handle, 4u, DAK_CAP_RIGHT_READ, &resource) == DAK_OK);
    assert(resource == UINT64_C(0x1234));
    assert(dak_cap_check(&table, handle, 4u, DAK_CAP_RIGHT_WRITE, &resource) ==
           DAK_ERR_PERMISSION);
    assert(dak_cap_revoke(&table, handle) == DAK_OK);
    assert(dak_cap_check(&table, handle, 4u, DAK_CAP_RIGHT_READ, &resource) ==
           DAK_ERR_STALE);
}

static void test_inspector(void)
{
    dak_hw_snapshot_t snapshot = {
        10u, 3700u, 400, 300, UINT64_MAX - 1000u, UINT64_MAX, 3u, 1u
    };
    dak_health_report_t report;

    assert(dak_inspect_hardware_readonly(&snapshot, &report) == DAK_OK);
    assert(report.ram_usage_permille == 0u);
    assert((report.warning_flags & DAK_WARN_LOW_BATTERY) != 0u);
    snapshot.free_ram_bytes = 0u;
    assert(dak_inspect_hardware_readonly(&snapshot, &report) == DAK_OK);
    assert(report.ram_usage_permille == 1000u);
    assert((report.warning_flags & DAK_WARN_HIGH_RAM) != 0u);
    snapshot.radio_isolated = 2u;
    assert(dak_inspect_hardware_readonly(&snapshot, &report) == DAK_ERR_RANGE);
}

int main(void)
{
    test_arena();
    test_ring();
    test_capabilities();
    test_inspector();
    puts("DAK mobile kernel core: all tests passed");
    return 0;
}
