#ifndef DAK_FEDERATION_MESH4_H
#define DAK_FEDERATION_MESH4_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MESH4_MAX_NODES 32u

typedef enum DakMesh4Status {
    DAK_MESH4_OK = 0,
    DAK_MESH4_INVALID_ARGUMENT = 1,
    DAK_MESH4_NODE_LIMIT = 2
} DakMesh4Status;

/*
 * Compute A^4 for a row-major, directed adjacency matrix.
 *
 * Each cell is the number of distinct declared direct contracts from its row
 * node to its column node. The result counts exactly-four-edge walks.
 * Arithmetic saturates at UINT64_MAX; saturated reports whether this happened.
 * The function is deterministic, bounded, allocation-free and performs no I/O.
 *
 * Input and output may alias. The saturated pointer is optional.
 */
DakMesh4Status dak_mesh4_compute(
    const uint64_t *adjacency,
    size_t node_count,
    uint64_t *result,
    bool *saturated
);

#ifdef __cplusplus
}
#endif

#endif
