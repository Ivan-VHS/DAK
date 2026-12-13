#include "desktop_scene.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static dak_desktop_scene_metrics_v1 calculate(uint32_t width, uint32_t height,
    uint32_t scale, uint32_t icons, uint32_t reduced, uint32_t eco)
{
    dak_desktop_scene_input_v1 input = {
        (uint32_t)sizeof(dak_desktop_scene_input_v1), DAK_DESKTOP_SCENE_ABI_V1,
        width, height, scale, icons, reduced, eco
    };
    dak_desktop_scene_metrics_v1 metrics = {0};
    assert(dak_desktop_scene_calculate_v1(&input, &metrics) == DAK_DESKTOP_SCENE_OK);
    return metrics;
}

int main(void)
{
    dak_desktop_scene_metrics_v1 metrics = calculate(1920u, 1080u, 1000u, 23u, 0u, 0u);
    dak_desktop_scene_rect_v1 rect = {0};
    dak_desktop_scene_rect_v1 requested = {-40, 0, 4000, 2000};
    dak_desktop_scene_rect_v1 clamped = {0};
    dak_desktop_scene_input_v1 invalid = {
        (uint32_t)sizeof(dak_desktop_scene_input_v1), DAK_DESKTOP_SCENE_ABI_V1,
        319u, 1080u, 1000u, 12u, 0u, 0u
    };
    dak_desktop_scene_metrics_v1 unused = {0};
    dak_desktop_scene_metrics_v1 malformed_metrics;

    assert(metrics.icon_columns >= 1u && metrics.icon_columns <= 8u);
    assert(metrics.icon_rows == (23u + metrics.icon_columns - 1u) / metrics.icon_columns);
    assert(metrics.motion_enabled == 1u);
    assert(metrics.menu_duration_ms == 180u);
    assert(metrics.window_duration_ms == 220u);
    assert(metrics.attention_duration_ms == 320u);

    assert(dak_desktop_scene_icon_rect_v1(&metrics, 0u, &rect) == DAK_DESKTOP_SCENE_OK);
    assert(rect.x >= 0 && rect.y >= (int32_t)metrics.top_bar_height_px);
    assert(rect.width == (int32_t)metrics.icon_cell_width_px);
    assert(dak_desktop_scene_icon_rect_v1(&metrics, 23u, &rect) == DAK_DESKTOP_SCENE_OUT_OF_RANGE);
    assert(dak_desktop_scene_icon_rect_v1(&metrics, 0u, NULL) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);

    malformed_metrics = metrics;
    malformed_metrics.work_area_height_px += 1u;
    assert(dak_desktop_scene_icon_rect_v1(&malformed_metrics, 0u, &rect) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    malformed_metrics = metrics;
    malformed_metrics.motion_enabled = 0u;
    assert(dak_desktop_scene_dock_item_rect_v1(&malformed_metrics, 6u, 0u, &rect) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);

    assert(dak_desktop_scene_dock_item_rect_v1(&metrics, 6u, 0u, &rect) == DAK_DESKTOP_SCENE_OK);
    assert(rect.x >= 0 && (uint32_t)(rect.x + rect.width) <= metrics.width_px);
    assert(dak_desktop_scene_dock_item_rect_v1(&metrics, 0u, 0u, &rect) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(dak_desktop_scene_dock_item_rect_v1(&metrics, 17u, 0u, &rect) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(dak_desktop_scene_dock_item_rect_v1(&metrics, 6u, 0u, NULL) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);

    assert(dak_desktop_scene_clamp_window_v1(&metrics, &requested, 320u, 220u, &clamped) == DAK_DESKTOP_SCENE_OK);
    assert(dak_desktop_scene_clamp_window_v1(&metrics, &requested, 0u, 220u, &clamped) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(dak_desktop_scene_clamp_window_v1(&metrics, &requested, 320u, 220u, NULL) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(clamped.x == 0);
    assert(clamped.y >= (int32_t)metrics.work_area_top_px);
    assert((uint32_t)(clamped.x + clamped.width) <= metrics.width_px);
    assert((uint32_t)(clamped.y + clamped.height) <= metrics.height_px - metrics.dock_height_px);

    metrics = calculate(1280u, 720u, 1000u, 10u, 1u, 0u);
    assert(metrics.motion_enabled == 0u);
    assert(metrics.menu_duration_ms == 0u && metrics.window_duration_ms == 0u && metrics.attention_duration_ms == 0u);
    metrics = calculate(1280u, 720u, 1000u, 10u, 0u, 1u);
    assert(metrics.motion_enabled == 0u);

    assert(dak_desktop_scene_calculate_v1(&invalid, &unused) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(dak_desktop_scene_calculate_v1(NULL, &unused) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    assert(dak_desktop_scene_calculate_v1(&invalid, NULL) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    invalid.width_px = 1280u;
    invalid.scale_permille = 749u;
    assert(dak_desktop_scene_calculate_v1(&invalid, &unused) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);
    invalid.scale_permille = 1000u;
    invalid.icon_count = DAK_DESKTOP_SCENE_MAX_ICONS + 1u;
    assert(dak_desktop_scene_calculate_v1(&invalid, &unused) == DAK_DESKTOP_SCENE_INVALID_ARGUMENT);

    puts("DAK desktop scene contracts: PASS");
    return 0;
}
