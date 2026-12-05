#include "dak/game/scene.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <limits.h>
#include <string.h>

static DakGameSceneTransform2D transform(int32_t x, int32_t y,
                                         int32_t scale_x, int32_t scale_y) {
    DakGameSceneTransform2D value = {x, y, scale_x, scale_y};
    return value;
}

static void test_hierarchy_world_transform_and_camera(void) {
    DakGameSceneGraph graph;
    DakGameSceneNode nodes[8];
    DakGameSceneTransform2D root_local =
        transform(10 * DAK_GAME_SCENE_Q16_ONE,
                  20 * DAK_GAME_SCENE_Q16_ONE,
                  2 * DAK_GAME_SCENE_Q16_ONE,
                  2 * DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneTransform2D child_local =
        transform(3 * DAK_GAME_SCENE_Q16_ONE,
                  4 * DAK_GAME_SCENE_Q16_ONE,
                  DAK_GAME_SCENE_Q16_ONE,
                  DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneTransform2D grandchild_local =
        transform(1 * DAK_GAME_SCENE_Q16_ONE,
                  2 * DAK_GAME_SCENE_Q16_ONE,
                  DAK_GAME_SCENE_Q16_ONE,
                  DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneNodeHandle root;
    DakGameSceneNodeHandle child;
    DakGameSceneNodeHandle grandchild;
    DakGameSceneTransform2D world;
    DakGameCamera2D camera;
    DakGameCameraView2D view;

    assert(dak_game_scene_init(&graph, nodes, 8u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, NULL, &root_local, &root) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, &root, &child_local, &child) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, &child, &grandchild_local, &grandchild) ==
           DAK_GAME_SCENE_OK);

    assert(dak_game_scene_node_get_world(&graph, child, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == 16 * DAK_GAME_SCENE_Q16_ONE);
    assert(world.y_q16 == 28 * DAK_GAME_SCENE_Q16_ONE);
    assert(world.scale_x_q16 == 2 * DAK_GAME_SCENE_Q16_ONE);
    assert(dak_game_scene_node_get_world(&graph, grandchild, &world) == DAK_GAME_SCENE_OK);
    assert(world.x_q16 == 18 * DAK_GAME_SCENE_Q16_ONE);
    assert(world.y_q16 == 32 * DAK_GAME_SCENE_Q16_ONE);

    camera.node = root;
    camera.viewport_width = 1600u;
    camera.viewport_height = 900u;
    camera.vertical_span_q16 = 10 * DAK_GAME_SCENE_Q16_ONE;
    assert(dak_game_camera2d_compute(&graph, &camera, &view) == DAK_GAME_SCENE_OK);
    assert(view.center_x_q16 == root_local.x_q16);
    assert(view.center_y_q16 == root_local.y_q16);
    assert(view.view_height_q16 == 10 * DAK_GAME_SCENE_Q16_ONE);
    assert(view.view_width_q16 == (int32_t)(
        ((int64_t)10 * DAK_GAME_SCENE_Q16_ONE * 1600) / 900));
    assert(view.viewport_width == 1600u && view.viewport_height == 900u);
}

static void test_cycle_rejection_and_reparent_atomicity(void) {
    DakGameSceneGraph graph;
    DakGameSceneNode nodes[4];
    const DakGameSceneTransform2D identity =
        transform(0, 0, DAK_GAME_SCENE_Q16_ONE, DAK_GAME_SCENE_Q16_ONE);
    const DakGameSceneTransform2D offset =
        transform(5 * DAK_GAME_SCENE_Q16_ONE, 0,
                  DAK_GAME_SCENE_Q16_ONE, DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneNodeHandle root;
    DakGameSceneNodeHandle child;
    DakGameSceneTransform2D before;
    DakGameSceneTransform2D after;

    assert(dak_game_scene_init(&graph, nodes, 4u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, NULL, &identity, &root) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, &root, &offset, &child) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_get_world(&graph, root, &before) == DAK_GAME_SCENE_OK);

    assert(dak_game_scene_node_destroy(&graph, root) == DAK_GAME_SCENE_HAS_CHILDREN);
    assert(dak_game_scene_node_reparent(&graph, root, &child) == DAK_GAME_SCENE_CYCLE);

    assert(dak_game_scene_node_get_world(&graph, root, &after) == DAK_GAME_SCENE_OK);
    assert(memcmp(&before, &after, sizeof(before)) == 0);
    assert(dak_game_scene_node_get_world(&graph, child, &after) == DAK_GAME_SCENE_OK);
    assert(after.x_q16 == 5 * DAK_GAME_SCENE_Q16_ONE);

    assert(dak_game_scene_node_reparent(&graph, child, NULL) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_destroy(&graph, root) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_get_world(&graph, root, &after) ==
           DAK_GAME_SCENE_STALE_HANDLE);
}

static void test_failed_transform_mutations_leave_world_unchanged(void) {
    DakGameSceneGraph graph;
    DakGameSceneNode nodes[4];
    const DakGameSceneTransform2D huge_scale =
        transform(0, 0, DAK_GAME_SCENE_MAX_SCALE_Q16,
                  DAK_GAME_SCENE_MAX_SCALE_Q16);
    const DakGameSceneTransform2D extreme_offset =
        transform(INT32_MAX, 0, DAK_GAME_SCENE_Q16_ONE,
                  DAK_GAME_SCENE_Q16_ONE);
    const DakGameSceneTransform2D identity =
        transform(0, 0, DAK_GAME_SCENE_Q16_ONE, DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneNodeHandle root;
    DakGameSceneNodeHandle rejected = {77u, 88u};
    DakGameSceneTransform2D world;

    assert(dak_game_scene_init(&graph, nodes, 4u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, NULL, &huge_scale, &root) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, &root, &extreme_offset, &rejected) ==
           DAK_GAME_SCENE_NUMERIC_OVERFLOW);
    assert(graph.active_count == 1u);
    assert(rejected.index == 77u && rejected.generation == 88u);
    assert(dak_game_scene_node_get_world(&graph, root, &world) == DAK_GAME_SCENE_OK);
    assert(world.scale_x_q16 == DAK_GAME_SCENE_MAX_SCALE_Q16);

    assert(dak_game_scene_node_set_local(&graph, root, &identity) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, &root, &huge_scale, &rejected) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_set_local(&graph, root, &huge_scale) ==
           DAK_GAME_SCENE_NUMERIC_OVERFLOW);
    assert(dak_game_scene_node_get_world(&graph, root, &world) == DAK_GAME_SCENE_OK);
    assert(world.scale_x_q16 == DAK_GAME_SCENE_Q16_ONE);
}

static void test_invalid_camera_and_capacity(void) {
    DakGameSceneGraph graph;
    DakGameSceneNode nodes[1];
    const DakGameSceneTransform2D identity =
        transform(0, 0, DAK_GAME_SCENE_Q16_ONE, DAK_GAME_SCENE_Q16_ONE);
    DakGameSceneNodeHandle root;
    DakGameCamera2D camera;
    DakGameCameraView2D view;

    assert(dak_game_scene_init(&graph, nodes, 1u) == DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, NULL, &identity, &root) ==
           DAK_GAME_SCENE_OK);
    assert(dak_game_scene_node_create(&graph, NULL, &identity, &root) ==
           DAK_GAME_SCENE_CAPACITY_EXCEEDED);
    camera.node = root;
    camera.viewport_width = 0u;
    camera.viewport_height = 720u;
    camera.vertical_span_q16 = DAK_GAME_SCENE_Q16_ONE;
    assert(dak_game_camera2d_compute(&graph, &camera, &view) ==
           DAK_GAME_SCENE_INVALID_ARGUMENT);
}

int main(void) {
    test_hierarchy_world_transform_and_camera();
    test_cycle_rejection_and_reparent_atomicity();
    test_failed_transform_mutations_leave_world_unchanged();
    test_invalid_camera_and_capacity();
    return 0;
}
