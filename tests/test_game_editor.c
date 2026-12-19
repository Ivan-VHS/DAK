#include "dak/game/editor.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <string.h>

static DakGameSceneTransform2D editor_transform(int32_t x, int32_t y) {
    DakGameSceneTransform2D value = {
        x, y, DAK_GAME_SCENE_Q16_ONE, DAK_GAME_SCENE_Q16_ONE
    };
    return value;
}

static void test_editor_selection_and_scene_inspection(void) {
    DakGameSceneGraph scene;
    DakGameSceneNode nodes[4];
    DakGameSceneTransform2D root_local = editor_transform(0, 0);
    DakGameSceneTransform2D child_local = editor_transform(2 * DAK_GAME_SCENE_Q16_ONE,
                                                           3 * DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneNodeHandle root;
    DakGameSceneNodeHandle child;
    DakGameSceneNodeHandle selection[4];
    DakGameEditorTransformEdit history[4];
    DakGameEditorSession editor;
    DakGameEditorSceneInfo info;
    DakGameSceneNodeHandle selected[2];
    size_t count = 0u;

    assert(dak_game_scene_init(&scene, nodes, 4u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&scene, NULL, &root_local, &root) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&scene, &root, &child_local, &child) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_editor_init(&editor, &scene, NULL, NULL,
                                selection, 4u, history, 4u) == DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_select(&editor, &child, 1u) == DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_copy_selection(&editor, selected, 2u, &count) ==
           DAK_GAME_EDITOR_OK);
    assert(count == 1u && selected[0].index == child.index);
    assert(dak_game_editor_inspect_scene_node(&editor, child, &info) ==
           DAK_GAME_EDITOR_OK);
    assert(info.has_parent == 1u && info.parent.index == root.index);
    assert(info.local.x_q16 == child_local.x_q16);
    assert(info.world.x_q16 == child_local.x_q16);

    {
        const DakGameSceneNodeHandle duplicate[2] = {child, child};
        assert(dak_game_editor_select(&editor, duplicate, 2u) ==
               DAK_GAME_EDITOR_DUPLICATE_SELECTION);
    }
    assert(dak_game_editor_copy_selection(&editor, selected, 2u, &count) ==
           DAK_GAME_EDITOR_OK);
    assert(count == 1u && selected[0].index == child.index);
    assert(dak_game_editor_clear_selection(&editor) == DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_copy_selection(&editor, selected, 2u, &count) ==
           DAK_GAME_EDITOR_OK && count == 0u);
}

static void test_editor_transform_undo_redo_and_branching_history(void) {
    DakGameSceneGraph scene;
    DakGameSceneNode nodes[2];
    const DakGameSceneTransform2D initial = editor_transform(0, 0);
    const DakGameSceneTransform2D first = editor_transform(1 * DAK_GAME_SCENE_Q16_ONE, 0);
    const DakGameSceneTransform2D second = editor_transform(2 * DAK_GAME_SCENE_Q16_ONE, 0);
    const DakGameSceneTransform2D branch = editor_transform(3 * DAK_GAME_SCENE_Q16_ONE, 0);
    DakGameSceneNodeHandle node;
    DakGameSceneTransform2D world;
    DakGameSceneNodeHandle selection[2];
    DakGameEditorTransformEdit history[3];
    DakGameEditorSession editor;

    assert(dak_game_scene_init(&scene, nodes, 2u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&scene, NULL, &initial, &node) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_editor_init(&editor, &scene, NULL, NULL,
                                selection, 2u, history, 3u) == DAK_GAME_EDITOR_OK);

    assert(dak_game_editor_set_local_transform(&editor, node, &first) ==
           DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_set_local_transform(&editor, node, &second) ==
           DAK_GAME_EDITOR_OK);
    assert(dak_game_scene_node_get_world(&scene, node, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == second.x_q16);

    assert(dak_game_editor_undo(&editor) == DAK_GAME_EDITOR_OK);
    assert(dak_game_scene_node_get_world(&scene, node, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == first.x_q16);
    assert(dak_game_editor_undo(&editor) == DAK_GAME_EDITOR_OK);
    assert(dak_game_scene_node_get_world(&scene, node, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == initial.x_q16);
    assert(dak_game_editor_undo(&editor) == DAK_GAME_EDITOR_NO_HISTORY);

    assert(dak_game_editor_redo(&editor) == DAK_GAME_EDITOR_OK);
    assert(dak_game_scene_node_get_world(&scene, node, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == first.x_q16);
    assert(dak_game_editor_set_local_transform(&editor, node, &branch) ==
           DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_redo(&editor) == DAK_GAME_EDITOR_NO_HISTORY);
    assert(dak_game_scene_node_get_world(&scene, node, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == branch.x_q16);

    assert(dak_game_editor_set_local_transform(&editor, node, &first) ==
           DAK_GAME_EDITOR_OK);
    /* The third retained edit fills the fixed history buffer. */
    assert(dak_game_editor_set_local_transform(&editor, node, &second) ==
           DAK_GAME_EDITOR_BACKPRESSURE);
    assert(dak_game_editor_undo(&editor) == DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_set_local_transform(&editor, node, &branch) ==
           DAK_GAME_EDITOR_OK);
    assert(editor.history_count == 3u && editor.history_cursor == 3u);
    assert(dak_game_editor_set_local_transform(&editor, node, &second) ==
           DAK_GAME_EDITOR_BACKPRESSURE);
}

static void test_editor_asset_inspection_and_ecs_debug_query(void) {
    DakGameSceneGraph scene;
    DakGameSceneNode scene_nodes[1];
    DakGameSceneTransform2D identity = editor_transform(0, 0);
    DakGameSceneNodeHandle scene_node;
    DakGameAssetRegistry assets;
    DakGameAssetSlot asset_slots[2];
    DakGameAssetDescriptor descriptor = {900u, 1u, 1u, 0u};
    DakGameAssetHandle asset;
    DakGameAssetInfo asset_info;
    uint64_t request = 0u;
    DakGameEcs ecs;
    DakGameEcsComponentType component_types[2];
    DakGameEcsEntitySlot ecs_entities[4];
    DakGameEcsArchetype archetypes[4];
    uint32_t archetype_rows[16];
    _Alignas(8) unsigned char component_storage[4u * sizeof(uint64_t)];
    uint32_t component_id = 0u;
    DakGameEcsEntity first;
    DakGameEcsEntity second;
    DakGameEcsEntity query_results[2];
    DakGameSceneNodeHandle selection[2];
    DakGameEditorTransformEdit history[2];
    DakGameEditorSession editor;
    size_t required = 0u;

    assert(dak_game_scene_init(&scene, scene_nodes, 1u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&scene, NULL, &identity, &scene_node) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_asset_registry_init(&assets, asset_slots, 2u) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_register(&assets, &descriptor, &asset) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_request(&assets, asset, &request) == DAK_GAME_ASSET_OK);
    assert(dak_game_asset_complete(&assets, asset, request, 128u, 0x1234u) ==
           DAK_GAME_ASSET_OK);

    assert(dak_game_ecs_init(&ecs, component_types, 2u, ecs_entities, 4u,
                             archetypes, 4u, archetype_rows, 16u) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_register_component(&ecs, sizeof(uint64_t), _Alignof(uint64_t),
                                           component_storage, sizeof(component_storage),
                                           &component_id) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_entity_create(&ecs, &first) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_entity_create(&ecs, &second) == DAK_GAME_ECS_OK);
    assert(dak_game_ecs_component_add(&ecs, first, component_id) == DAK_GAME_ECS_OK);

    assert(dak_game_editor_init(&editor, &scene, &assets, &ecs,
                                selection, 2u, history, 2u) == DAK_GAME_EDITOR_OK);
    assert(dak_game_editor_inspect_asset(&editor, asset, &asset_info) ==
           DAK_GAME_EDITOR_OK);
    assert(asset_info.asset_id == 900u && asset_info.byte_size == 128u);
    assert(dak_game_editor_query_entities(&editor, UINT32_C(1) << component_id, 0u,
                                          query_results, 2u, &required) ==
           DAK_GAME_EDITOR_OK);
    assert(required == 1u && query_results[0].index == first.index);
    assert(dak_game_editor_query_entities(&editor, UINT32_C(1) << component_id, 0u,
                                          query_results, 0u, &required) ==
           DAK_GAME_EDITOR_CAPACITY_EXCEEDED);
    assert(required == 1u);
}

int main(void) {
    test_editor_selection_and_scene_inspection();
    test_editor_transform_undo_redo_and_branching_history();
    test_editor_asset_inspection_and_ecs_debug_query();
    return 0;
}
