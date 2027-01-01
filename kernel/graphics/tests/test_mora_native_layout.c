#include "mora_native_layout.h"

#include <stdio.h>
#include <string.h>

static unsigned int failures;

static void check(int condition, const char *message)
{
    if (condition == 0) {
        (void)fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static dak_mora_fixed px(int value)
{
    return (dak_mora_fixed)value * DAK_MORA_NATIVE_LAYOUT_ONE;
}

static dak_mora_native_layout_node make_node(
    uint16_t parent,
    dak_mora_native_flow flow,
    dak_mora_native_align align,
    dak_mora_fixed width,
    dak_mora_fixed height
)
{
    dak_mora_native_layout_node node;
    (void)memset(&node, 0, sizeof(node));
    node.parent_index = parent;
    node.flow = (uint8_t)flow;
    node.align = (uint8_t)align;
    node.min_width = px(1);
    node.preferred_width = width;
    node.max_width = DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT;
    node.min_height = px(1);
    node.preferred_height = height;
    node.max_height = DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT;
    return node;
}

static void test_row_growth_and_stretch(void)
{
    dak_mora_native_layout_node nodes[3];
    dak_mora_native_layout_result results[3];
    const dak_mora_native_viewport viewport = { px(800), px(600) };

    nodes[0] = make_node(DAK_MORA_NATIVE_LAYOUT_NO_PARENT,
        DAK_MORA_NATIVE_FLOW_ROW, DAK_MORA_NATIVE_ALIGN_START, 0, 0);
    nodes[0].padding = px(10);
    nodes[0].gap = px(10);
    nodes[1] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
        DAK_MORA_NATIVE_ALIGN_STRETCH, px(100), px(80));
    nodes[2] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
        DAK_MORA_NATIVE_ALIGN_STRETCH, px(100), px(80));
    nodes[1].max_width = px(600);
    nodes[2].max_width = px(600);
    nodes[1].max_height = px(600);
    nodes[2].max_height = px(600);
    nodes[1].grow_weight = 1U;
    nodes[2].grow_weight = 1U;

    check(dak_mora_native_layout_compute(nodes, 3U, &viewport, results, 3U)
        == DAK_MORA_NATIVE_LAYOUT_OK, "row layout succeeds");
    check(results[0].width == px(800) && results[0].height == px(600),
        "root matches viewport");
    check(results[1].x == px(10) && results[1].width == px(385),
        "first row child receives equal growth");
    check(results[2].x == px(405) && results[2].width == px(385),
        "second row child follows stable source order");
    check(results[1].height == px(580) && results[2].height == px(580),
        "stretch fills the padded cross axis");
}

static void test_column_and_stack_alignment(void)
{
    dak_mora_native_layout_node column[3];
    dak_mora_native_layout_result column_results[3];
    const dak_mora_native_viewport column_view = { px(400), px(300) };

    column[0] = make_node(DAK_MORA_NATIVE_LAYOUT_NO_PARENT,
        DAK_MORA_NATIVE_FLOW_COLUMN, DAK_MORA_NATIVE_ALIGN_START, 0, 0);
    column[0].padding = px(10);
    column[0].gap = px(10);
    column[1] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
        DAK_MORA_NATIVE_ALIGN_STRETCH, px(80), px(80));
    column[2] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
        DAK_MORA_NATIVE_ALIGN_STRETCH, px(80), px(80));
    column[1].max_width = px(500);
    column[2].max_width = px(500);
    column[1].max_height = px(200);
    column[2].max_height = px(200);

    check(dak_mora_native_layout_compute(column, 3U, &column_view,
        column_results, 3U) == DAK_MORA_NATIVE_LAYOUT_OK,
        "column layout succeeds");
    check(column_results[1].y == px(10) && column_results[1].height == px(80),
        "first column child retains preferred main size");
    check(column_results[2].y == px(100),
        "second column child follows first child and gap");
    check(column_results[1].width == px(380),
        "column stretch fills cross axis");

    {
        dak_mora_native_layout_node stack[2];
        dak_mora_native_layout_result stack_results[2];
        const dak_mora_native_viewport stack_view = { px(100), px(100) };
        stack[0] = make_node(DAK_MORA_NATIVE_LAYOUT_NO_PARENT,
            DAK_MORA_NATIVE_FLOW_STACK, DAK_MORA_NATIVE_ALIGN_START, 0, 0);
        stack[1] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
            DAK_MORA_NATIVE_ALIGN_CENTER, px(20), px(10));
        check(dak_mora_native_layout_compute(stack, 2U, &stack_view,
            stack_results, 2U) == DAK_MORA_NATIVE_LAYOUT_OK,
            "centered stack child succeeds");
        check(stack_results[1].x == px(40) && stack_results[1].y == px(45),
            "center alignment is deterministic");
    }
}

static void test_invalid_inputs_are_transactional(void)
{
    dak_mora_native_layout_node nodes[2];
    dak_mora_native_layout_result results[2];
    dak_mora_native_layout_result before[2];
    dak_mora_native_viewport viewport = { px(100), px(100) };

    nodes[0] = make_node(DAK_MORA_NATIVE_LAYOUT_NO_PARENT,
        DAK_MORA_NATIVE_FLOW_STACK, DAK_MORA_NATIVE_ALIGN_START, 0, 0);
    nodes[1] = make_node(0U, DAK_MORA_NATIVE_FLOW_STACK,
        DAK_MORA_NATIVE_ALIGN_START, px(20), px(20));
    results[0] = (dak_mora_native_layout_result){ px(7), px(8), px(9), px(10) };
    results[1] = results[0];
    (void)memcpy(before, results, sizeof(results));

    check(dak_mora_native_layout_compute(nodes, 2U, &viewport,
        results, 1U) == DAK_MORA_NATIVE_LAYOUT_CAPACITY,
        "short result capacity is rejected");
    check(memcmp(results, before, sizeof(results)) == 0,
        "capacity failure leaves output unchanged");

    nodes[1].parent_index = 1U;
    check(dak_mora_native_layout_compute(nodes, 2U, &viewport,
        results, 2U) == DAK_MORA_NATIVE_LAYOUT_INVALID_TREE,
        "self-parent is rejected");
    check(memcmp(results, before, sizeof(results)) == 0,
        "invalid tree leaves output unchanged");

    nodes[1].parent_index = 0U;
    nodes[1].min_width = px(50);
    nodes[1].max_width = px(20);
    check(dak_mora_native_layout_compute(nodes, 2U, &viewport,
        results, 2U) == DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY,
        "inverted constraints are rejected");

    nodes[1].min_width = px(1);
    nodes[1].max_width = DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT;
    nodes[0].padding = px(60);
    check(dak_mora_native_layout_compute(nodes, 2U, &viewport,
        results, 2U) == DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE,
        "padding larger than the available inner bounds is rejected");

    check(memcmp(results, before, sizeof(results)) == 0,
        "layout failure never partially commits results");
}

static void test_limits_and_invalid_viewport(void)
{
    dak_mora_native_layout_node nodes[1];
    dak_mora_native_layout_result results[1];
    dak_mora_native_viewport viewport = { px(100), px(100) };

    nodes[0] = make_node(DAK_MORA_NATIVE_LAYOUT_NO_PARENT,
        DAK_MORA_NATIVE_FLOW_STACK, DAK_MORA_NATIVE_ALIGN_START, 0, 0);
    check(dak_mora_native_layout_compute(nodes, 0U, &viewport,
        results, 1U) == DAK_MORA_NATIVE_LAYOUT_INVALID_ARGUMENT,
        "empty scene is rejected");
    check(dak_mora_native_layout_compute(nodes,
        DAK_MORA_NATIVE_LAYOUT_MAX_NODES + 1U, &viewport,
        results, DAK_MORA_NATIVE_LAYOUT_MAX_NODES + 1U)
        == DAK_MORA_NATIVE_LAYOUT_LIMIT, "node count is bounded");

    viewport.width = 0;
    check(dak_mora_native_layout_compute(nodes, 1U, &viewport,
        results, 1U) == DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY,
        "zero viewport is rejected");
    viewport.width = px(100);
    nodes[0].min_width = px(101);
    check(dak_mora_native_layout_compute(nodes, 1U, &viewport,
        results, 1U) == DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE,
        "root constraints must contain the viewport");
    check(strcmp(dak_mora_native_layout_status_name(
        DAK_MORA_NATIVE_LAYOUT_OK), "ok") == 0,
        "status names are stable");
}

int main(void)
{
    test_row_growth_and_stretch();
    test_column_and_stack_alignment();
    test_invalid_inputs_are_transactional();
    test_limits_and_invalid_viewport();
    if (failures != 0U) {
        (void)fprintf(stderr, "%u Mora native layout test(s) failed.\n", failures);
        return 1;
    }
    (void)puts("Mora native fixed-point layout tests passed.");
    return 0;
}
