#include "dak/game/hope_you_rise_bridge.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct HyrFixture {
    DakGameWorld world;
    DakGameWorldConfig config;
    DakGameEntitySlot entities[8];
    DakGameInputEvent inputs[8];
    DakGameEvent events[8];
} HyrFixture;

static void fixture_init(HyrFixture *fixture) {
    memset(fixture, 0, sizeof(*fixture));
    fixture->config.struct_size = (uint32_t)sizeof(fixture->config);
    fixture->config.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    fixture->config.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    fixture->config.tick_rate_hz = 60U;
    fixture->config.max_substeps_per_advance = 8U;
    fixture->config.max_backlog_ticks = 16U;
    fixture->config.max_frame_delta_ns = DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS;
    fixture->config.world_generation = 42U;
    assert(dak_game_world_init(
        &fixture->world, &fixture->config,
        fixture->entities, 8U,
        fixture->inputs, 8U,
        fixture->events, 8U
    ) == DAK_GAME_OK);
}

static DakGameEntity entity_create(HyrFixture *fixture) {
    DakGameEntity entity = {0U, 0U, 0U};
    assert(dak_game_entity_create(&fixture->world, &entity) == DAK_GAME_OK);
    return entity;
}

static void entity_set_render_data(HyrFixture *fixture, DakGameEntity entity,
                                   int32_t x, int32_t y, uint64_t asset_id,
                                   uint32_t tint, int32_t layer) {
    DakGameTransform transform = {
        x, y, 0, DAK_GAME_ENGINE_Q16_ONE, DAK_GAME_ENGINE_Q16_ONE
    };
    DakGameSprite sprite = {asset_id, tint, layer};
    assert(dak_game_entity_set_transform(&fixture->world, entity, &transform) == DAK_GAME_OK);
    assert(dak_game_entity_set_sprite(&fixture->world, entity, &sprite) == DAK_GAME_OK);
}

static DakGameHyrSnapshot make_snapshot(
    DakGameHyrEntity *entities,
    DakGameTransform *transforms,
    uint64_t *resources,
    uint64_t *materials,
    uint32_t *visuals,
    uint32_t *tints,
    int32_t *layers,
    size_t capacity
) {
    DakGameHyrSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.abi_major = DAK_GAME_HYR_BRIDGE_ABI_MAJOR;
    snapshot.abi_minor = DAK_GAME_HYR_BRIDGE_ABI_MINOR;
    snapshot.capacity = capacity;
    snapshot.entities = entities;
    snapshot.transforms = transforms;
    snapshot.resource_ids = resources;
    snapshot.material_ids = materials;
    snapshot.visual_kinds = visuals;
    snapshot.tints_argb = tints;
    snapshot.render_layers = layers;
    return snapshot;
}

static void test_snapshot_exports_sorted_render_soa_without_mutating_world(void) {
    HyrFixture fixture;
    DakGameEntity first;
    DakGameEntity no_sprite;
    DakGameEntity last;
    DakGameHyrEntity out_entities[2];
    DakGameTransform out_transforms[2];
    uint64_t resources[2];
    uint64_t materials[2];
    uint32_t visuals[2];
    uint32_t tints[2];
    int32_t layers[2];
    DakGameHyrSnapshot snapshot = make_snapshot(
        out_entities, out_transforms, resources, materials, visuals,
        tints, layers, 2U
    );
    uint64_t digest_before = 0U;
    uint64_t digest_after = 0U;

    fixture_init(&fixture);
    first = entity_create(&fixture);
    no_sprite = entity_create(&fixture);
    last = entity_create(&fixture);

    entity_set_render_data(&fixture, first, 10, 20, 501U, 0xFF112233U, -2);
    {
        DakGameTransform transform = {30, 40, 0, DAK_GAME_ENGINE_Q16_ONE,
                                      DAK_GAME_ENGINE_Q16_ONE};
        assert(dak_game_entity_set_transform(&fixture.world, no_sprite, &transform) == DAK_GAME_OK);
    }
    entity_set_render_data(&fixture, last, -7, 9, 777U, 0xFFABCDEFU, 4);

    assert(dak_game_world_state_digest(&fixture.world, &digest_before) == DAK_GAME_OK);
    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) == DAK_GAME_OK);
    assert(snapshot.source_world_generation == fixture.world.world_generation);
    assert(snapshot.count == 2U);

    assert(out_entities[0].slot_index == first.index);
    assert(out_entities[0].slot_generation == first.generation);
    assert(out_entities[1].slot_index == last.index);
    assert(out_entities[1].slot_generation == last.generation);
    assert(out_transforms[0].x_q16 == 10 && out_transforms[0].y_q16 == 20);
    assert(out_transforms[1].x_q16 == -7 && out_transforms[1].y_q16 == 9);
    assert(resources[0] == 501U && resources[1] == 777U);
    assert(materials[0] == DAK_GAME_HYR_DEFAULT_MATERIAL_ID);
    assert(materials[1] == DAK_GAME_HYR_DEFAULT_MATERIAL_ID);
    assert(visuals[0] == DAK_GAME_HYR_VISUAL_SPRITE);
    assert(visuals[1] == DAK_GAME_HYR_VISUAL_SPRITE);
    assert(tints[0] == 0xFF112233U && tints[1] == 0xFFABCDEFU);
    assert(layers[0] == -2 && layers[1] == 4);

    assert(dak_game_world_state_digest(&fixture.world, &digest_after) == DAK_GAME_OK);
    assert(digest_before == digest_after);
}

static void test_small_buffer_reports_required_count_without_partial_writes(void) {
    HyrFixture fixture;
    DakGameEntity first;
    DakGameEntity second;
    DakGameHyrEntity out_entities[1];
    DakGameTransform out_transforms[1];
    uint64_t resources[1];
    uint64_t materials[1];
    uint32_t visuals[1];
    uint32_t tints[1];
    int32_t layers[1];
    DakGameHyrSnapshot snapshot = make_snapshot(
        out_entities, out_transforms, resources, materials, visuals,
        tints, layers, 1U
    );

    fixture_init(&fixture);
    first = entity_create(&fixture);
    second = entity_create(&fixture);
    entity_set_render_data(&fixture, first, 1, 2, 10U, 0xFF010203U, 0);
    entity_set_render_data(&fixture, second, 3, 4, 20U, 0xFF040506U, 1);
    memset(out_entities, 0xA5, sizeof(out_entities));
    memset(out_transforms, 0x5A, sizeof(out_transforms));
    resources[0] = UINT64_C(0xAAAAAAAAAAAAAAAA);
    materials[0] = UINT64_C(0xBBBBBBBBBBBBBBBB);
    visuals[0] = 0xCCCCCCCCU;
    tints[0] = 0xDDDDDDDDU;
    layers[0] = INT32_C(0x12345678);

    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) ==
           DAK_GAME_BUFFER_TOO_SMALL);
    assert(snapshot.count == 2U);
    assert(out_entities[0].slot_index == UINT32_C(0xA5A5A5A5));
    assert(resources[0] == UINT64_C(0xAAAAAAAAAAAAAAAA));
    assert(materials[0] == UINT64_C(0xBBBBBBBBBBBBBBBB));
    assert(visuals[0] == 0xCCCCCCCCU);
    assert(tints[0] == 0xDDDDDDDDU);
    assert(layers[0] == INT32_C(0x12345678));
}

static void test_empty_world_needs_no_output_storage(void) {
    HyrFixture fixture;
    DakGameHyrSnapshot snapshot = make_snapshot(
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0U
    );
    fixture_init(&fixture);

    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) == DAK_GAME_OK);
    assert(snapshot.source_world_generation == 42U);
    assert(snapshot.count == 0U);
}

static void test_bridge_rejects_abi_errors_corrupt_components_and_aliases(void) {
    HyrFixture fixture;
    DakGameEntity entity;
    DakGameHyrEntity out_entities[1];
    DakGameTransform out_transforms[1];
    uint64_t resources[1];
    uint64_t materials[1];
    uint32_t visuals[1];
    uint32_t tints[1];
    int32_t layers[1];
    DakGameHyrSnapshot snapshot = make_snapshot(
        out_entities, out_transforms, resources, materials, visuals,
        tints, layers, 1U
    );
    uint64_t shared[1] = {0U};

    fixture_init(&fixture);
    entity = entity_create(&fixture);
    entity_set_render_data(&fixture, entity, 1, 2, 10U, 0xFFFFFFFFU, 0);

    snapshot.abi_major = DAK_GAME_HYR_BRIDGE_ABI_MAJOR + 1U;
    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) ==
           DAK_GAME_ABI_MISMATCH);
    snapshot.abi_major = DAK_GAME_HYR_BRIDGE_ABI_MAJOR;

    snapshot.entities = (DakGameHyrEntity *)shared;
    snapshot.resource_ids = shared;
    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) ==
           DAK_GAME_INVALID_ARGUMENT);
    snapshot.entities = out_entities;
    snapshot.resource_ids = resources;

    fixture.entities[entity.index].component_mask |= UINT32_C(1) << 31U;
    assert(dak_game_world_build_hyr_snapshot(&fixture.world, &snapshot) ==
           DAK_GAME_INVALID_ARGUMENT);
}

int main(void) {
    test_snapshot_exports_sorted_render_soa_without_mutating_world();
    test_small_buffer_reports_required_count_without_partial_writes();
    test_empty_world_needs_no_output_storage();
    test_bridge_rejects_abi_errors_corrupt_components_and_aliases();
    return 0;
}
