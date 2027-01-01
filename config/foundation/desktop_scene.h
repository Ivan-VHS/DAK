#ifndef DAK_DESKTOP_SCENE_H
#define DAK_DESKTOP_SCENE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_SCENE_ABI_V1 UINT32_C(1)
#define DAK_DESKTOP_SCENE_MAX_ICONS UINT32_C(128)
#define DAK_DESKTOP_SCENE_MAX_DOCK_ITEMS UINT32_C(16)

typedef enum dak_desktop_scene_result {
    DAK_DESKTOP_SCENE_OK = 0,
    DAK_DESKTOP_SCENE_INVALID_ARGUMENT = 1,
    DAK_DESKTOP_SCENE_OUT_OF_RANGE = 2,
    DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE = 3
} dak_desktop_scene_result;

typedef struct dak_desktop_scene_input_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t width_px;
    uint32_t height_px;
    uint32_t scale_permille;
    uint32_t icon_count;
    uint32_t reduced_motion;
    uint32_t eco_visuals;
} dak_desktop_scene_input_v1;

typedef struct dak_desktop_scene_rect_v1 {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} dak_desktop_scene_rect_v1;

typedef struct dak_desktop_scene_metrics_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t width_px;
    uint32_t height_px;
    uint32_t top_bar_height_px;
    uint32_t dock_height_px;
    uint32_t work_area_top_px;
    uint32_t work_area_height_px;
    uint32_t outer_margin_px;
    uint32_t icon_cell_width_px;
    uint32_t icon_cell_height_px;
    uint32_t icon_size_px;
    uint32_t icon_count;
    uint32_t icon_columns;
    uint32_t icon_rows;
    uint32_t dock_item_width_px;
    uint32_t dock_gap_px;
    uint32_t menu_duration_ms;
    uint32_t window_duration_ms;
    uint32_t attention_duration_ms;
    uint32_t motion_enabled;
} dak_desktop_scene_metrics_v1;

/* Calculates safe, scale-aware desktop geometry and the motion budget. */
dak_desktop_scene_result dak_desktop_scene_calculate_v1(
    const dak_desktop_scene_input_v1 *input,
    dak_desktop_scene_metrics_v1 *metrics);

/* Returns the desktop-grid cell for one catalog icon. */
dak_desktop_scene_result dak_desktop_scene_icon_rect_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    uint32_t icon_index,
    dak_desktop_scene_rect_v1 *rect);

/* Returns a dock item rectangle and compresses items to fit the output. */
dak_desktop_scene_result dak_desktop_scene_dock_item_rect_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    uint32_t item_count,
    uint32_t item_index,
    dak_desktop_scene_rect_v1 *rect);

/* Clamps a host-owned app window to the safe desktop work area. */
dak_desktop_scene_result dak_desktop_scene_clamp_window_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    const dak_desktop_scene_rect_v1 *requested,
    uint32_t minimum_width_px,
    uint32_t minimum_height_px,
    dak_desktop_scene_rect_v1 *clamped);

#ifdef __cplusplus
}
#endif

#endif
