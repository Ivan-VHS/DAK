#ifndef DAK_GAME_EDITOR_H
#define DAK_GAME_EDITOR_H

#include "dak/game/assets.h"
#include "dak/game/ecs.h"
#include "dak/game/scene.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_EDITOR_ABI_VERSION 1u
#define DAK_GAME_EDITOR_MAX_SELECTION 64u

typedef enum {
    DAK_GAME_EDITOR_OK = 0,
    DAK_GAME_EDITOR_INVALID_ARGUMENT = 1,
    DAK_GAME_EDITOR_CAPACITY_EXCEEDED = 2,
    DAK_GAME_EDITOR_STALE_HANDLE = 3,
    DAK_GAME_EDITOR_DUPLICATE_SELECTION = 4,
    DAK_GAME_EDITOR_NO_HISTORY = 5,
    DAK_GAME_EDITOR_BACKPRESSURE = 6,
    DAK_GAME_EDITOR_RUNTIME_REJECTED = 7
} DakGameEditorStatus;

typedef struct {
    DakGameSceneNodeHandle node;
    DakGameSceneTransform2D before;
    DakGameSceneTransform2D after;
} DakGameEditorTransformEdit;

typedef struct {
    DakGameSceneNodeHandle handle;
    uint32_t has_parent;
    DakGameSceneNodeHandle parent;
    DakGameSceneTransform2D local;
    DakGameSceneTransform2D world;
} DakGameEditorSceneInfo;

typedef struct {
    DakGameSceneGraph *scene;
    const DakGameAssetRegistry *assets;
    const DakGameEcs *ecs;
    DakGameSceneNodeHandle *selection;
    size_t selection_capacity;
    size_t selection_count;
    DakGameEditorTransformEdit *history;
    size_t history_capacity;
    size_t history_count;
    size_t history_cursor;
    uint32_t initialized;
    uint32_t reserved;
} DakGameEditorSession;

DakGameEditorStatus dak_game_editor_init(
    DakGameEditorSession *session,
    DakGameSceneGraph *scene,
    const DakGameAssetRegistry *assets,
    const DakGameEcs *ecs,
    DakGameSceneNodeHandle *selection_storage,
    size_t selection_capacity,
    DakGameEditorTransformEdit *history_storage,
    size_t history_capacity
);
DakGameEditorStatus dak_game_editor_select(
    DakGameEditorSession *session,
    const DakGameSceneNodeHandle *nodes,
    size_t node_count
);
DakGameEditorStatus dak_game_editor_clear_selection(
    DakGameEditorSession *session
);
DakGameEditorStatus dak_game_editor_copy_selection(
    const DakGameEditorSession *session,
    DakGameSceneNodeHandle *nodes_out,
    size_t output_capacity,
    size_t *required_count_out
);
DakGameEditorStatus dak_game_editor_inspect_scene_node(
    const DakGameEditorSession *session,
    DakGameSceneNodeHandle node,
    DakGameEditorSceneInfo *info_out
);
DakGameEditorStatus dak_game_editor_inspect_asset(
    const DakGameEditorSession *session,
    DakGameAssetHandle asset,
    DakGameAssetInfo *info_out
);
DakGameEditorStatus dak_game_editor_query_entities(
    const DakGameEditorSession *session,
    uint32_t required_components,
    uint32_t excluded_components,
    DakGameEcsEntity *entities_out,
    size_t entity_capacity,
    size_t *required_count_out
);
DakGameEditorStatus dak_game_editor_set_local_transform(
    DakGameEditorSession *session,
    DakGameSceneNodeHandle node,
    const DakGameSceneTransform2D *transform
);
DakGameEditorStatus dak_game_editor_undo(DakGameEditorSession *session);
DakGameEditorStatus dak_game_editor_redo(DakGameEditorSession *session);
const char *dak_game_editor_status_name(DakGameEditorStatus status);

#ifdef __cplusplus
}
#endif

#endif
