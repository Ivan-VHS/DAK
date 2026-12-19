#ifndef DAK_GAME_RENDER_GRAPH_H
#define DAK_GAME_RENDER_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_RENDER_GRAPH_ABI_VERSION 1u
#define DAK_GAME_RENDER_GRAPH_MAX_PASSES 64u
#define DAK_GAME_RENDER_GRAPH_MAX_DEPENDENCIES 8u

typedef enum {
    DAK_GAME_RENDER_GRAPH_OK = 0,
    DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT = 1,
    DAK_GAME_RENDER_GRAPH_LIMIT_EXCEEDED = 2,
    DAK_GAME_RENDER_GRAPH_UNKNOWN_DEPENDENCY = 3,
    DAK_GAME_RENDER_GRAPH_CYCLE = 4,
    DAK_GAME_RENDER_GRAPH_BUFFER_TOO_SMALL = 5
} DakGameRenderGraphStatus;

typedef struct {
    uint32_t pass_id;
    uint32_t dependency_count;
    uint32_t dependency_ids[DAK_GAME_RENDER_GRAPH_MAX_DEPENDENCIES];
} DakGameRenderPass;

/*
 * Compile a pass dependency DAG into a deterministic topological order.
 * Dependencies refer to pass IDs, not array positions. Among simultaneously
 * ready passes, the lowest pass_id is emitted first.
 *
 * The entire graph is validated and compiled into bounded local storage before
 * the caller's order buffer is written. An undersized buffer is never partially
 * modified. Passes with no dependencies may be provided in any input order.
 */
DakGameRenderGraphStatus dak_game_render_graph_compile(
    const DakGameRenderPass *passes,
    size_t pass_count,
    uint32_t *order,
    size_t order_capacity,
    size_t *required_count_out
);

const char *dak_game_render_graph_status_name(DakGameRenderGraphStatus status);

#ifdef __cplusplus
}
#endif

#endif
