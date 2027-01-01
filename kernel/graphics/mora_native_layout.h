#ifndef DUCKOS_MORA_NATIVE_LAYOUT_H
#define DUCKOS_MORA_NATIVE_LAYOUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_NATIVE_LAYOUT_ABI_VERSION 1U
#define DAK_MORA_NATIVE_LAYOUT_MAX_NODES 64U
#define DAK_MORA_NATIVE_LAYOUT_NO_PARENT UINT16_MAX
#define DAK_MORA_NATIVE_LAYOUT_ONE INT64_C(65536)
#define DAK_MORA_NATIVE_LAYOUT_MAX_EXTENT (INT64_C(16384) * DAK_MORA_NATIVE_LAYOUT_ONE)
#define DAK_MORA_NATIVE_LAYOUT_MAX_GAP (INT64_C(1024) * DAK_MORA_NATIVE_LAYOUT_ONE)
#define DAK_MORA_NATIVE_LAYOUT_MAX_PADDING (INT64_C(1024) * DAK_MORA_NATIVE_LAYOUT_ONE)

typedef int64_t dak_mora_fixed;

typedef enum dak_mora_native_flow {
    DAK_MORA_NATIVE_FLOW_STACK = 0,
    DAK_MORA_NATIVE_FLOW_ROW = 1,
    DAK_MORA_NATIVE_FLOW_COLUMN = 2
} dak_mora_native_flow;

typedef enum dak_mora_native_align {
    DAK_MORA_NATIVE_ALIGN_START = 0,
    DAK_MORA_NATIVE_ALIGN_CENTER = 1,
    DAK_MORA_NATIVE_ALIGN_END = 2,
    DAK_MORA_NATIVE_ALIGN_STRETCH = 3
} dak_mora_native_align;

typedef struct dak_mora_native_layout_node {
    uint16_t parent_index;
    uint8_t flow;
    uint8_t align;
    uint16_t grow_weight;
    uint16_t reserved;
    dak_mora_fixed min_width;
    dak_mora_fixed preferred_width;
    dak_mora_fixed max_width;
    dak_mora_fixed min_height;
    dak_mora_fixed preferred_height;
    dak_mora_fixed max_height;
    dak_mora_fixed gap;
    dak_mora_fixed padding;
} dak_mora_native_layout_node;

typedef struct dak_mora_native_viewport {
    dak_mora_fixed width;
    dak_mora_fixed height;
} dak_mora_native_viewport;

typedef struct dak_mora_native_layout_result {
    dak_mora_fixed x;
    dak_mora_fixed y;
    dak_mora_fixed width;
    dak_mora_fixed height;
} dak_mora_native_layout_result;

typedef enum dak_mora_native_layout_status {
    DAK_MORA_NATIVE_LAYOUT_OK = 0,
    DAK_MORA_NATIVE_LAYOUT_INVALID_ARGUMENT = 1,
    DAK_MORA_NATIVE_LAYOUT_INVALID_TREE = 2,
    DAK_MORA_NATIVE_LAYOUT_INVALID_GEOMETRY = 3,
    DAK_MORA_NATIVE_LAYOUT_INSUFFICIENT_SPACE = 4,
    DAK_MORA_NATIVE_LAYOUT_CAPACITY = 5,
    DAK_MORA_NATIVE_LAYOUT_LIMIT = 6
} dak_mora_native_layout_status;

/*
 * Deterministic, freestanding layout for a bounded pre-order scene tree.
 *
 * All geometry is signed 16.16 fixed point. Node zero is the root and must
 * use NO_PARENT. Every other node must reference an earlier node, which makes
 * cycles impossible without recursion or an auxiliary allocator.
 *
 * ROW and COLUMN distribute direct children in source order. Positive
 * grow_weight receives a proportional share of remaining main-axis space;
 * shares clipped by max constraints are intentionally not redistributed.
 * STACK places children independently using each child's alignment.
 *
 * A failed call leaves the result buffer unchanged. No allocation, floating
 * point, libc, host GUI, or hardware operation is performed.
 */
dak_mora_native_layout_status dak_mora_native_layout_compute(
    const dak_mora_native_layout_node *nodes,
    uint32_t node_count,
    const dak_mora_native_viewport *viewport,
    dak_mora_native_layout_result *results,
    uint32_t result_capacity
);

const char *dak_mora_native_layout_status_name(
    dak_mora_native_layout_status status
);

#ifdef __cplusplus
}
#endif

#endif
