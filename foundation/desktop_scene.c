#include "desktop_scene.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static uint32_t scale_px(uint32_t base_px, uint32_t scale_permille)
{
    const uint64_t scaled = (uint64_t)base_px * (uint64_t)scale_permille + UINT64_C(500);
    return (uint32_t)(scaled / UINT64_C(1000));
}

static uint32_t min_u32(uint32_t left, uint32_t right)
{
    return left < right ? left : right;
}

static uint32_t max_u32(uint32_t left, uint32_t right)
{
    return left > right ? left : right;
}

static uint32_t ceil_div_u32(uint32_t numerator, uint32_t denominator)
{
    return numerator / denominator + ((numerator % denominator) != 0u ? 1u : 0u);
}

static int metrics_valid(const dak_desktop_scene_metrics_v1 *metrics)
{
    return metrics != NULL
        && metrics->struct_size >= (uint32_t)sizeof(*metrics)
        && metrics->abi_version == DAK_DESKTOP_SCENE_ABI_V1
        && metrics->width_px >= 320u
        && metrics->height_px >= 200u
        && metrics->top_bar_height_px > 0u
        && metrics->dock_height_px > 0u
        && metrics->top_bar_height_px < metrics->height_px
        && metrics->dock_height_px < metrics->height_px - metrics->top_bar_height_px
        && metrics->work_area_top_px == metrics->top_bar_height_px
        && metrics->work_area_height_px == metrics->height_px
            - metrics->top_bar_height_px - metrics->dock_height_px
        && metrics->work_area_height_px > 0u
        && metrics->outer_margin_px <= metrics->width_px / 2u
        && metrics->icon_count <= DAK_DESKTOP_SCENE_MAX_ICONS
        && metrics->icon_columns > 0u
        && metrics->icon_rows == (metrics->icon_count == 0u ? 0u
            : ceil_div_u32(metrics->icon_count, metrics->icon_columns))
        && metrics->icon_cell_width_px > 0u && metrics->icon_cell_width_px <= metrics->width_px
        && metrics->icon_cell_height_px > 0u && metrics->icon_cell_height_px <= metrics->height_px
        && metrics->icon_columns <= 8u
        && metrics->icon_rows <= DAK_DESKTOP_SCENE_MAX_ICONS
        && metrics->dock_item_width_px >= 28u
        && metrics->dock_item_width_px <= metrics->width_px
        && metrics->dock_gap_px <= metrics->width_px
        && metrics->motion_enabled <= 1u
        && ((metrics->motion_enabled == 0u
                && metrics->menu_duration_ms == 0u
                && metrics->window_duration_ms == 0u
                && metrics->attention_duration_ms == 0u)
            || (metrics->motion_enabled == 1u
                && metrics->menu_duration_ms > 0u
                && metrics->window_duration_ms > 0u
                && metrics->attention_duration_ms > 0u));
}

dak_desktop_scene_result dak_desktop_scene_calculate_v1(
    const dak_desktop_scene_input_v1 *input,
    dak_desktop_scene_metrics_v1 *metrics)
{
    uint32_t margin;
    uint32_t top_bar;
    uint32_t dock;
    uint32_t cell_width;
    uint32_t cell_height;
    uint32_t available_width;
    uint32_t columns;
    uint32_t icon_size;

    if (input == NULL || metrics == NULL
        || input->struct_size < (uint32_t)sizeof(*input)
        || input->abi_version != DAK_DESKTOP_SCENE_ABI_V1
        || input->width_px < 320u || input->width_px > 32768u
        || input->height_px < 200u || input->height_px > 32768u
        || input->scale_permille < 750u || input->scale_permille > 2000u
        || input->icon_count > DAK_DESKTOP_SCENE_MAX_ICONS
        || input->reduced_motion > 1u || input->eco_visuals > 1u) {
        return DAK_DESKTOP_SCENE_INVALID_ARGUMENT;
    }

    memset(metrics, 0, sizeof(*metrics));
    margin = min_u32(scale_px(18u, input->scale_permille), min_u32(input->width_px, input->height_px) / 10u);
    top_bar = min_u32(scale_px(48u, input->scale_permille), input->height_px / 5u);
    dock = min_u32(scale_px(82u, input->scale_permille), input->height_px / 4u);
    top_bar = max_u32(top_bar, 28u);
    dock = max_u32(dock, 44u);
    if (top_bar + dock + 48u >= input->height_px) {
        return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;
    }

    cell_width = max_u32(scale_px(96u, input->scale_permille), 64u);
    cell_height = max_u32(scale_px(108u, input->scale_permille), 48u);
    {
        const uint32_t work_height = input->height_px - top_bar - dock;
        const uint32_t maximum_cell_height = work_height > margin * 2u
            ? work_height - margin * 2u : work_height;
        cell_height = min_u32(cell_height, maximum_cell_height);
    }
    icon_size = min_u32(scale_px(52u, input->scale_permille), min_u32(cell_width, cell_height));
    if (cell_height < 48u || icon_size < 24u) return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;
    available_width = input->width_px - min_u32(input->width_px - 1u, margin * 2u);
    columns = available_width / cell_width;
    columns = min_u32(columns, 8u);
    columns = max_u32(columns, 1u);

    metrics->struct_size = (uint32_t)sizeof(*metrics);
    metrics->abi_version = DAK_DESKTOP_SCENE_ABI_V1;
    metrics->width_px = input->width_px;
    metrics->height_px = input->height_px;
    metrics->top_bar_height_px = top_bar;
    metrics->dock_height_px = dock;
    metrics->work_area_top_px = top_bar;
    metrics->work_area_height_px = input->height_px - top_bar - dock;
    metrics->outer_margin_px = margin;
    metrics->icon_cell_width_px = cell_width;
    metrics->icon_cell_height_px = cell_height;
    metrics->icon_size_px = icon_size;
    metrics->icon_count = input->icon_count;
    metrics->icon_columns = columns;
    metrics->icon_rows = input->icon_count == 0u ? 0u : ceil_div_u32(input->icon_count, columns);
    metrics->dock_item_width_px = max_u32(scale_px(58u, input->scale_permille), 32u);
    metrics->dock_gap_px = max_u32(scale_px(10u, input->scale_permille), 4u);
    metrics->motion_enabled = (input->reduced_motion == 0u && input->eco_visuals == 0u) ? 1u : 0u;
    metrics->menu_duration_ms = metrics->motion_enabled != 0u ? 180u : 0u;
    metrics->window_duration_ms = metrics->motion_enabled != 0u ? 220u : 0u;
    metrics->attention_duration_ms = metrics->motion_enabled != 0u ? 320u : 0u;
    return DAK_DESKTOP_SCENE_OK;
}

dak_desktop_scene_result dak_desktop_scene_icon_rect_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    uint32_t icon_index,
    dak_desktop_scene_rect_v1 *rect)
{
    uint32_t column;
    uint32_t row;
    uint64_t x;
    uint64_t y;

    if (!metrics_valid(metrics) || rect == NULL) return DAK_DESKTOP_SCENE_INVALID_ARGUMENT;
    if (icon_index >= metrics->icon_count) return DAK_DESKTOP_SCENE_OUT_OF_RANGE;

    column = icon_index % metrics->icon_columns;
    row = icon_index / metrics->icon_columns;
    x = (uint64_t)metrics->outer_margin_px + (uint64_t)column * metrics->icon_cell_width_px;
    y = (uint64_t)metrics->work_area_top_px + metrics->outer_margin_px + (uint64_t)row * metrics->icon_cell_height_px;
    if (x > (uint64_t)INT32_MAX || y > (uint64_t)INT32_MAX
        || metrics->icon_cell_width_px > (uint32_t)INT32_MAX
        || metrics->icon_cell_height_px > (uint32_t)INT32_MAX
        || y + metrics->icon_cell_height_px
            > (uint64_t)metrics->work_area_top_px + metrics->work_area_height_px) {
        return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;
    }

    rect->x = (int32_t)x;
    rect->y = (int32_t)y;
    rect->width = (int32_t)metrics->icon_cell_width_px;
    rect->height = (int32_t)metrics->icon_cell_height_px;
    return DAK_DESKTOP_SCENE_OK;
}

dak_desktop_scene_result dak_desktop_scene_dock_item_rect_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    uint32_t item_count,
    uint32_t item_index,
    dak_desktop_scene_rect_v1 *rect)
{
    uint32_t gap;
    uint32_t item_width;
    uint32_t available_width;
    uint32_t total_width;
    uint32_t y;
    uint64_t x;

    if (!metrics_valid(metrics) || rect == NULL || item_count == 0u
        || item_count > DAK_DESKTOP_SCENE_MAX_DOCK_ITEMS) {
        return DAK_DESKTOP_SCENE_INVALID_ARGUMENT;
    }
    if (item_index >= item_count) return DAK_DESKTOP_SCENE_OUT_OF_RANGE;

    gap = metrics->dock_gap_px;
    available_width = metrics->width_px - min_u32(metrics->width_px - 1u, metrics->outer_margin_px * 2u);
    item_width = metrics->dock_item_width_px;
    if (item_count > 1u && item_width * item_count + gap * (item_count - 1u) > available_width) {
        const uint32_t gap_budget = gap * (item_count - 1u);
        if (gap_budget >= available_width) return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;
        item_width = (available_width - gap_budget) / item_count;
    }
    if (item_width < 28u) return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;

    total_width = item_width * item_count + gap * (item_count - 1u);
    x = (uint64_t)(metrics->width_px - total_width) / 2u
        + (uint64_t)item_index * (item_width + gap);
    y = metrics->height_px - metrics->dock_height_px + (metrics->dock_height_px - min_u32(metrics->dock_height_px, item_width)) / 2u;
    if (x > (uint64_t)INT32_MAX || y > (uint32_t)INT32_MAX) return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;

    rect->x = (int32_t)x;
    rect->y = (int32_t)y;
    rect->width = (int32_t)item_width;
    rect->height = (int32_t)min_u32(metrics->dock_height_px, item_width);
    return DAK_DESKTOP_SCENE_OK;
}

dak_desktop_scene_result dak_desktop_scene_clamp_window_v1(
    const dak_desktop_scene_metrics_v1 *metrics,
    const dak_desktop_scene_rect_v1 *requested,
    uint32_t minimum_width_px,
    uint32_t minimum_height_px,
    dak_desktop_scene_rect_v1 *clamped)
{
    int64_t x;
    int64_t y;
    uint32_t width;
    uint32_t height;
    uint32_t work_bottom;
    uint32_t work_width;
    uint32_t work_height;

    if (!metrics_valid(metrics) || requested == NULL || clamped == NULL
        || requested->width <= 0 || requested->height <= 0
        || minimum_width_px == 0u || minimum_height_px == 0u) {
        return DAK_DESKTOP_SCENE_INVALID_ARGUMENT;
    }

    work_bottom = metrics->height_px - metrics->dock_height_px;
    work_width = metrics->width_px;
    work_height = work_bottom - metrics->work_area_top_px;
    if (minimum_width_px > work_width || minimum_height_px > work_height) {
        return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;
    }

    width = min_u32((uint32_t)requested->width, work_width);
    height = min_u32((uint32_t)requested->height, work_height);
    width = max_u32(width, minimum_width_px);
    height = max_u32(height, minimum_height_px);
    x = requested->x;
    y = requested->y;
    if (x < 0) x = 0;
    if (y < (int64_t)metrics->work_area_top_px) y = (int64_t)metrics->work_area_top_px;
    if (x + width > (int64_t)work_width) x = (int64_t)work_width - width;
    if (y + height > (int64_t)work_bottom) y = (int64_t)work_bottom - height;
    if (x < 0 || y < 0 || x > INT32_MAX || y > INT32_MAX) return DAK_DESKTOP_SCENE_UNAVAILABLE_SPACE;

    clamped->x = (int32_t)x;
    clamped->y = (int32_t)y;
    clamped->width = (int32_t)width;
    clamped->height = (int32_t)height;
    return DAK_DESKTOP_SCENE_OK;
}
