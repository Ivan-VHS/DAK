#include "dak/ui_foundry_layout.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define DAK_UI_MAX_GRID_COLUMNS 32u
#define DAK_UI_EPSILON 0.0001f
#define DAK_UI_MAX_GEOMETRY 32768.0f
#define DAK_UI_MIN_ASPECT_RATIO (1.0f / 16.0f)
#define DAK_UI_MAX_ASPECT_RATIO 16.0f

static int finite_nonnegative(float value)
{
    return isfinite(value) && value >= 0.0f;
}

static float clamp_dimension(float value, float minimum, float maximum)
{
    if (value < minimum) value = minimum;
    if (maximum > 0.0f && value > maximum) value = maximum;
    return value;
}

static int valid_node(const dak_ui_node *node)
{
    if (node->flow < DAK_UI_FLOW_STACK || node->flow > DAK_UI_FLOW_GRID ||
        node->align < DAK_UI_ALIGN_STRETCH || node->align > DAK_UI_ALIGN_END ||
        node->justify < DAK_UI_JUSTIFY_START || node->justify > DAK_UI_JUSTIFY_SPACE_BETWEEN) {
        return 0;
    }
    if (node->grid_columns > DAK_UI_MAX_GRID_COLUMNS) return 0;

    const float values[] = {
        node->preferred_width, node->preferred_height,
        node->intrinsic_width, node->intrinsic_height,
        node->min_width, node->min_height, node->max_width, node->max_height,
        node->grow, node->shrink, node->gap,
        node->padding_top, node->padding_right, node->padding_bottom, node->padding_left,
        node->offset_x, node->offset_y, node->aspect_ratio
    };
    for (size_t i = 0u; i < sizeof(values) / sizeof(values[0]); ++i) {
        if (!isfinite(values[i])) return 0;
    }

    if (!finite_nonnegative(node->preferred_width) ||
        !finite_nonnegative(node->preferred_height) ||
        !finite_nonnegative(node->intrinsic_width) ||
        !finite_nonnegative(node->intrinsic_height) ||
        !finite_nonnegative(node->min_width) ||
        !finite_nonnegative(node->min_height) ||
        !finite_nonnegative(node->max_width) ||
        !finite_nonnegative(node->max_height) ||
        !finite_nonnegative(node->grow) ||
        !finite_nonnegative(node->shrink) ||
        !finite_nonnegative(node->gap) ||
        !finite_nonnegative(node->padding_top) ||
        !finite_nonnegative(node->padding_right) ||
        !finite_nonnegative(node->padding_bottom) ||
        !finite_nonnegative(node->padding_left) ||
        !finite_nonnegative(node->aspect_ratio)) {
        return 0;
    }

    const float bounded_values[] = {
        node->preferred_width, node->preferred_height,
        node->intrinsic_width, node->intrinsic_height,
        node->min_width, node->min_height, node->max_width, node->max_height,
        node->grow, node->shrink, node->gap,
        node->padding_top, node->padding_right, node->padding_bottom, node->padding_left
    };
    for (size_t i = 0u; i < sizeof(bounded_values) / sizeof(bounded_values[0]); ++i) {
        if (bounded_values[i] > DAK_UI_MAX_GEOMETRY) return 0;
    }
    if (fabsf(node->offset_x) > DAK_UI_MAX_GEOMETRY ||
        fabsf(node->offset_y) > DAK_UI_MAX_GEOMETRY ||
        (node->aspect_ratio > 0.0f &&
         (node->aspect_ratio < DAK_UI_MIN_ASPECT_RATIO ||
          node->aspect_ratio > DAK_UI_MAX_ASPECT_RATIO))) {
        return 0;
    }
    if ((node->max_width > 0.0f && node->max_width < node->min_width) ||
        (node->max_height > 0.0f && node->max_height < node->min_height)) {
        return 0;
    }
    return 1;
}

static uint32_t collect_children(
    const dak_ui_node *nodes,
    uint32_t node_count,
    uint32_t parent,
    uint32_t *children)
{
    uint32_t count = 0u;
    for (uint32_t i = parent + 1u; i < node_count; ++i) {
        if (nodes[i].parent_index == parent) children[count++] = i;
    }
    return count;
}

static void apply_aspect_ratio(float ratio, float *width, float *height)
{
    if (ratio <= 0.0f || *width <= 0.0f || *height <= 0.0f) return;
    if ((*width / *height) > ratio) *width = *height * ratio;
    else *height = *width / ratio;
}

static float aligned_offset(dak_ui_align align, float available, float used)
{
    const float difference = available - used;
    if (align == DAK_UI_ALIGN_CENTER) return difference * 0.5f;
    if (align == DAK_UI_ALIGN_END) return difference;
    return 0.0f;
}

static float justify_offset(dak_ui_justify justify, float remaining)
{
    if (justify == DAK_UI_JUSTIFY_CENTER) return remaining * 0.5f;
    if (justify == DAK_UI_JUSTIFY_END) return remaining;
    return 0.0f;
}

static void distribute_flex(
    const dak_ui_node *nodes,
    const uint32_t *children,
    uint32_t child_count,
    float available,
    int horizontal,
    float *sizes)
{
    float used = 0.0f;
    for (uint32_t i = 0u; i < child_count; ++i) used += sizes[i];
    float remaining = available - used;

    for (uint32_t pass = 0u; pass < child_count && fabsf(remaining) > DAK_UI_EPSILON; ++pass) {
        float weight_total = 0.0f;
        for (uint32_t i = 0u; i < child_count; ++i) {
            const dak_ui_node *child = &nodes[children[i]];
            const float minimum = horizontal ? child->min_width : child->min_height;
            const float maximum = horizontal ? child->max_width : child->max_height;
            if (remaining > 0.0f) {
                if (child->grow > 0.0f && (maximum <= 0.0f || sizes[i] < maximum - DAK_UI_EPSILON))
                    weight_total += child->grow;
            } else if (child->shrink > 0.0f && sizes[i] > minimum + DAK_UI_EPSILON) {
                weight_total += child->shrink * sizes[i];
            }
        }
        if (weight_total <= 0.0f) break;

        float consumed = 0.0f;
        for (uint32_t i = 0u; i < child_count; ++i) {
            const dak_ui_node *child = &nodes[children[i]];
            const float minimum = horizontal ? child->min_width : child->min_height;
            const float maximum = horizontal ? child->max_width : child->max_height;
            float weight = 0.0f;
            if (remaining > 0.0f) {
                if (child->grow > 0.0f && (maximum <= 0.0f || sizes[i] < maximum - DAK_UI_EPSILON))
                    weight = child->grow;
            } else if (child->shrink > 0.0f && sizes[i] > minimum + DAK_UI_EPSILON) {
                weight = child->shrink * sizes[i];
            }
            if (weight <= 0.0f) continue;

            const float before = sizes[i];
            sizes[i] = clamp_dimension(before + remaining * (weight / weight_total), minimum, maximum);
            consumed += sizes[i] - before;
        }
        if (fabsf(consumed) <= DAK_UI_EPSILON) break;
        remaining -= consumed;
    }
}

static void set_result(
    dak_ui_layout_result *result,
    float x,
    float y,
    float width,
    float height,
    float scale)
{
    const long pixel_x = lroundf(x * scale);
    const long pixel_y = lroundf(y * scale);
    const long pixel_right = lroundf((x + width) * scale);
    const long pixel_bottom = lroundf((y + height) * scale);
    result->x = x;
    result->y = y;
    result->width = width;
    result->height = height;
    result->pixel_x = (int32_t)pixel_x;
    result->pixel_y = (int32_t)pixel_y;
    result->pixel_width = (int32_t)(pixel_right - pixel_x);
    result->pixel_height = (int32_t)(pixel_bottom - pixel_y);
}

static void arrange_node(
    const dak_ui_node *nodes,
    const float *measured_width,
    const float *measured_height,
    uint32_t node_count,
    uint32_t parent_index,
    const dak_ui_layout_result *parent_result,
    dak_ui_layout_result *results,
    float scale)
{
    uint32_t children[DAK_UI_FOUNDRY_MAX_NODES];
    const uint32_t child_count = collect_children(nodes, node_count, parent_index, children);
    if (child_count == 0u) return;

    const dak_ui_node *parent = &nodes[parent_index];
    const float inner_x = parent_result->x + parent->padding_left;
    const float inner_y = parent_result->y + parent->padding_top;
    const float inner_width = fmaxf(0.0f, parent_result->width - parent->padding_left - parent->padding_right);
    const float inner_height = fmaxf(0.0f, parent_result->height - parent->padding_top - parent->padding_bottom);

    if (parent->flow == DAK_UI_FLOW_ROW || parent->flow == DAK_UI_FLOW_COLUMN) {
        const int horizontal = parent->flow == DAK_UI_FLOW_ROW;
        const float main_available = horizontal ? inner_width : inner_height;
        const float cross_available = horizontal ? inner_height : inner_width;
        const float total_gap = parent->gap * (float)(child_count - 1u);
        const float main_space = fmaxf(0.0f, main_available - total_gap);
        float sizes[DAK_UI_FOUNDRY_MAX_NODES];
        float cross_sizes[DAK_UI_FOUNDRY_MAX_NODES];
        float used_main = 0.0f;

        for (uint32_t i = 0u; i < child_count; ++i) {
            const uint32_t child_index = children[i];
            const dak_ui_node *child = &nodes[child_index];
            const float measured_main = horizontal ? measured_width[child_index] : measured_height[child_index];
            const float measured_cross = horizontal ? measured_height[child_index] : measured_width[child_index];
            const float min_main = horizontal ? child->min_width : child->min_height;
            const float max_main = horizontal ? child->max_width : child->max_height;
            const float min_cross = horizontal ? child->min_height : child->min_width;
            const float max_cross = horizontal ? child->max_height : child->max_width;
            sizes[i] = clamp_dimension(measured_main, min_main, max_main);
            cross_sizes[i] = child->align == DAK_UI_ALIGN_STRETCH
                ? clamp_dimension(cross_available, min_cross, max_cross)
                : clamp_dimension(measured_cross, min_cross, max_cross);
            used_main += sizes[i];
        }

        distribute_flex(nodes, children, child_count, main_space, horizontal, sizes);
        used_main = 0.0f;
        for (uint32_t i = 0u; i < child_count; ++i) used_main += sizes[i];
        const float remaining = main_space - used_main;
        const float leading = justify_offset(parent->justify, remaining);
        const float extra_gap = parent->justify == DAK_UI_JUSTIFY_SPACE_BETWEEN &&
            child_count > 1u && remaining > 0.0f
            ? remaining / (float)(child_count - 1u) : 0.0f;

        float cursor = (horizontal ? inner_x : inner_y) + leading;
        for (uint32_t i = 0u; i < child_count; ++i) {
            const uint32_t child_index = children[i];
            const dak_ui_node *child = &nodes[child_index];
            float width = horizontal ? sizes[i] : cross_sizes[i];
            float height = horizontal ? cross_sizes[i] : sizes[i];
            apply_aspect_ratio(child->aspect_ratio, &width, &height);
            const float cross_offset = aligned_offset(child->align, cross_available,
                                                       horizontal ? height : width);
            const float x = horizontal ? cursor + child->offset_x : inner_x + cross_offset + child->offset_x;
            const float y = horizontal ? inner_y + cross_offset + child->offset_y : cursor + child->offset_y;
            set_result(&results[child_index], x, y, width, height, scale);
            cursor += sizes[i] + parent->gap + extra_gap;
        }
    } else if (parent->flow == DAK_UI_FLOW_GRID) {
        const uint32_t columns = parent->grid_columns == 0u ? 2u : parent->grid_columns;
        const uint32_t rows = (child_count + columns - 1u) / columns;
        const float cell_width = fmaxf(0.0f,
            (inner_width - parent->gap * (float)(columns - 1u)) / (float)columns);
        float row_heights[DAK_UI_FOUNDRY_MAX_NODES];
        for (uint32_t row = 0u; row < rows; ++row) row_heights[row] = 0.0f;
        for (uint32_t i = 0u; i < child_count; ++i) {
            const uint32_t row = i / columns;
            const uint32_t child_index = children[i];
            if (measured_height[child_index] > row_heights[row])
                row_heights[row] = measured_height[child_index];
        }

        float used_height = parent->gap * (float)(rows - 1u);
        for (uint32_t row = 0u; row < rows; ++row) used_height += row_heights[row];
        if (used_height < inner_height && rows > 0u) {
            const float addition = (inner_height - used_height) / (float)rows;
            for (uint32_t row = 0u; row < rows; ++row) row_heights[row] += addition;
        }

        float row_y = inner_y;
        for (uint32_t row = 0u; row < rows; ++row) {
            for (uint32_t column = 0u; column < columns; ++column) {
                const uint32_t child_offset = row * columns + column;
                if (child_offset >= child_count) break;
                const uint32_t child_index = children[child_offset];
                const dak_ui_node *child = &nodes[child_index];
                float width = clamp_dimension(cell_width, child->min_width, child->max_width);
                float height = child->align == DAK_UI_ALIGN_STRETCH
                    ? clamp_dimension(row_heights[row], child->min_height, child->max_height)
                    : clamp_dimension(measured_height[child_index], child->min_height, child->max_height);
                apply_aspect_ratio(child->aspect_ratio, &width, &height);
                const float x = inner_x + (float)column * (cell_width + parent->gap) +
                    aligned_offset(child->align, cell_width, width) + child->offset_x;
                const float y = row_y + aligned_offset(child->align, row_heights[row], height) + child->offset_y;
                set_result(&results[child_index], x, y, width, height, scale);
            }
            row_y += row_heights[row] + parent->gap;
        }
    } else {
        for (uint32_t i = 0u; i < child_count; ++i) {
            const uint32_t child_index = children[i];
            const dak_ui_node *child = &nodes[child_index];
            float width = child->align == DAK_UI_ALIGN_STRETCH
                ? clamp_dimension(inner_width, child->min_width, child->max_width)
                : clamp_dimension(measured_width[child_index], child->min_width, child->max_width);
            float height = child->align == DAK_UI_ALIGN_STRETCH
                ? clamp_dimension(inner_height, child->min_height, child->max_height)
                : clamp_dimension(measured_height[child_index], child->min_height, child->max_height);
            apply_aspect_ratio(child->aspect_ratio, &width, &height);
            const float x = inner_x + aligned_offset(child->align, inner_width, width) + child->offset_x;
            const float y = inner_y + aligned_offset(child->align, inner_height, height) + child->offset_y;
            set_result(&results[child_index], x, y, width, height, scale);
        }
    }
}

static void measure_nodes(
    const dak_ui_node *nodes,
    uint32_t node_count,
    float *measured_width,
    float *measured_height)
{
    for (uint32_t reverse = node_count; reverse > 0u; --reverse) {
        const uint32_t index = reverse - 1u;
        const dak_ui_node *node = &nodes[index];
        uint32_t children[DAK_UI_FOUNDRY_MAX_NODES];
        const uint32_t child_count = collect_children(nodes, node_count, index, children);
        float content_width = 0.0f;
        float content_height = 0.0f;

        if (child_count > 0u) {
            if (node->flow == DAK_UI_FLOW_ROW) {
                for (uint32_t i = 0u; i < child_count; ++i) {
                    content_width += measured_width[children[i]];
                    if (measured_height[children[i]] > content_height)
                        content_height = measured_height[children[i]];
                }
                content_width += node->gap * (float)(child_count - 1u);
            } else if (node->flow == DAK_UI_FLOW_COLUMN) {
                for (uint32_t i = 0u; i < child_count; ++i) {
                    content_height += measured_height[children[i]];
                    if (measured_width[children[i]] > content_width)
                        content_width = measured_width[children[i]];
                }
                content_height += node->gap * (float)(child_count - 1u);
            } else if (node->flow == DAK_UI_FLOW_GRID) {
                const uint32_t columns = node->grid_columns == 0u ? 2u : node->grid_columns;
                const uint32_t rows = (child_count + columns - 1u) / columns;
                float column_widths[DAK_UI_MAX_GRID_COLUMNS];
                float row_heights[DAK_UI_FOUNDRY_MAX_NODES];
                for (uint32_t i = 0u; i < columns; ++i) column_widths[i] = 0.0f;
                for (uint32_t i = 0u; i < rows; ++i) row_heights[i] = 0.0f;
                for (uint32_t i = 0u; i < child_count; ++i) {
                    const uint32_t child = children[i];
                    const uint32_t column = i % columns;
                    const uint32_t row = i / columns;
                    if (measured_width[child] > column_widths[column])
                        column_widths[column] = measured_width[child];
                    if (measured_height[child] > row_heights[row])
                        row_heights[row] = measured_height[child];
                }
                for (uint32_t i = 0u; i < columns; ++i) content_width += column_widths[i];
                for (uint32_t i = 0u; i < rows; ++i) content_height += row_heights[i];
                content_width += node->gap * (float)(columns - 1u);
                content_height += node->gap * (float)(rows - 1u);
            } else {
                for (uint32_t i = 0u; i < child_count; ++i) {
                    if (measured_width[children[i]] > content_width)
                        content_width = measured_width[children[i]];
                    if (measured_height[children[i]] > content_height)
                        content_height = measured_height[children[i]];
                }
            }
        }

        const float natural_width = fmaxf(node->intrinsic_width,
            content_width + node->padding_left + node->padding_right);
        const float natural_height = fmaxf(node->intrinsic_height,
            content_height + node->padding_top + node->padding_bottom);
        const float width = node->preferred_width > 0.0f ? node->preferred_width : natural_width;
        const float height = node->preferred_height > 0.0f ? node->preferred_height : natural_height;
        measured_width[index] = clamp_dimension(width, node->min_width, node->max_width);
        measured_height[index] = clamp_dimension(height, node->min_height, node->max_height);
    }
}

static int valid_viewport(const dak_ui_viewport *viewport)
{
    const float values[] = {
        viewport->width, viewport->height, viewport->scale,
        viewport->safe_left, viewport->safe_top,
        viewport->safe_right, viewport->safe_bottom
    };
    for (size_t i = 0u; i < sizeof(values) / sizeof(values[0]); ++i) {
        if (!isfinite(values[i])) return 0;
    }
    if (viewport->width <= 0.0f || viewport->height <= 0.0f ||
        viewport->width > DAK_UI_MAX_GEOMETRY || viewport->height > DAK_UI_MAX_GEOMETRY ||
        viewport->scale <= 0.0f || viewport->scale > 8.0f ||
        !finite_nonnegative(viewport->safe_left) || !finite_nonnegative(viewport->safe_top) ||
        !finite_nonnegative(viewport->safe_right) || !finite_nonnegative(viewport->safe_bottom)) {
        return 0;
    }
    if (viewport->safe_left + viewport->safe_right >= viewport->width ||
        viewport->safe_top + viewport->safe_bottom >= viewport->height) {
        return 0;
    }
    return 1;
}

dak_ui_error dak_ui_foundry_layout(
    const dak_ui_node *nodes,
    uint32_t node_count,
    const dak_ui_viewport *viewport,
    dak_ui_layout_result *output,
    uint32_t output_capacity)
{
    if (nodes == NULL || viewport == NULL || output == NULL || node_count == 0u)
        return DAK_UI_ERR_ARGUMENT;
    if (node_count > DAK_UI_FOUNDRY_MAX_NODES) return DAK_UI_ERR_LIMIT;
    if (output_capacity < node_count) return DAK_UI_ERR_CAPACITY;
    if (!valid_viewport(viewport)) return DAK_UI_ERR_VIEWPORT;

    if (nodes[0].parent_index != DAK_UI_NO_PARENT) return DAK_UI_ERR_TREE;
    for (uint32_t i = 0u; i < node_count; ++i) {
        if (!valid_node(&nodes[i])) return DAK_UI_ERR_GEOMETRY;
        if (i > 0u && nodes[i].parent_index >= i) return DAK_UI_ERR_TREE;
    }

    float measured_width[DAK_UI_FOUNDRY_MAX_NODES];
    float measured_height[DAK_UI_FOUNDRY_MAX_NODES];
    dak_ui_layout_result temporary[DAK_UI_FOUNDRY_MAX_NODES];
    measure_nodes(nodes, node_count, measured_width, measured_height);

    const float root_width = viewport->width - viewport->safe_left - viewport->safe_right;
    const float root_height = viewport->height - viewport->safe_top - viewport->safe_bottom;
    const long pixel_x = lroundf(viewport->safe_left * viewport->scale);
    const long pixel_y = lroundf(viewport->safe_top * viewport->scale);
    const long pixel_right = lroundf((viewport->safe_left + root_width) * viewport->scale);
    const long pixel_bottom = lroundf((viewport->safe_top + root_height) * viewport->scale);
    temporary[0].x = viewport->safe_left;
    temporary[0].y = viewport->safe_top;
    temporary[0].width = root_width;
    temporary[0].height = root_height;
    temporary[0].pixel_x = (int32_t)pixel_x;
    temporary[0].pixel_y = (int32_t)pixel_y;
    temporary[0].pixel_width = (int32_t)(pixel_right - pixel_x);
    temporary[0].pixel_height = (int32_t)(pixel_bottom - pixel_y);

    for (uint32_t i = 0u; i < node_count; ++i) {
        arrange_node(nodes, measured_width, measured_height, node_count, i,
                     &temporary[i], temporary, viewport->scale);
    }

    memcpy(output, temporary, sizeof(temporary[0]) * node_count);
    return DAK_UI_OK;
}

const char *dak_ui_foundry_error_string(dak_ui_error error)
{
    switch (error) {
    case DAK_UI_OK: return "success";
    case DAK_UI_ERR_ARGUMENT: return "invalid argument";
    case DAK_UI_ERR_LIMIT: return "node limit exceeded";
    case DAK_UI_ERR_TREE: return "invalid scene tree";
    case DAK_UI_ERR_GEOMETRY: return "invalid node geometry";
    case DAK_UI_ERR_VIEWPORT: return "invalid viewport";
    case DAK_UI_ERR_CAPACITY: return "output capacity is too small";
    default: return "unknown layout error";
    }
}
