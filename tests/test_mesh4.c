#include "dak/federation/mesh4.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void computes_four_step_chain(void) {
    /* Five nodes require exactly four edges for node 0 to reach node 4. */
    const uint64_t adjacency[25] = {
        0, 1, 0, 0, 0,
        0, 0, 1, 0, 0,
        0, 0, 0, 1, 0,
        0, 0, 0, 0, 1,
        0, 0, 0, 0, 0
    };
    uint64_t result[25] = {0u};
    bool saturated = false;

    assert(dak_mesh4_compute(adjacency, 5u, result, &saturated) == DAK_MESH4_OK);
    assert(result[4] == 1u);
    assert(result[0] == 0u);
    assert(result[20] == 0u);
    assert(saturated == false);
}

static void counts_distinct_four_step_walks(void) {
    const uint64_t adjacency[25] = {
        0, 1, 1, 0, 0,
        0, 0, 0, 1, 0,
        0, 0, 0, 1, 0,
        0, 0, 0, 0, 1,
        0, 0, 0, 0, 0
    };
    uint64_t result[25] = {0u};

    assert(dak_mesh4_compute(adjacency, 5u, result, NULL) == DAK_MESH4_OK);
    assert(result[4] == 2u);
}

static void supports_feedback_cycles(void) {
    const uint64_t adjacency[9] = {
        0, 1, 0,
        0, 0, 1,
        1, 0, 0
    };
    uint64_t result[9] = {0u};

    assert(dak_mesh4_compute(adjacency, 3u, result, NULL) == DAK_MESH4_OK);
    assert(result[1] == 1u);
    assert(result[5] == 1u);
    assert(result[6] == 1u);
}

static void saturates_without_wrapping(void) {
    const uint64_t adjacency[4] = {
        0u, UINT64_MAX,
        0u, UINT64_MAX
    };
    uint64_t result[4] = {0u};
    bool saturated = false;

    assert(dak_mesh4_compute(adjacency, 2u, result, &saturated) == DAK_MESH4_OK);
    assert(saturated == true);
    assert(result[1] == UINT64_MAX);
}

static void rejects_invalid_dimensions_and_pointers(void) {
    uint64_t matrix[1] = {0u};

    assert(dak_mesh4_compute(NULL, 1u, matrix, NULL) == DAK_MESH4_INVALID_ARGUMENT);
    assert(dak_mesh4_compute(matrix, 1u, NULL, NULL) == DAK_MESH4_INVALID_ARGUMENT);
    assert(dak_mesh4_compute(matrix, 0u, matrix, NULL) == DAK_MESH4_INVALID_ARGUMENT);
    assert(dak_mesh4_compute(matrix, DAK_MESH4_MAX_NODES + 1u, matrix, NULL) ==
        DAK_MESH4_NODE_LIMIT);
}

static void allows_input_and_output_to_alias(void) {
    uint64_t matrix[4] = {
        0, 1,
        1, 0
    };

    assert(dak_mesh4_compute(matrix, 2u, matrix, NULL) == DAK_MESH4_OK);
    assert(matrix[0] == 1u);
    assert(matrix[3] == 1u);
    assert(matrix[1] == 0u);
    assert(matrix[2] == 0u);
}

int main(void) {
    computes_four_step_chain();
    counts_distinct_four_step_walks();
    supports_feedback_cycles();
    saturates_without_wrapping();
    rejects_invalid_dimensions_and_pointers();
    allows_input_and_output_to_alias();

    puts("DAK repository mesh A^4 tests: 6 groups passed");
    return 0;
}
