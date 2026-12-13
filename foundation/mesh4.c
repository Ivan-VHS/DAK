#include "dak/federation/mesh4.h"

#include <string.h>

#define MATRIX_CAPACITY (DAK_MESH4_MAX_NODES * DAK_MESH4_MAX_NODES)

static uint64_t add_product_saturated(
    uint64_t accumulator,
    uint64_t left,
    uint64_t right,
    bool *did_saturate
) {
    if (left != 0u && right > (UINT64_MAX - accumulator) / left) {
        *did_saturate = true;
        return UINT64_MAX;
    }

    return accumulator + left * right;
}

static void multiply_matrices(
    const uint64_t *left,
    const uint64_t *right,
    uint64_t *result,
    size_t node_count,
    bool *did_saturate
) {
    const size_t cell_count = node_count * node_count;

    memset(result, 0, cell_count * sizeof(*result));

    for (size_t row = 0; row < node_count; ++row) {
        for (size_t column = 0; column < node_count; ++column) {
            uint64_t total = 0u;

            for (size_t middle = 0; middle < node_count; ++middle) {
                const uint64_t a = left[row * node_count + middle];
                const uint64_t b = right[middle * node_count + column];

                total = add_product_saturated(total, a, b, did_saturate);
                if (total == UINT64_MAX) {
                    break;
                }
            }

            result[row * node_count + column] = total;
        }
    }
}

DakMesh4Status dak_mesh4_compute(
    const uint64_t *adjacency,
    size_t node_count,
    uint64_t *result,
    bool *saturated
) {
    uint64_t first[MATRIX_CAPACITY] = {0u};
    uint64_t second[MATRIX_CAPACITY] = {0u};
    uint64_t *current = first;
    uint64_t *next = second;
    bool did_saturate = false;

    if (adjacency == NULL || result == NULL || node_count == 0u) {
        return DAK_MESH4_INVALID_ARGUMENT;
    }

    if (node_count > DAK_MESH4_MAX_NODES) {
        return DAK_MESH4_NODE_LIMIT;
    }

    const size_t cell_count = node_count * node_count;
    const size_t byte_count = cell_count * sizeof(*adjacency);

    memcpy(current, adjacency, byte_count);

    for (size_t power = 0; power < 3u; ++power) {
        multiply_matrices(current, adjacency, next, node_count, &did_saturate);

        uint64_t *temporary = current;
        current = next;
        next = temporary;
    }

    memcpy(result, current, byte_count);

    if (saturated != NULL) {
        *saturated = did_saturate;
    }

    return DAK_MESH4_OK;
}
