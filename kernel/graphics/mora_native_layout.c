#include "mora_native_layout.h"

static dak_mora_fixed clamp_fixed(
    dak_mora_fixed value,
    dak_mora_fixed minimum,
    dak_mora_fixed maximum
)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static int fixed_range_valid(dak_mora_fixed value, dak_mora_fixed maximum)
{
    return value >= 0 && value <= maximum;
}

static int node_valid(const dak_mora_native_layout_node *node, uint32_t index)
{
    if (node->flow > (uint8_t)DAK_MORA_NATIVE_FLOW_COLUMN ||
        node->align > (uint8_t)DAK_MORA_NATIVE_ALIGN_STRETCH ||
        node->reserved != 0U) {
        return 0;
    }

    if (index == 0U) {
        if (node->parent_index != DAK_MORA_NATIVE_LAYOUT_NO_PARENT) return 0;
    } else if ((uint32_t)node->parent_index >= index) {
        return 0;
    }

    if (!fixed_range_valid(node->min_width, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->preferred_width, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->max_width, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->min_height, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->preferred_height, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->max_height, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(node->gap, DAK_MORA_NATIVE_LAYOUT_MAX_GAP) ||
        !fixed_range_valid(node->padding, DAK_MORA_NATIVE_LAYOUT_MAX_PADDING)) {
        return 0;
    }

    if (node->min_width > node->max_width ||
        node->min_height > node->max_height) {
        return 0;
    }

    return 1;
}

static dak_mora_native_layout_status validate_inputs(
    const dak_mora_native_layout_node *nodes,
    uint32_t node_count,
    const dak_mora_native_viewport *viewport,
    dak_mora_native_layout_result *results,
    uint32_t result_capacity
)
{
    uint32_t index;

    if (nodes == (const dak_mora_native_layout_node *)0 ||
        viewport == (const dak_mora_native_viewport *)0 ||
        results == (dak_mora_native_layout_result *)0 ||
        node_count == 0U) {
        return DAK_MORA_NATIVE_LAYOUT_INVALID_ARGUMENT;
    }

    if (node_count > DAK_MORA_NATIVE_LAYOUT_MAX_NODES) {
        return DAK_MORA_NATIVE_LAYOUT_LIMIT;
    }
    if (result_capacity < node_count) {
        return DAK_MORA_NATIVE_LAYOUT_CAPACITY;
    }
    if (!fixed_range_valid(viewport->width, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        !fixed_range_valid(viewport->height, DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT) ||
        viewport->width == 0 || viewport->height == 0) {
        return DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY;
    }

    for (index = 0U; index < node_count; ++index) {
        if (!node_valid(&nodes[index], index)) {
            return index == 0U
                ? DAK_MORA_NATIVE_LAYOUT_INVALID_TREE
                : (nodes[index].parent_index >= index
                    ? DAK_MORA_NATIVE_LAYOUT_INVALID_TREE
                    : DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY);
        }
    }

    if (viewport->width < nodes[0].min_width ||
        viewport->width > nodes[0].max_width ||
        viewport->height < nodes[0].min_height ||
        viewport->height > nodes[0].max_height) {
        return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
    }

    return DAK_MORA_NATIVE_LAYOUT_OK;
}

static dak_mora_native_layout_status inner_bounds(
    const dak_mora_native_layout_node *parent,
    const dak_mora_native_layout_result *parent_result,
    dak_mora_fixed *inner_x,
    dak_mora_fixed *inner_y,
    dak_mora_fixed *inner_width,
    dak_mora_fixed *inner_height
)
{
    const dak_mora_fixed inset = parent->padding;

    if (inset > parent_result->width / 2 ||
        inset > parent_result->height / 2) {
        return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
    }

    *inner_x = parent_result->x + inset;
    *inner_y = parent_result->y + inset;
    *inner_width = parent_result->width - inset - inset;
    *inner_height = parent_result->height - inset - inset;
    return DAK_MORA_NATIVE_LAYOUT_OK;
}

static dak_mora_native_layout_status aligned_extent(
    dak_mora_fixed available,
    dak_mora_fixed minimum,
    dak_mora_fixed preferred,
    dak_mora_fixed maximum,
    uint8_t align,
    dak_mora_fixed *extent,
    dak_mora_fixed *offset
)
{
    dak_mora_fixed selected;

    if (align == (uint8_t)DAK_MORA_NATIVE_ALIGN_STRETCH) {
        if (available < minimum) return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
        selected = available < maximum ? available : maximum;
        if (selected < minimum) return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
        *extent = selected;
        *offset = 0;
        return DAK_MORA_NATIVE_LAYOUT_OK;
    }

    selected = clamp_fixed(preferred, minimum, maximum);
    if (selected > available) return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;

    *extent = selected;
    if (align == (uint8_t)DAK_MORA_NATIVE_ALIGN_CENTER) {
        *offset = (available - selected) / 2;
    } else if (align == (uint8_t)DAK_MORA_NATIVE_ALIGN_END) {
        *offset = available - selected;
    } else {
        *offset = 0;
    }
    return DAK_MORA_NATIVE_LAYOUT_OK;
}

static dak_mora_native_layout_status layout_stack_child(
    const dak_mora_native_layout_node *child,
    dak_mora_fixed inner_x,
    dak_mora_fixed inner_y,
    dak_mora_fixed inner_width,
    dak_mora_fixed inner_height,
    dak_mora_native_layout_result *child_result
)
{
    dak_mora_fixed offset_x;
    dak_mora_fixed offset_y;
    dak_mora_native_layout_status status;

    status = aligned_extent(inner_width, child->min_width,
        child->preferred_width, child->max_width, child->align,
        &child_result->width, &offset_x);
    if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;

    status = aligned_extent(inner_height, child->min_height,
        child->preferred_height, child->max_height, child->align,
        &child_result->height, &offset_y);
    if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;

    child_result->x = inner_x + offset_x;
    child_result->y = inner_y + offset_y;
    return DAK_MORA_NATIVE_LAYOUT_OK;
}

static dak_mora_native_layout_status layout_flow_children(
    const dak_mora_native_layout_node *nodes,
    const uint16_t *children,
    uint32_t child_count,
    const dak_mora_native_layout_node *parent,
    dak_mora_fixed inner_x,
    dak_mora_fixed inner_y,
    dak_mora_fixed inner_width,
    dak_mora_fixed inner_height,
    dak_mora_native_layout_result *staged
)
{
    dak_mora_fixed main_available;
    dak_mora_fixed cross_available;
    dak_mora_fixed main_sizes[DAK_MORA_NATIVE_LAYOUT_MAX_NODES];
    dak_mora_fixed cross_sizes[DAK_MORA_NATIVE_LAYOUT_MAX_NODES];
    dak_mora_fixed base_total = 0;
    dak_mora_fixed gap_total = 0;
    dak_mora_fixed free_space;
    uint64_t weight_total = 0U;
    dak_mora_fixed cursor;
    uint32_t index;
    const int row = parent->flow == (uint8_t)DAK_MORA_NATIVE_FLOW_ROW;

    main_available = row ? inner_width : inner_height;
    cross_available = row ? inner_height : inner_width;

    for (index = 0U; index < child_count; ++index) {
        const dak_mora_native_layout_node *child = &nodes[children[index]];
        const dak_mora_fixed minimum_main = row ? child->min_width : child->min_height;
        const dak_mora_fixed preferred_main = row ? child->preferred_width : child->preferred_height;
        const dak_mora_fixed maximum_main = row ? child->max_width : child->max_height;
        const dak_mora_fixed minimum_cross = row ? child->min_height : child->min_width;
        const dak_mora_fixed preferred_cross = row ? child->preferred_height : child->preferred_width;
        const dak_mora_fixed maximum_cross = row ? child->max_height : child->max_width;
        dak_mora_native_layout_status status;

        main_sizes[index] = clamp_fixed(preferred_main, minimum_main, maximum_main);
        status = aligned_extent(cross_available, minimum_cross,
            preferred_cross, maximum_cross, child->align,
            &cross_sizes[index], &(dak_mora_fixed){0});
        if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;

        if (main_sizes[index] > main_available - base_total) {
            return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
        }
        base_total += main_sizes[index];
        weight_total += (uint64_t)child->grow_weight;
    }

    if (child_count > 1U) {
        const uint32_t gap_count = child_count - 1U;
        if (parent->gap != 0 &&
            (dak_mora_fixed)gap_count > main_available / parent->gap) {
            return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
        }
        gap_total = parent->gap * (dak_mora_fixed)gap_count;
    }
    if (gap_total > main_available - base_total) {
        return DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE;
    }

    free_space = main_available - base_total - gap_total;
    if (weight_total != 0U && free_space > 0) {
        for (index = 0U; index < child_count; ++index) {
            const dak_mora_native_layout_node *child = &nodes[children[index]];
            const dak_mora_fixed maximum_main = row ? child->max_width : child->max_height;
            const uint64_t share = ((uint64_t)free_space *
                (uint64_t)child->grow_weight) / weight_total;
            const dak_mora_fixed remaining = maximum_main - main_sizes[index];
            const dak_mora_fixed addition = share > (uint64_t)remaining
                ? remaining : (dak_mora_fixed)share;
            main_sizes[index] += addition;
        }
    }

    cursor = row ? inner_x : inner_y;
    for (index = 0U; index < child_count; ++index) {
        const uint16_t child_index = children[index];
        dak_mora_native_layout_result *child_result = &staged[child_index];
        dak_mora_fixed cross_offset = 0;
        const dak_mora_native_layout_node *child = &nodes[child_index];

        if (row) {
            child_result->x = cursor;
            child_result->y = inner_y + cross_offset;
            child_result->width = main_sizes[index];
            child_result->height = cross_sizes[index];
            if (child->align == (uint8_t)DAK_MORA_NATIVE_ALIGN_CENTER) {
                child_result->y += (cross_available - cross_sizes[index]) / 2;
            } else if (child->align == (uint8_t)DAK_MORA_NATIVE_ALIGN_END) {
                child_result->y += cross_available - cross_sizes[index];
            }
        } else {
            child_result->x = inner_x + cross_offset;
            child_result->y = cursor;
            child_result->width = cross_sizes[index];
            child_result->height = main_sizes[index];
            if (child->align == (uint8_t)DAK_MORA_NATIVE_ALIGN_CENTER) {
                child_result->x += (cross_available - cross_sizes[index]) / 2;
            } else if (child->align == (uint8_t)DAK_MORA_NATIVE_ALIGN_END) {
                child_result->x += cross_available - cross_sizes[index];
            }
        }

        cursor += main_sizes[index];
        if (index + 1U < child_count) cursor += parent->gap;
    }

    return DAK_MORA_NATIVE_LAYOUT_OK;
}

dak_mora_native_layout_status dak_mora_native_layout_compute(
    const dak_mora_native_layout_node *nodes,
    uint32_t node_count,
    const dak_mora_native_viewport *viewport,
    dak_mora_native_layout_result *results,
    uint32_t result_capacity
)
{
    dak_mora_native_layout_result staged[DAK_MORA_NATIVE_LAYOUT_MAX_NODES];
    uint16_t children[DAK_MORA_NATIVE_LAYOUT_MAX_NODES];
    dak_mora_native_layout_status status;
    uint32_t parent_index;

    status = validate_inputs(nodes, node_count, viewport, results, result_capacity);
    if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;

    staged[0].x = 0;
    staged[0].y = 0;
    staged[0].width = viewport->width;
    staged[0].height = viewport->height;

    for (parent_index = 0U; parent_index < node_count; ++parent_index) {
        const dak_mora_native_layout_node *parent = &nodes[parent_index];
        const dak_mora_native_layout_result *parent_result = &staged[parent_index];
        dak_mora_fixed inner_x;
        dak_mora_fixed inner_y;
        dak_mora_fixed inner_width;
        dak_mora_fixed inner_height;
        uint32_t child_count = 0U;
        uint32_t index;

        for (index = parent_index + 1U; index < node_count; ++index) {
            if (nodes[index].parent_index == (uint16_t)parent_index) {
                children[child_count] = (uint16_t)index;
                ++child_count;
            }
        }
        if (child_count == 0U) continue;

        status = inner_bounds(parent, parent_result,
            &inner_x, &inner_y, &inner_width, &inner_height);
        if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;

        if (parent->flow == (uint8_t)DAK_MORA_NATIVE_FLOW_STACK) {
            for (index = 0U; index < child_count; ++index) {
                const uint16_t child_index = children[index];
                status = layout_stack_child(&nodes[child_index],
                    inner_x, inner_y, inner_width, inner_height,
                    &staged[child_index]);
                if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;
            }
        } else {
            status = layout_flow_children(nodes, children, child_count, parent,
                inner_x, inner_y, inner_width, inner_height, staged);
            if (status != DAK_MORA_NATIVE_LAYOUT_OK) return status;
        }
    }

    for (parent_index = 0U; parent_index < node_count; ++parent_index) {
        results[parent_index] = staged[parent_index];
    }
    return DAK_MORA_NATIVE_LAYOUT_OK;
}

const char *dak_mora_native_layout_status_name(
    dak_mora_native_layout_status status
)
{
    switch (status) {
    case DAK_MORA_NATIVE_LAYOUT_OK: return "ok";
    case DAK_MORA_NATIVE_LAYOUT_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_MORA_NATIVE_LAYOUT_INVALID_TREE: return "invalid-tree";
    case DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY: return "invalid-geometry";
    case DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE: return "insufficient-space";
    case DAK_MORA_NATIVE_LAYOUT_CAPACITY: return "capacity";
    case DAK_MORA_NATIVE_LAYOUT_LIMIT: return "limit";
    }
    return "unknown-status";
}
