#ifndef DAK_UI_FOUNDRY_LAYOUT_H
#define DAK_UI_FOUNDRY_LAYOUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_UI_FOUNDRY_MAX_NODES 256u
#define DAK_UI_NO_PARENT UINT32_MAX

typedef enum dak_ui_flow {
    DAK_UI_FLOW_STACK = 0,
    DAK_UI_FLOW_ROW = 1,
    DAK_UI_FLOW_COLUMN = 2,
    DAK_UI_FLOW_GRID = 3
} dak_ui_flow;

typedef enum dak_ui_align {
    DAK_UI_ALIGN_STRETCH = 0,
    DAK_UI_ALIGN_START = 1,
    DAK_UI_ALIGN_CENTER = 2,
    DAK_UI_ALIGN_END = 3
} dak_ui_align;

typedef enum dak_ui_justify {
    DAK_UI_JUSTIFY_START = 0,
    DAK_UI_JUSTIFY_CENTER = 1,
    DAK_UI_JUSTIFY_END = 2,
    DAK_UI_JUSTIFY_SPACE_BETWEEN = 3
} dak_ui_justify;

typedef enum dak_ui_error {
    DAK_UI_OK = 0,
    DAK_UI_ERR_ARGUMENT = 1,
    DAK_UI_ERR_LIMIT = 2,
    DAK_UI_ERR_TREE = 3,
    DAK_UI_ERR_GEOMETRY = 4,
    DAK_UI_ERR_VIEWPORT = 5,
    DAK_UI_ERR_CAPACITY = 6
} dak_ui_error;

typedef struct dak_ui_node {
    uint32_t parent_index;
    dak_ui_flow flow;
    dak_ui_align align;
    dak_ui_justify justify;
    uint8_t grid_columns;
    float preferred_width;
    float preferred_height;
    float intrinsic_width;
    float intrinsic_height;
    float min_width;
    float min_height;
    float max_width;
    float max_height;
    float grow;
    float shrink;
    float gap;
    float padding_top;
    float padding_right;
    float padding_bottom;
    float padding_left;
    float offset_x;
    float offset_y;
    float aspect_ratio;
} dak_ui_node;

typedef struct dak_ui_viewport {
    float width;
    float height;
    float scale;
    float safe_left;
    float safe_top;
    float safe_right;
    float safe_bottom;
} dak_ui_viewport;

typedef struct dak_ui_layout_result {
    float x;
    float y;
    float width;
    float height;
    int32_t pixel_x;
    int32_t pixel_y;
    int32_t pixel_width;
    int32_t pixel_height;
} dak_ui_layout_result;

/*
 * Pre-order tree: node zero is the root and every child refers to an earlier
 * parent. Dimensions use logical pixels; results also contain rounded physical
 * pixels. A zero preferred size means intrinsic/child sizing. A zero maximum
 * means unbounded. Validation completes before output is modified.
 */
dak_ui_error dak_ui_foundry_layout(
    const dak_ui_node *nodes,
    uint32_t node_count,
    const dak_ui_viewport *viewport,
    dak_ui_layout_result *output,
    uint32_t output_capacity);

const char *dak_ui_foundry_error_string(dak_ui_error error);

#ifdef __cplusplus
}
#endif

#endif
