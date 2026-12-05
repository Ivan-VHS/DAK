#include "dak/game/scene.h"

#include <limits.h>
#include <string.h>

static int graph_valid(const DakGameSceneGraph *graph) {
    return graph != NULL && graph->initialized == 1u &&
           graph->nodes != NULL && graph->capacity > 0u;
}

static int transform_valid(const DakGameSceneTransform2D *transform) {
    return transform != NULL &&
           transform->scale_x_q16 > 0 &&
           transform->scale_y_q16 > 0 &&
           transform->scale_x_q16 <= DAK_GAME_SCENE_MAX_SCALE_Q16 &&
           transform->scale_y_q16 <= DAK_GAME_SCENE_MAX_SCALE_Q16;
}

static DakGameSceneNode *resolve_node(DakGameSceneGraph *graph,
                                      DakGameSceneNodeHandle handle) {
    DakGameSceneNode *node;
    if (!graph_valid(graph) || handle.index >= graph->capacity ||
        handle.generation == 0u) {
        return NULL;
    }
    node = &graph->nodes[handle.index];
    if (node->active != 1u || node->generation != handle.generation) {
        return NULL;
    }
    return node;
}

static const DakGameSceneNode *resolve_const_node(
    const DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle
) {
    const DakGameSceneNode *node;
    if (!graph_valid(graph) || handle.index >= graph->capacity ||
        handle.generation == 0u) {
        return NULL;
    }
    node = &graph->nodes[handle.index];
    if (node->active != 1u || node->generation != handle.generation) {
        return NULL;
    }
    return node;
}

static int32_t multiply_q16(int32_t first, int32_t second, int *overflow) {
    const int64_t result = ((int64_t)first * (int64_t)second) / INT64_C(65536);
    if (result < INT32_MIN || result > INT32_MAX) {
        *overflow = 1;
        return 0;
    }
    return (int32_t)result;
}

static DakGameSceneStatus compose_transform(
    const DakGameSceneTransform2D *parent,
    const DakGameSceneTransform2D *local,
    DakGameSceneTransform2D *world
) {
    int overflow = 0;
    int32_t offset_x;
    int32_t offset_y;
    int32_t scale_x;
    int32_t scale_y;
    int64_t world_x;
    int64_t world_y;

    offset_x = multiply_q16(parent->scale_x_q16, local->x_q16, &overflow);
    offset_y = multiply_q16(parent->scale_y_q16, local->y_q16, &overflow);
    scale_x = multiply_q16(parent->scale_x_q16, local->scale_x_q16, &overflow);
    scale_y = multiply_q16(parent->scale_y_q16, local->scale_y_q16, &overflow);
    if (overflow != 0) return DAK_GAME_SCENE_NUMERIC_OVERFLOW;

    world_x = (int64_t)parent->x_q16 + offset_x;
    world_y = (int64_t)parent->y_q16 + offset_y;
    if (world_x < INT32_MIN || world_x > INT32_MAX ||
        world_y < INT32_MIN || world_y > INT32_MAX ||
        scale_x <= 0 || scale_y <= 0 ||
        scale_x > DAK_GAME_SCENE_MAX_SCALE_Q16 ||
        scale_y > DAK_GAME_SCENE_MAX_SCALE_Q16) {
        return DAK_GAME_SCENE_NUMERIC_OVERFLOW;
    }

    world->x_q16 = (int32_t)world_x;
    world->y_q16 = (int32_t)world_y;
    world->scale_x_q16 = scale_x;
    world->scale_y_q16 = scale_y;
    return DAK_GAME_SCENE_OK;
}

/*
 * Recompute into scratch and publish only after every live node is resolved.
 * This makes transform overflow, stale parent and cycle failures atomic.
 */
static DakGameSceneStatus recompute_world(DakGameSceneGraph *graph) {
    DakGameSceneTransform2D candidate[DAK_GAME_SCENE_MAX_NODES];
    unsigned char computed[DAK_GAME_SCENE_MAX_NODES] = {0u};
    uint32_t computed_count = 0u;
    uint32_t pass;

    for (pass = 0u; pass < graph->capacity; ++pass) {
        uint32_t index;
        int made_progress = 0;
        for (index = 0u; index < graph->capacity; ++index) {
            DakGameSceneNode *node = &graph->nodes[index];
            if (node->active != 1u || computed[index] != 0u) continue;

            if (node->parent_index == DAK_GAME_SCENE_INVALID_INDEX) {
                if (!transform_valid(&node->local)) {
                    return DAK_GAME_SCENE_INVALID_ARGUMENT;
                }
                candidate[index] = node->local;
                computed[index] = 1u;
                ++computed_count;
                made_progress = 1;
                continue;
            }

            if (node->parent_index >= graph->capacity) {
                return DAK_GAME_SCENE_INVALID_PARENT;
            }
            {
                const DakGameSceneNode *parent = &graph->nodes[node->parent_index];
                DakGameSceneStatus status;
                if (parent->active != 1u ||
                    parent->generation != node->parent_generation) {
                    return DAK_GAME_SCENE_INVALID_PARENT;
                }
                if (computed[node->parent_index] == 0u) continue;
                status = compose_transform(&candidate[node->parent_index],
                                           &node->local, &candidate[index]);
                if (status != DAK_GAME_SCENE_OK) return status;
                computed[index] = 1u;
                ++computed_count;
                made_progress = 1;
            }
        }
        if (computed_count == graph->active_count) break;
        if (made_progress == 0) return DAK_GAME_SCENE_CYCLE;
    }

    if (computed_count != graph->active_count) return DAK_GAME_SCENE_CYCLE;
    {
        uint32_t index;
        for (index = 0u; index < graph->capacity; ++index) {
            if (graph->nodes[index].active == 1u) {
                graph->nodes[index].world = candidate[index];
            }
        }
    }
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_scene_init(
    DakGameSceneGraph *graph,
    DakGameSceneNode *nodes,
    uint32_t capacity
) {
    if (graph == NULL || nodes == NULL || capacity == 0u ||
        capacity > DAK_GAME_SCENE_MAX_NODES) {
        return DAK_GAME_SCENE_INVALID_ARGUMENT;
    }
    memset(nodes, 0, (size_t)capacity * sizeof(*nodes));
    memset(graph, 0, sizeof(*graph));
    graph->nodes = nodes;
    graph->capacity = capacity;
    graph->initialized = 1u;
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_scene_node_create(
    DakGameSceneGraph *graph,
    const DakGameSceneNodeHandle *parent_or_null,
    const DakGameSceneTransform2D *local,
    DakGameSceneNodeHandle *handle_out
) {
    uint32_t index;
    DakGameSceneNodeHandle parent = {0u, 0u};
    if (!graph_valid(graph) || !transform_valid(local) || handle_out == NULL) {
        return DAK_GAME_SCENE_INVALID_ARGUMENT;
    }
    if (parent_or_null != NULL) {
        parent = *parent_or_null;
        if (resolve_node(graph, parent) == NULL) {
            return DAK_GAME_SCENE_INVALID_PARENT;
        }
    }
    for (index = 0u; index < graph->capacity; ++index) {
        DakGameSceneNode *node = &graph->nodes[index];
        if (node->active == 0u && node->retired == 0u) {
            const uint32_t prior_generation = node->generation;
            DakGameSceneStatus status;
            if (node->generation == 0u) node->generation = 1u;
            node->active = 1u;
            node->parent_index = parent_or_null != NULL
                ? parent.index : DAK_GAME_SCENE_INVALID_INDEX;
            node->parent_generation = parent_or_null != NULL ? parent.generation : 0u;
            node->local = *local;
            ++graph->active_count;
            status = recompute_world(graph);
            if (status != DAK_GAME_SCENE_OK) {
                node->active = 0u;
                node->parent_index = DAK_GAME_SCENE_INVALID_INDEX;
                node->parent_generation = 0u;
                node->generation = prior_generation;
                --graph->active_count;
                return status;
            }
            handle_out->index = index;
            handle_out->generation = node->generation;
            return DAK_GAME_SCENE_OK;
        }
    }
    return DAK_GAME_SCENE_CAPACITY_EXCEEDED;
}

DakGameSceneStatus dak_game_scene_node_set_local(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    const DakGameSceneTransform2D *local
) {
    DakGameSceneNode *node = resolve_node(graph, handle);
    DakGameSceneTransform2D previous;
    DakGameSceneStatus status;
    if (node == NULL) return DAK_GAME_SCENE_STALE_HANDLE;
    if (!transform_valid(local)) return DAK_GAME_SCENE_INVALID_ARGUMENT;
    previous = node->local;
    node->local = *local;
    status = recompute_world(graph);
    if (status != DAK_GAME_SCENE_OK) {
        node->local = previous;
        return status;
    }
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_scene_node_reparent(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    const DakGameSceneNodeHandle *new_parent_or_null
) {
    DakGameSceneNode *node = resolve_node(graph, handle);
    uint32_t previous_parent;
    uint32_t previous_parent_generation;
    DakGameSceneNodeHandle new_parent = {0u, 0u};
    DakGameSceneStatus status;
    if (node == NULL) return DAK_GAME_SCENE_STALE_HANDLE;
    if (new_parent_or_null != NULL) {
        new_parent = *new_parent_or_null;
        if (resolve_node(graph, new_parent) == NULL) {
            return DAK_GAME_SCENE_INVALID_PARENT;
        }
        if (new_parent.index == handle.index) return DAK_GAME_SCENE_CYCLE;
    }

    previous_parent = node->parent_index;
    previous_parent_generation = node->parent_generation;
    node->parent_index = new_parent_or_null != NULL
        ? new_parent.index : DAK_GAME_SCENE_INVALID_INDEX;
    node->parent_generation = new_parent_or_null != NULL ? new_parent.generation : 0u;

    status = recompute_world(graph);
    if (status != DAK_GAME_SCENE_OK) {
        node->parent_index = previous_parent;
        node->parent_generation = previous_parent_generation;
        return status;
    }
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_scene_node_destroy(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle
) {
    DakGameSceneNode *node = resolve_node(graph, handle);
    uint32_t index;
    if (node == NULL) return DAK_GAME_SCENE_STALE_HANDLE;
    for (index = 0u; index < graph->capacity; ++index) {
        if (graph->nodes[index].active == 1u &&
            graph->nodes[index].parent_index == handle.index &&
            graph->nodes[index].parent_generation == handle.generation) {
            return DAK_GAME_SCENE_HAS_CHILDREN;
        }
    }
    node->active = 0u;
    node->parent_index = DAK_GAME_SCENE_INVALID_INDEX;
    node->parent_generation = 0u;
    memset(&node->local, 0, sizeof(node->local));
    memset(&node->world, 0, sizeof(node->world));
    if (graph->active_count > 0u) --graph->active_count;
    if (node->generation == UINT32_MAX) {
        node->retired = 1u;
    } else {
        ++node->generation;
    }
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_scene_node_get_world(
    const DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    DakGameSceneTransform2D *world_out
) {
    const DakGameSceneNode *node = resolve_const_node(graph, handle);
    if (world_out == NULL) return DAK_GAME_SCENE_INVALID_ARGUMENT;
    memset(world_out, 0, sizeof(*world_out));
    if (node == NULL) return DAK_GAME_SCENE_STALE_HANDLE;
    *world_out = node->world;
    return DAK_GAME_SCENE_OK;
}

DakGameSceneStatus dak_game_camera2d_compute(
    const DakGameSceneGraph *graph,
    const DakGameCamera2D *camera,
    DakGameCameraView2D *view_out
) {
    const DakGameSceneNode *node;
    const int64_t horizontal_span;
    if (view_out == NULL) return DAK_GAME_SCENE_INVALID_ARGUMENT;
    memset(view_out, 0, sizeof(*view_out));
    if (camera == NULL || camera->viewport_width == 0u ||
        camera->viewport_height == 0u ||
        camera->viewport_width > 16384u ||
        camera->viewport_height > 16384u ||
        camera->vertical_span_q16 <= 0) {
        return DAK_GAME_SCENE_INVALID_ARGUMENT;
    }
    node = resolve_const_node(graph, camera->node);
    if (node == NULL) return DAK_GAME_SCENE_STALE_HANDLE;
    horizontal_span = ((int64_t)camera->vertical_span_q16 *
                       (int64_t)camera->viewport_width) /
                      (int64_t)camera->viewport_height;
    if (horizontal_span <= 0 || horizontal_span > INT32_MAX) {
        return DAK_GAME_SCENE_NUMERIC_OVERFLOW;
    }
    view_out->center_x_q16 = node->world.x_q16;
    view_out->center_y_q16 = node->world.y_q16;
    view_out->world_scale_x_q16 = node->world.scale_x_q16;
    view_out->world_scale_y_q16 = node->world.scale_y_q16;
    view_out->view_width_q16 = (int32_t)horizontal_span;
    view_out->view_height_q16 = camera->vertical_span_q16;
    view_out->viewport_width = camera->viewport_width;
    view_out->viewport_height = camera->viewport_height;
    return DAK_GAME_SCENE_OK;
}

const char *dak_game_scene_status_name(DakGameSceneStatus status) {
    switch (status) {
    case DAK_GAME_SCENE_OK: return "ok";
    case DAK_GAME_SCENE_INVALID_ARGUMENT: return "invalid scene argument";
    case DAK_GAME_SCENE_CAPACITY_EXCEEDED: return "scene node capacity exceeded";
    case DAK_GAME_SCENE_STALE_HANDLE: return "stale scene node handle";
    case DAK_GAME_SCENE_HAS_CHILDREN: return "scene node still has children";
    case DAK_GAME_SCENE_CYCLE: return "scene hierarchy contains a cycle";
    case DAK_GAME_SCENE_NUMERIC_OVERFLOW: return "scene transform arithmetic overflow";
    case DAK_GAME_SCENE_INVALID_PARENT: return "scene parent handle is invalid";
    default: return "unknown scene status";
    }
}
