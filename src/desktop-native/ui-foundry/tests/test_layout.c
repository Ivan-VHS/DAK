#include "dak/ui_foundry_layout.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(test, message) do { if (!(test)) { fprintf(stderr, "FAIL: %s (line %d)\n", message, __LINE__); ++failures; } } while (0)

static dak_ui_node make_node(uint32_t parent, dak_ui_flow flow)
{
    dak_ui_node value;
    memset(&value, 0, sizeof(value));
    value.parent_index = parent;
    value.flow = flow;
    value.align = DAK_UI_ALIGN_STRETCH;
    value.justify = DAK_UI_JUSTIFY_START;
    value.shrink = 1.0f;
    return value;
}

static dak_ui_viewport make_view(float width, float height, float scale)
{
    dak_ui_viewport value;
    memset(&value, 0, sizeof(value));
    value.width = width;
    value.height = height;
    value.scale = scale;
    return value;
}

static void test_safe_area_and_scale(void)
{
    dak_ui_node nodes[1] = { make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_COLUMN) };
    dak_ui_layout_result out[1];
    dak_ui_viewport view = make_view(1440.0f, 900.0f, 1.5f);
    view.safe_left = 16.0f; view.safe_top = 20.0f;
    view.safe_right = 24.0f; view.safe_bottom = 12.0f;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 1u) == DAK_UI_OK, "valid viewport lays out");
    CHECK(fabsf(out[0].x - 16.0f) < 0.01f && fabsf(out[0].width - 1400.0f) < 0.01f, "safe area trims logical bounds");
    CHECK(out[0].pixel_x == 24 && out[0].pixel_y == 30, "safe area maps to physical pixels");
    CHECK(out[0].pixel_width == 2100 && out[0].pixel_height == 1302, "DPI scale is rounded deterministically");
}

static void test_flex_minimum_and_space_between(void)
{
    dak_ui_node nodes[3]; dak_ui_layout_result out[3];
    dak_ui_viewport view = make_view(600.0f, 200.0f, 1.0f);
    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_ROW); nodes[0].gap = 20.0f;
    nodes[1] = make_node(0u, DAK_UI_FLOW_STACK); nodes[1].intrinsic_width = 100.0f; nodes[1].intrinsic_height = 60.0f; nodes[1].grow = 1.0f;
    nodes[2] = make_node(0u, DAK_UI_FLOW_STACK); nodes[2].intrinsic_width = 100.0f; nodes[2].intrinsic_height = 60.0f; nodes[2].grow = 1.0f;
    CHECK(dak_ui_foundry_layout(nodes, 3u, &view, out, 3u) == DAK_UI_OK, "flex row lays out");
    CHECK(fabsf(out[1].width - 290.0f) < 0.01f && fabsf(out[2].x - 310.0f) < 0.01f, "grow shares free width");
    nodes[1].min_width = 320.0f; nodes[1].grow = 0.0f; nodes[2].grow = 0.0f;
    CHECK(dak_ui_foundry_layout(nodes, 3u, &view, out, 3u) == DAK_UI_OK && out[1].width >= 320.0f, "minimum is not violated");

    view = make_view(300.0f, 120.0f, 1.0f);
    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_ROW); nodes[0].justify = DAK_UI_JUSTIFY_SPACE_BETWEEN;
    nodes[1] = make_node(0u, DAK_UI_FLOW_STACK); nodes[1].preferred_width = 80.0f; nodes[1].preferred_height = 40.0f; nodes[1].max_width = 80.0f;
    nodes[2] = make_node(0u, DAK_UI_FLOW_STACK); nodes[2].preferred_width = 90.0f; nodes[2].preferred_height = 40.0f; nodes[2].max_width = 70.0f;
    CHECK(dak_ui_foundry_layout(nodes, 3u, &view, out, 3u) == DAK_UI_OK, "space-between accepts constrained children");
    CHECK(fabsf(out[2].width - 70.0f) < 0.01f && fabsf(out[2].x - 230.0f) < 0.01f, "space-between uses clamped sizes");
}

static void test_alignment_grid_aspect_and_nested_tree(void)
{
    dak_ui_node nodes[5]; dak_ui_layout_result out[5];
    dak_ui_viewport view = make_view(400.0f, 300.0f, 1.0f);
    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_COLUMN);
    nodes[1] = make_node(0u, DAK_UI_FLOW_ROW); nodes[1].preferred_height = 100.0f;
    nodes[2] = make_node(1u, DAK_UI_FLOW_STACK); nodes[2].preferred_width = 100.0f; nodes[2].preferred_height = 50.0f;
    nodes[3] = make_node(1u, DAK_UI_FLOW_STACK); nodes[3].preferred_width = 150.0f; nodes[3].preferred_height = 40.0f;
    nodes[4] = make_node(0u, DAK_UI_FLOW_STACK); nodes[4].preferred_height = 40.0f;
    CHECK(dak_ui_foundry_layout(nodes, 5u, &view, out, 5u) == DAK_UI_OK, "nested pre-order scene lays out");
    CHECK(fabsf(out[3].x - 100.0f) < 0.01f && fabsf(out[4].y - 100.0f) < 0.01f, "nested children and later root sibling keep order");

    dak_ui_node grid[5]; dak_ui_layout_result grid_out[5];
    view = make_view(500.0f, 300.0f, 1.0f);
    grid[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_GRID); grid[0].grid_columns = 2u; grid[0].gap = 20.0f;
    grid[1] = make_node(0u, DAK_UI_FLOW_STACK); grid[1].aspect_ratio = 16.0f / 9.0f;
    grid[2] = make_node(0u, DAK_UI_FLOW_STACK); grid[3] = make_node(0u, DAK_UI_FLOW_STACK); grid[4] = make_node(0u, DAK_UI_FLOW_STACK);
    CHECK(dak_ui_foundry_layout(grid, 5u, &view, grid_out, 5u) == DAK_UI_OK, "two-column grid lays out");
    CHECK(fabsf(grid_out[2].x - 260.0f) < 0.01f && fabsf(grid_out[3].y - grid_out[4].y) < 0.01f, "grid cells use stable rows and columns");
    CHECK(fabsf(grid_out[1].width / grid_out[1].height - 16.0f / 9.0f) < 0.01f, "aspect ratio is preserved");
}

static void test_invalid_inputs_and_limits(void)
{
    dak_ui_node nodes[2]; dak_ui_layout_result out[2];
    dak_ui_viewport view = make_view(100.0f, 100.0f, 1.0f);
    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_COLUMN); nodes[1] = make_node(1u, DAK_UI_FLOW_STACK);
    CHECK(dak_ui_foundry_layout(nodes, 2u, &view, out, 2u) == DAK_UI_ERR_TREE, "self-parent is rejected");
    nodes[1] = make_node(0u, DAK_UI_FLOW_STACK); nodes[1].min_width = 80.0f; nodes[1].max_width = 40.0f;
    CHECK(dak_ui_foundry_layout(nodes, 2u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "inverted bounds are rejected");
    nodes[1].min_width = 0.0f; nodes[1].max_width = 0.0f; nodes[1].gap = NAN;
    CHECK(dak_ui_foundry_layout(nodes, 2u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "non-finite dimensions are rejected");
    nodes[1].gap = 0.0f;
    CHECK(dak_ui_foundry_layout(nodes, 2u, &view, out, 1u) == DAK_UI_ERR_CAPACITY, "short output buffer is rejected");
    CHECK(dak_ui_foundry_layout(nodes, DAK_UI_FOUNDRY_MAX_NODES + 1u, &view, out, 2u) == DAK_UI_ERR_LIMIT, "node count is bounded");
    nodes[0].grid_columns = 33u;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "grid columns are bounded");
    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_STACK); nodes[0].offset_x = 50000.0f;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "extreme offsets are rejected");
    nodes[0].offset_x = 0.0f; nodes[0].preferred_width = 50000.0f;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "extreme dimensions are rejected");
    nodes[0].preferred_width = 0.0f; nodes[0].aspect_ratio = 0.001f;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 2u) == DAK_UI_ERR_GEOMETRY, "extreme aspect ratios are rejected");

    nodes[0] = make_node(DAK_UI_NO_PARENT, DAK_UI_FLOW_STACK);
    memset(&out[0], 0x5a, sizeof(out[0]));
    const dak_ui_layout_result before = out[0];
    view.width = 0.0f;
    CHECK(dak_ui_foundry_layout(nodes, 1u, &view, out, 2u) == DAK_UI_ERR_VIEWPORT, "invalid viewport is rejected");
    CHECK(memcmp(&out[0], &before, sizeof(before)) == 0, "failed transaction does not modify output");
}

int main(void)
{
    test_safe_area_and_scale();
    test_flex_minimum_and_space_between();
    test_alignment_grid_aspect_and_nested_tree();
    test_invalid_inputs_and_limits();
    if (failures != 0) { fprintf(stderr, "%d UI Foundry test(s) failed.\n", failures); return 1; }
    puts("UI Foundry layout tests passed.");
    return 0;
}
