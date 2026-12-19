#include "dak/game/ecs.h"
#include "dak/game/assets.h"
#include "dak/game/render_graph.h"
#include "dak/game/replay.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void test_render_graph_compiles_deterministically(void) {
    const DakGameRenderPass passes[5] = {
        {3u, 1u, {2u}},
        {2u, 1u, {1u}},
        {1u, 0u, {0u}},
        {4u, 0u, {0u}},
        {5u, 2u, {3u, 4u}}
    };
    uint32_t order[5] = {0u, 0u, 0u, 0u, 0u};
    size_t required = 0u;
    const uint32_t expected[5] = {1u, 2u, 3u, 4u, 5u};

    assert(dak_game_render_graph_compile(passes, 5u, order, 5u, &required) ==
           DAK_GAME_RENDER_GRAPH_OK);
    assert(required == 5u);
    assert(memcmp(order, expected, sizeof(expected)) == 0);
}

static void test_render_graph_rejects_cycles_and_partial_writes(void) {
    const DakGameRenderPass cycle[2] = {
        {1u, 1u, {2u}},
        {2u, 1u, {1u}}
    };
    const DakGameRenderPass valid[2] = {
        {1u, 0u, {0u}},
        {2u, 1u, {1u}}
    };
    uint32_t order[2] = {0xA5A5A5A5u, 0x5A5A5A5Au};
    const uint32_t before[2] = {order[0], order[1]};
    size_t required = 0u;

    assert(dak_game_render_graph_compile(cycle, 2u, order, 2u, &required) ==
           DAK_GAME_RENDER_GRAPH_CYCLE);
    assert(required == 0u);
    assert(memcmp(order, before, sizeof(before)) == 0);

    assert(dak_game_render_graph_compile(valid, 2u, order, 1u, &required) ==
           DAK_GAME_RENDER_GRAPH_BUFFER_TOO_SMALL);
    assert(required == 2u);
    assert(memcmp(order, before, sizeof(before)) == 0);
}

static void test_render_graph_rejects_unknown_and_duplicate_dependencies(void) {
    const DakGameRenderPass unknown[1] = {{1u, 1u, {2u}}};
    const DakGameRenderPass duplicate[2] = {
        {1u, 0u, {0u}},
        {2u, 2u, {1u, 1u}}
    };
    uint32_t order[2] = {0u, 0u};
    size_t required = 0u;
    assert(dak_game_render_graph_compile(unknown, 1u, order, 1u, &required) ==
           DAK_GAME_RENDER_GRAPH_UNKNOWN_DEPENDENCY);
    assert(dak_game_render_graph_compile(duplicate, 2u, order, 2u, &required) ==
           DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT);
}

static void test_asset_load_lifecycle_and_generation_handles(void) {
    DakGameAssetRegistry registry;
    DakGameAssetSlot slots[2];
    DakGameAssetDescriptor descriptor = {77u, 1u, 2u, 0u};
    DakGameAssetHandle handle;
    DakGameAssetHandle stale;
    DakGameAssetInfo info;
    uint64_t request = 0u;

    assert(dak_game_asset_registry_init(&registry, slots, 2u) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_register(&registry, &descriptor, &handle) == DAK_GAME_ASSET_OK);
    stale = handle;
    assert(dak_game_asset_request(&registry, handle, &request) == DAK_GAME_ASSET_OK);
    assert(request == 1u);
    assert(dak_game_asset_complete(&registry, handle, request, 4096u,
                                   UINT64_C(0x12345678)) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_acquire(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_inspect(&registry, handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.state == DAK_GAME_ASSET_READY && info.reference_count == 1u);
    assert(info.byte_size == 4096u && info.version == 1u);

    assert(dak_game_asset_unregister(&registry, handle) == DAK_GAME_ASSET_BACKPRESSURE);
    assert(dak_game_asset_release_reference(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_unregister(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_inspect(&registry, stale, &info) == DAK_GAME_ASSET_STALE_HANDLE);
}

static void test_asset_hot_reload_is_staged_and_atomic(void) {
    DakGameAssetRegistry registry;
    DakGameAssetSlot slots[1];
    DakGameAssetDescriptor descriptor = {88u, 1u, 3u, 0u};
    DakGameAssetHandle handle;
    DakGameAssetInfo info;
    uint64_t initial_request = 0u;
    uint64_t reload_request = 0u;

    assert(dak_game_asset_registry_init(&registry, slots, 1u) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_register(&registry, &descriptor, &handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_request(&registry, handle, &initial_request) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_complete(&registry, handle, initial_request, 100u, 1000u) ==
           DAK_GAME_ASSET_OK);

    assert(dak_game_asset_reload_begin(&registry, handle, 2u, &reload_request) ==
           DAK_GAME_ASSET_OK);
    assert(dak_game_asset_reload_fail(&registry, handle, reload_request) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_reload_abort(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_inspect(&registry, handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.version == 1u && info.byte_size == 100u && info.content_hash == 1000u);

    assert(dak_game_asset_reload_begin(&registry, handle, 3u, &reload_request) ==
           DAK_GAME_ASSET_OK);
    assert(dak_game_asset_reload_complete(&registry, handle, reload_request, 200u, 2000u) ==
           DAK_GAME_ASSET_OK);
    assert(dak_game_asset_inspect(&registry, handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.version == 1u && info.byte_size == 100u);
    assert(info.reload_state == DAK_GAME_ASSET_RELOAD_STAGED);
    assert(dak_game_asset_acquire(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_reload_commit(&registry, handle) == DAK_GAME_ASSET_BACKPRESSURE);
    assert(dak_game_asset_inspect(&registry, handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.version == 1u && info.byte_size == 100u);
    assert(dak_game_asset_release_reference(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_reload_commit(&registry, handle) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_inspect(&registry, handle, &info) == DAK_GAME_ASSET_OK);
    assert(info.version == 3u && info.byte_size == 200u && info.content_hash == 2000u);
}

typedef struct {
    uint64_t applied;
    uint64_t fail_on_sequence;
} ReplayFixture;

static int replay_apply(void *user_data, const DakGameReplayRecord *record) {
    ReplayFixture *fixture = (ReplayFixture *)user_data;
    if (record->sequence == fixture->fail_on_sequence) return 0;
    fixture->applied += record->command_code;
    return 1;
}

static void test_replay_validation_precedes_state_application(void) {
    DakGameReplayJournal journal;
    DakGameReplayRecord records[4];
    DakGameReplayReport report;
    const uint8_t payload[2] = {0x12u, 0x34u};
    ReplayFixture fixture = {0u, 0u};

    assert(dak_game_replay_journal_init(&journal, records, 4u) == DAK_GAME_REPLAY_OK);
    assert(dak_game_replay_append(&journal, 1u, 0u, 10u, 0u, 0u,
                                  payload, 2u) == DAK_GAME_REPLAY_OK);
    assert(dak_game_replay_append(&journal, 2u, 1u, 20u, 99u, 1u,
                                  NULL, 0u) == DAK_GAME_REPLAY_OK);
    assert(dak_game_replay_validate(&journal, &report) == DAK_GAME_REPLAY_OK);
    assert(report.validated_records == 2u && report.final_sequence == 2u);
    assert(dak_game_replay_apply(&journal, replay_apply, &fixture, &report) ==
           DAK_GAME_REPLAY_OK);
    assert(report.applied_records == 2u && fixture.applied == 30u);

    records[1].payload[0] ^= 0xFFu;
    fixture.applied = 0u;
    assert(dak_game_replay_apply(&journal, replay_apply, &fixture, &report) ==
           DAK_GAME_REPLAY_CHECKSUM_MISMATCH);
    assert(fixture.applied == 0u);
}

static void test_replay_sequence_capacity_and_callback_failure(void) {
    DakGameReplayJournal journal;
    DakGameReplayRecord records[1];
    DakGameReplayReport report;
    ReplayFixture fixture = {0u, 1u};

    assert(dak_game_replay_journal_init(&journal, records, 1u) == DAK_GAME_REPLAY_OK);
    assert(dak_game_replay_append(&journal, 2u, 0u, 1u, 0u, 0u,
                                  NULL, 0u) == DAK_GAME_REPLAY_SEQUENCE_ERROR);
    assert(dak_game_replay_append(&journal, 1u, 3u, 1u, 0u, 0u,
                                  NULL, 0u) == DAK_GAME_REPLAY_OK);
    assert(dak_game_replay_append(&journal, 2u, 2u, 1u, 0u, 0u,
                                  NULL, 0u) == DAK_GAME_REPLAY_CAPACITY_EXCEEDED);
    assert(dak_game_replay_apply(&journal, replay_apply, &fixture, &report) ==
           DAK_GAME_REPLAY_CALLBACK_FAILED);
    assert(report.validated_records == 1u && report.applied_records == 0u);
}


static void test_ecs_registry_archetypes_and_stable_queries(void) {
    typedef struct { int32_t x; int32_t y; } Position;
    typedef struct { uint32_t value; } Health;
    DakGameEcs ecs;
    DakGameEcsComponentType components[4];
    DakGameEcsEntitySlot entity_slots[8];
    DakGameEcsArchetype archetypes[8];
    uint32_t archetype_rows[64];
    _Alignas(8) unsigned char position_storage[8u * sizeof(Position)];
    _Alignas(8) unsigned char health_storage[8u * sizeof(Health)];
    uint32_t position_id = UINT32_MAX;
    uint32_t health_id = UINT32_MAX;
    DakGameEcsEntity first;
    DakGameEcsEntity second;
    DakGameEcsEntity replacement;
    DakGameEcsEntity result[4];
    DakGameEcsEntity untouched[2] = {{77u, 77u}, {88u, 88u}};
    size_t required = 0u;
    Position value = {12, -4};
    Position output = {0, 0};
    Health health = {100u};
    memset(&ecs, 0, sizeof(ecs));

    assert(dak_game_ecs_init(&ecs, components, 4u, entity_slots, 8u,
                             archetypes, 8u, archetype_rows, 64u) ==
           DAK_GAME_ECS_OK);
    assert(dak_game_ecs_register_component(&ecs, sizeof(Position), _Alignof(Position),
                                           position_storage, sizeof(position_storage),
                                           &position_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_register_component(&ecs, sizeof(Health), _Alignof(Health),
                                           health_storage, sizeof(health_storage),
                                           &health_id) == DAK_GAME_ECS_OK);
    assert(position_id == 0u && health_id == 1u);

    assert(dak_game_ecs_entity_create(&ecs, &first) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_entity_create(&ecs, &second) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_add(&ecs, first, position_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_add(&ecs, first, health_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_add(&ecs, first, position_id) ==
           DAK_GAME_ECS_COMPONENT_PRESENT);
    assert(dak_game_ecs_component_add(&ecs, second, position_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_archetype_count(&ecs) == 3u);

    assert(dak_game_ecs_component_write(&ecs, first, position_id,
                                        &value, sizeof(value)) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_write(&ecs, first, health_id,
                                        &health, sizeof(health)) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_read(&ecs, first, position_id,
                                       &output, sizeof(output)) == DAK_GAME_ECS_OK);
    assert(output.x == 12 && output.y == -4);

    assert(dak_game_ecs_query(&ecs, UINT32_C(1) << position_id, 0u,
                              result, 4u, &required) == DAK_GAME_ECS_OK);
    assert(required == 2u);
    assert(result[0].index == first.index && result[1].index == second.index);

    assert(dak_game_ecs_query(&ecs, UINT32_C(1) << position_id,
                              UINT32_C(1) << health_id,
                              result, 4u, &required) == DAK_GAME_ECS_OK);
    assert(required == 1u && result[0].index == second.index);

    assert(dak_game_ecs_query(&ecs, UINT32_C(1) << position_id, 0u,
                              untouched, 1u, &required) ==
           DAK_GAME_ECS_BUFFER_TOO_SMALL);
    assert(required == 2u);
    assert(untouched[0].index == 77u && untouched[1].index == 88u);

    assert(dak_game_ecs_component_remove(&ecs, first, health_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_query(&ecs, UINT32_C(1) << position_id,
                              UINT32_C(1) << health_id,
                              result, 4u, &required) == DAK_GAME_ECS_OK);
    assert(required == 2u);

    assert(dak_game_ecs_entity_destroy(&ecs, first) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_read(&ecs, first, position_id,
                                       &output, sizeof(output)) == DAK_GAME_ECS_STALE_HANDLE);
    assert(dak_game_ecs_entity_create(&ecs, &replacement) == DAK_GAME_ECS_OK);
    assert(replacement.index == first.index);
    assert(replacement.generation == first.generation + 1u);
}

int main(void) {
    test_ecs_registry_archetypes_and_stable_queries();
    test_render_graph_compiles_deterministically();
    test_render_graph_rejects_cycles_and_partial_writes();
    test_render_graph_rejects_unknown_and_duplicate_dependencies();
    test_asset_load_lifecycle_and_generation_handles();
    test_asset_hot_reload_is_staged_and_atomic();
    test_replay_validation_precedes_state_application();
    test_replay_sequence_capacity_and_callback_failure();
    return 0;
}
