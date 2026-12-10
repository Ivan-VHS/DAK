#include "dak/game/editor.h"

#include <string.h>

static int editor_valid(const DakGameEditorSession *session) {
    return session != NULL && session->initialized == 1u &&
           session->scene != NULL && session->selection != NULL &&
           session->history != NULL && session->selection_capacity > 0u &&
           session->selection_capacity <= DAK_GAME_EDITOR_MAX_SELECTION &&
           session->history_capacity > 0u &&
           session->history_count <= session->history_capacity &&
           session->history_cursor <= session->history_count;
}

static DakGameEditorStatus map_scene_status(DakGameSceneStatus status) {
    if (status == DAK_GAME_SCENE_OK) return DAK_GAME_EDITOR_OK;
    if (status == DAK_GAME_SCENE_STALE_HANDLE) return DAK_GAME_EDITOR_STALE_HANDLE;
    return DAK_GAME_EDITOR_RUNTIME_REJECTED;
}

DakGameEditorStatus dak_game_editor_init(
    DakGameEditorSession *session,
    DakGameSceneGraph *scene,
    const DakGameAssetRegistry *assets,
    const DakGameEcs *ecs,
    DakGameSceneNodeHandle *selection_storage,
    size_t selection_capacity,
    DakGameEditorTransformEdit *history_storage,
    size_t history_capacity
) {
    if (session == NULL || scene == NULL || selection_storage == NULL ||
        history_storage == NULL || selection_capacity == 0u ||
        selection_capacity > DAK_GAME_EDITOR_MAX_SELECTION ||
        history_capacity == 0u) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    memset(selection_storage, 0, selection_capacity * sizeof(*selection_storage));
    memset(history_storage, 0, history_capacity * sizeof(*history_storage));
    memset(session, 0, sizeof(*session));
    session->scene = scene;
    session->assets = assets;
    session->ecs = ecs;
    session->selection = selection_storage;
    session->selection_capacity = selection_capacity;
    session->history = history_storage;
    session->history_capacity = history_capacity;
    session->initialized = 1u;
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_select(
    DakGameEditorSession *session,
    const DakGameSceneNodeHandle *nodes,
    size_t node_count
) {
    size_t index;
    if (!editor_valid(session) || (nodes == NULL && node_count != 0u)) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    if (node_count > session->selection_capacity) {
        return DAK_GAME_EDITOR_CAPACITY_EXCEEDED;
    }

    for (index = 0u; index < node_count; ++index) {
        size_t previous;
        DakGameSceneTransform2D world;
        if (dak_game_scene_node_get_world(session->scene, nodes[index], &world) !=
            DAK_GAME_SCENE_OK) {
            return DAK_GAME_EDITOR_STALE_HANDLE;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (nodes[previous].index == nodes[index].index &&
                nodes[previous].generation == nodes[index].generation) {
                return DAK_GAME_EDITOR_DUPLICATE_SELECTION;
            }
        }
    }

    if (node_count != 0u) {
        memcpy(session->selection, nodes, node_count * sizeof(*nodes));
    }
    if (node_count < session->selection_count) {
        memset(session->selection + node_count, 0,
               (session->selection_count - node_count) * sizeof(*session->selection));
    }
    session->selection_count = node_count;
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_clear_selection(
    DakGameEditorSession *session
) {
    if (!editor_valid(session)) return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    memset(session->selection, 0,
           session->selection_count * sizeof(*session->selection));
    session->selection_count = 0u;
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_copy_selection(
    const DakGameEditorSession *session,
    DakGameSceneNodeHandle *nodes_out,
    size_t output_capacity,
    size_t *required_count_out
) {
    if (!editor_valid(session) || required_count_out == NULL ||
        (nodes_out == NULL && output_capacity != 0u)) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    *required_count_out = session->selection_count;
    if (output_capacity < session->selection_count) {
        return DAK_GAME_EDITOR_CAPACITY_EXCEEDED;
    }
    if (session->selection_count != 0u) {
        memcpy(nodes_out, session->selection,
               session->selection_count * sizeof(*nodes_out));
    }
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_inspect_scene_node(
    const DakGameEditorSession *session,
    DakGameSceneNodeHandle handle,
    DakGameEditorSceneInfo *info_out
) {
    const DakGameSceneNode *node;
    DakGameSceneStatus status;
    if (!editor_valid(session) || info_out == NULL) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    memset(info_out, 0, sizeof(*info_out));
    status = dak_game_scene_node_get_world(session->scene, handle, &info_out->world);
    if (status != DAK_GAME_SCENE_OK) return map_scene_status(status);
    node = &session->scene->nodes[handle.index];
    info_out->handle = handle;
    info_out->local = node->local;
    if (node->parent_index != DAK_GAME_SCENE_INVALID_INDEX) {
        info_out->has_parent = 1u;
        info_out->parent.index = node->parent_index;
        info_out->parent.generation = node->parent_generation;
    }
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_inspect_asset(
    const DakGameEditorSession *session,
    DakGameAssetHandle asset,
    DakGameAssetInfo *info_out
) {
    if (!editor_valid(session) || session->assets == NULL || info_out == NULL) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    if (dak_game_asset_inspect(session->assets, asset, info_out) != DAK_GAME_ASSET_OK) {
        return DAK_GAME_EDITOR_STALE_HANDLE;
    }
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_query_entities(
    const DakGameEditorSession *session,
    uint32_t required_components,
    uint32_t excluded_components,
    DakGameEcsEntity *entities_out,
    size_t entity_capacity,
    size_t *required_count_out
) {
    if (!editor_valid(session) || session->ecs == NULL) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    if (dak_game_ecs_query(session->ecs, required_components, excluded_components,
                           entities_out, entity_capacity, required_count_out) ==
        DAK_GAME_ECS_INVALID_ARGUMENT) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    if (required_count_out != NULL &&
        entity_capacity < *required_count_out) {
        return DAK_GAME_EDITOR_CAPACITY_EXCEEDED;
    }
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_set_local_transform(
    DakGameEditorSession *session,
    DakGameSceneNodeHandle handle,
    const DakGameSceneTransform2D *transform
) {
    DakGameEditorTransformEdit *entry;
    DakGameSceneTransform2D before;
    size_t count_after_truncate;
    DakGameSceneStatus status;
    if (!editor_valid(session) || transform == NULL) {
        return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    }
    if (session->history_cursor == session->history_capacity &&
        session->history_count == session->history_cursor) {
        return DAK_GAME_EDITOR_BACKPRESSURE;
    }
    status = dak_game_scene_node_get_world(session->scene, handle, &before);
    if (status != DAK_GAME_SCENE_OK) return map_scene_status(status);
    before = session->scene->nodes[handle.index].local;

    status = dak_game_scene_node_set_local(session->scene, handle, transform);
    if (status != DAK_GAME_SCENE_OK) return map_scene_status(status);

    count_after_truncate = session->history_cursor;
    entry = &session->history[count_after_truncate];
    entry->node = handle;
    entry->before = before;
    entry->after = *transform;
    session->history_count = count_after_truncate + 1u;
    session->history_cursor = session->history_count;
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_undo(DakGameEditorSession *session) {
    DakGameEditorTransformEdit *entry;
    DakGameSceneStatus status;
    if (!editor_valid(session)) return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    if (session->history_cursor == 0u) return DAK_GAME_EDITOR_NO_HISTORY;
    entry = &session->history[session->history_cursor - 1u];
    status = dak_game_scene_node_set_local(session->scene, entry->node, &entry->before);
    if (status != DAK_GAME_SCENE_OK) return map_scene_status(status);
    --session->history_cursor;
    return DAK_GAME_EDITOR_OK;
}

DakGameEditorStatus dak_game_editor_redo(DakGameEditorSession *session) {
    DakGameEditorTransformEdit *entry;
    DakGameSceneStatus status;
    if (!editor_valid(session)) return DAK_GAME_EDITOR_INVALID_ARGUMENT;
    if (session->history_cursor >= session->history_count) {
        return DAK_GAME_EDITOR_NO_HISTORY;
    }
    entry = &session->history[session->history_cursor];
    status = dak_game_scene_node_set_local(session->scene, entry->node, &entry->after);
    if (status != DAK_GAME_SCENE_OK) return map_scene_status(status);
    ++session->history_cursor;
    return DAK_GAME_EDITOR_OK;
}

const char *dak_game_editor_status_name(DakGameEditorStatus status) {
    switch (status) {
    case DAK_GAME_EDITOR_OK: return "ok";
    case DAK_GAME_EDITOR_INVALID_ARGUMENT: return "invalid editor session argument";
    case DAK_GAME_EDITOR_CAPACITY_EXCEEDED: return "editor selection or query capacity exceeded";
    case DAK_GAME_EDITOR_STALE_HANDLE: return "editor handle is stale";
    case DAK_GAME_EDITOR_DUPLICATE_SELECTION: return "duplicate editor selection";
    case DAK_GAME_EDITOR_NO_HISTORY: return "editor undo/redo history is empty";
    case DAK_GAME_EDITOR_BACKPRESSURE: return "editor history capacity exhausted";
    case DAK_GAME_EDITOR_RUNTIME_REJECTED: return "runtime rejected editor operation";
    default: return "unknown editor status";
    }
}
