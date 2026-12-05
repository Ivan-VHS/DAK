#include "dak/game/render_graph.h"

#include <string.h>

static size_t find_pass(const DakGameRenderPass *passes, size_t pass_count,
                        uint32_t pass_id) {
    size_t index;
    for (index = 0u; index < pass_count; ++index) {
        if (passes[index].pass_id == pass_id) {
            return index;
        }
    }
    return pass_count;
}

static int pass_is_ready(const DakGameRenderPass *pass,
                         const DakGameRenderPass *passes,
                         size_t pass_count,
                         const unsigned char *emitted) {
    uint32_t dependency;
    for (dependency = 0u; dependency < pass->dependency_count; ++dependency) {
        const size_t dependency_index =
            find_pass(passes, pass_count, pass->dependency_ids[dependency]);
        if (dependency_index >= pass_count || emitted[dependency_index] == 0u) {
            return 0;
        }
    }
    return 1;
}

static DakGameRenderGraphStatus validate_graph(
    const DakGameRenderPass *passes,
    size_t pass_count
) {
    size_t index;
    for (index = 0u; index < pass_count; ++index) {
        const DakGameRenderPass *pass = &passes[index];
        uint32_t dependency;
        size_t prior;

        if (pass->pass_id == 0u ||
            pass->dependency_count > DAK_GAME_RENDER_GRAPH_MAX_DEPENDENCIES) {
            return DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (passes[prior].pass_id == pass->pass_id) {
                return DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT;
            }
        }
        for (dependency = 0u; dependency < pass->dependency_count; ++dependency) {
            uint32_t other;
            const uint32_t dependency_id = pass->dependency_ids[dependency];
            if (dependency_id == 0u || dependency_id == pass->pass_id ||
                find_pass(passes, pass_count, dependency_id) >= pass_count) {
                return DAK_GAME_RENDER_GRAPH_UNKNOWN_DEPENDENCY;
            }
            for (other = 0u; other < dependency; ++other) {
                if (pass->dependency_ids[other] == dependency_id) {
                    return DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT;
                }
            }
        }
    }
    return DAK_GAME_RENDER_GRAPH_OK;
}

DakGameRenderGraphStatus dak_game_render_graph_compile(
    const DakGameRenderPass *passes,
    size_t pass_count,
    uint32_t *order,
    size_t order_capacity,
    size_t *required_count_out
) {
    uint32_t candidate_order[DAK_GAME_RENDER_GRAPH_MAX_PASSES];
    unsigned char emitted[DAK_GAME_RENDER_GRAPH_MAX_PASSES] = {0u};
    size_t emitted_count = 0u;
    DakGameRenderGraphStatus status;

    if (required_count_out == NULL ||
        (passes == NULL && pass_count != 0u) ||
        (order == NULL && order_capacity != 0u)) {
        return DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT;
    }
    *required_count_out = 0u;
    if (pass_count > DAK_GAME_RENDER_GRAPH_MAX_PASSES) {
        return DAK_GAME_RENDER_GRAPH_LIMIT_EXCEEDED;
    }

    status = validate_graph(passes, pass_count);
    if (status != DAK_GAME_RENDER_GRAPH_OK) {
        return status;
    }

    while (emitted_count < pass_count) {
        size_t index;
        size_t selected = pass_count;
        uint32_t selected_id = UINT32_MAX;

        for (index = 0u; index < pass_count; ++index) {
            const DakGameRenderPass *pass = &passes[index];
            if (emitted[index] == 0u &&
                pass_is_ready(pass, passes, pass_count, emitted) &&
                pass->pass_id < selected_id) {
                selected = index;
                selected_id = pass->pass_id;
            }
        }
        if (selected >= pass_count) {
            return DAK_GAME_RENDER_GRAPH_CYCLE;
        }
        candidate_order[emitted_count++] = passes[selected].pass_id;
        emitted[selected] = 1u;
    }

    *required_count_out = pass_count;
    if (order_capacity < pass_count) {
        return DAK_GAME_RENDER_GRAPH_BUFFER_TOO_SMALL;
    }
    if (pass_count != 0u) {
        memcpy(order, candidate_order, pass_count * sizeof(candidate_order[0]));
    }
    return DAK_GAME_RENDER_GRAPH_OK;
}

const char *dak_game_render_graph_status_name(DakGameRenderGraphStatus status) {
    switch (status) {
    case DAK_GAME_RENDER_GRAPH_OK: return "ok";
    case DAK_GAME_RENDER_GRAPH_INVALID_ARGUMENT: return "invalid render graph argument";
    case DAK_GAME_RENDER_GRAPH_LIMIT_EXCEEDED: return "render graph pass limit exceeded";
    case DAK_GAME_RENDER_GRAPH_UNKNOWN_DEPENDENCY: return "unknown or self render pass dependency";
    case DAK_GAME_RENDER_GRAPH_CYCLE: return "render graph contains a dependency cycle";
    case DAK_GAME_RENDER_GRAPH_BUFFER_TOO_SMALL: return "render graph order buffer is too small";
    default: return "unknown render graph status";
    }
}
