#ifndef DAK_GAME_SCENE_H
#define DAK_GAME_SCENE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_SCENE_ABI_VERSION 1u
#define DAK_GAME_SCENE_MAX_NODES 256u
#define DAK_GAME_SCENE_INVALID_INDEX UINT32_MAX
#define DAK_GAME_SCENE_Q16_ONE INT32_C(65536)
#define DAK_GAME_SCENE_MAX_SCALE_Q16 (INT32_C(64) * DAK_GAME_SCENE_Q16_ONE)

typedef enum {
    DAK_GAME_SCENE_OK = 0,
    DAK_GAME_SCENE_INVALID_ARGUMENT = 1,
    DAK_GAME_SCENE_CAPACITY_EXCEEDED = 2,
    DAK_GAME_SCENE_STALE_HANDLE = 3,
    DAK_GAME_SCENE_HAS_CHILDREN = 4,
    DAK_GAME_SCENE_CYCLE = 5,
    DAK_GAME_SCENE_NUMERIC_OVERFLOW = 6,
    DAK_GAME_SCENE_INVALID_PARENT = 7
} DakGameSceneStatus;

typedef struct {
    uint32_t index;
    uint32_t generation;
} DakGameSceneNodeHandle;

typedef struct {
    int32_t x_q16;
    int32_t y_q16;
    int32_t scale_x_q16;
    int32_t scale_y_q16;
} DakGameSceneTransform2D;

typedef struct {
    uint32_t generation;
    uint32_t active;
    uint32_t retired;
    uint32_t parent_index;
    uint32_t parent_generation;
    DakGameSceneTransform2D local;
    DakGameSceneTransform2D world;
} DakGameSceneNode;

typedef struct {
    DakGameSceneNode *nodes;
    uint32_t capacity;
    uint32_t active_count;
    uint32_t initialized;
    uint32_t reserved;
} DakGameSceneGraph;

typedef struct {
    DakGameSceneNodeHandle node;
    uint32_t viewport_width;
    uint32_t viewport_height;
    int32_t vertical_span_q16;
} DakGameCamera2D;

typedef struct {
    int32_t center_x_q16;
    int32_t center_y_q16;
    int32_t world_scale_x_q16;
    int32_t world_scale_y_q16;
    int32_t view_width_q16;
    int32_t view_height_q16;
    uint32_t viewport_width;
    uint32_t viewport_height;
} DakGameCameraView2D;

DakGameSceneStatus dak_game_scene_init(
    DakGameSceneGraph *graph,
    DakGameSceneNode *nodes,
    uint32_t capacity
);
DakGameSceneStatus dak_game_scene_node_create(
    DakGameSceneGraph *graph,
    const DakGameSceneNodeHandle *parent_or_null,
    const DakGameSceneTransform2D *local,
    DakGameSceneNodeHandle *handle_out
);
DakGameSceneStatus dak_game_scene_node_set_local(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    const DakGameSceneTransform2D *local
);
DakGameSceneStatus dak_game_scene_node_reparent(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    const DakGameSceneNodeHandle *new_parent_or_null
);
DakGameSceneStatus dak_game_scene_node_destroy(
    DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle
);
DakGameSceneStatus dak_game_scene_node_get_world(
    const DakGameSceneGraph *graph,
    DakGameSceneNodeHandle handle,
    DakGameSceneTransform2D *world_out
);
DakGameSceneStatus dak_game_camera2d_compute(
    const DakGameSceneGraph *graph,
    const DakGameCamera2D *camera,
    DakGameCameraView2D *view_out
);
const char *dak_game_scene_status_name(DakGameSceneStatus status);

#ifdef __cplusplus
}
#endif

#endif
