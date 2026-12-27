#include "pfl_dependency.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static pl_trace_record make_trace(double value, const char *metric,
                                  const char *unit, const char *context,
                                  char digest_char, uint64_t start) {
    pl_trace_record record;
    size_t index;
    memset(&record, 0, sizeof(record));
    (void)snprintf(record.metric_key, sizeof(record.metric_key), "%s", metric);
    (void)snprintf(record.unit, sizeof(record.unit), "%s", unit);
    (void)snprintf(record.context_key, sizeof(record.context_key), "%s", context);
    for (index = 0u; index < PL_TRACE_SHA256_HEX_LENGTH; ++index)
        record.source_sha256[index] = digest_char;
    record.source_sha256[PL_TRACE_SHA256_HEX_LENGTH] = '\0';
    record.value = value;
    record.absolute_uncertainty = 0.01;
    record.window_start_epoch = start;
    record.window_end_epoch = start + 10u;
    record.sample_count = 10u;
    record.quality = PL_TRACE_OBSERVED;
    return record;
}

static pl_pfl_value number(double value) {
    pl_pfl_value result;
    memset(&result, 0, sizeof(result));
    result.kind = PL_PFL_VALUE_NUMBER;
    result.as.number = value;
    return result;
}

static pl_pfl_value boolean(int value) {
    pl_pfl_value result;
    memset(&result, 0, sizeof(result));
    result.kind = PL_PFL_VALUE_BOOL;
    result.as.boolean = value;
    return result;
}

static void test_dependency_model_explain_plan_and_watch(void) {
    pl_pfl_node storage[8];
    pl_pfl_graph graph;
    pl_pfl_value value;
    pl_trace_record provenance;
    pl_trace_record first = make_trace(5.0, "cpu.frequency", "GHz",
                                       "workload.matrix", 'a', 100u);
    pl_trace_record next = make_trace(4.0, "cpu.frequency", "GHz",
                                      "workload.matrix", 'b', 110u);
    pl_pfl_watch watch;
    uint64_t generation = 0u;
    uint64_t ids[8];
    size_t written = 0u;
    pl_pfl_plan_entry plan[8];
    size_t layer_count = 0u;
    int has_provenance = 0;
    int changed = 0;
    pl_pfl_value two = number(2.0);
    pl_pfl_value limit = number(9.0);

    assert(pl_pfl_graph_init(&graph, storage, 8u) == PL_PFL_OK);
    assert(pl_pfl_add_measurement(&graph, 1u, &first) == PL_PFL_OK);
    {
        pl_trace_record wrong_context = make_trace(5.0, "cpu.frequency", "GHz",
                                                   "other.workload", 'f', 100u);
        assert(pl_pfl_update_measurement(&graph, 1u, &wrong_context) ==
               PL_PFL_PROVENANCE_MISMATCH);
    }
    assert(pl_pfl_add_constant(&graph, 2u, &two, "") == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 3u, &limit, "GHz") == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 4u, PL_PFL_OP_MULTIPLY, 1u, 2u) == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 5u, PL_PFL_OP_GREATER, 4u, 3u) == PL_PFL_OK);

    assert(pl_pfl_plan_layers(&graph, plan, 8u, &written, &layer_count) == PL_PFL_OK);
    assert(written == 5u);
    assert(layer_count == 3u);
    assert(plan[0].layer == 0u && plan[1].layer == 0u && plan[2].layer == 0u);
    assert(plan[3].layer == 1u && plan[4].layer == 2u);

    assert(pl_pfl_explain(&graph, 5u, ids, 8u, &written) == PL_PFL_OK);
    assert(written == 5u);
    assert(ids[0] == 1u && ids[1] == 2u && ids[2] == 3u &&
           ids[3] == 4u && ids[4] == 5u);

    assert(pl_pfl_dependents(&graph, 1u, ids, 8u, &written) == PL_PFL_OK);
    assert(written == 2u && ids[0] == 4u && ids[1] == 5u);

    ids[0] = UINT64_C(0xDEADBEEF);
    assert(pl_pfl_explain(&graph, 5u, ids, 2u, &written) == PL_PFL_BUFFER_TOO_SMALL);
    assert(written == 5u && ids[0] == UINT64_C(0xDEADBEEF));

    assert(pl_pfl_evaluate(&graph) == PL_PFL_OK);
    assert(pl_pfl_read(&graph, 4u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.kind == PL_PFL_VALUE_NUMBER && value.as.number == 10.0);
    assert(generation == 1u);
    assert(pl_pfl_require_true(&graph, 5u) == PL_PFL_OK);
    assert(pl_pfl_watch_open(&graph, 5u, &watch) == PL_PFL_OK);
    assert(pl_pfl_watch_read(&graph, &watch, &value, &generation, &changed) == PL_PFL_OK);
    assert(changed == 0 && value.as.boolean == 1);

    assert(pl_pfl_update_measurement(&graph, 1u, &next) == PL_PFL_OK);
    assert(pl_pfl_read(&graph, 4u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 10.0 && generation == 1u);
    assert(pl_pfl_evaluate(&graph) == PL_PFL_OK);
    assert(pl_pfl_read(&graph, 4u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 8.0 && generation == 2u);
    assert(pl_pfl_require_true(&graph, 5u) == PL_PFL_INVARIANT_FAILED);
    assert(pl_pfl_watch_read(&graph, &watch, &value, &generation, &changed) == PL_PFL_OK);
    assert(changed == 1 && generation == 2u && value.as.boolean == 0);
    assert(pl_pfl_read(&graph, 1u, &value, &generation,
                       &provenance, &has_provenance) == PL_PFL_OK);
    assert(has_provenance == 1);
    assert(provenance.value == 4.0);
    assert(strcmp(provenance.source_sha256, next.source_sha256) == 0);

    assert(pl_pfl_add_constant(&graph, 6u, &two, "") == PL_PFL_GRAPH_SEALED);
}

static void test_types_units_and_bounded_graph(void) {
    pl_pfl_node storage[3];
    pl_pfl_graph graph;
    pl_trace_record frequency = make_trace(3.5, "cpu.frequency", "GHz",
                                            "workload", 'c', 200u);
    pl_pfl_value other_unit = number(1.0);
    pl_pfl_value invalid_bool = boolean(2);

    assert(pl_pfl_graph_init(&graph, storage, 3u) == PL_PFL_OK);
    assert(pl_pfl_add_measurement(&graph, 1u, &frequency) == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 2u, &other_unit, "MHz") == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 3u, PL_PFL_OP_ADD, 1u, 2u) ==
           PL_PFL_UNIT_MISMATCH);
    assert(pl_pfl_add_expression(&graph, 3u, PL_PFL_OP_MULTIPLY, 1u, 2u) ==
           PL_PFL_UNIT_MISMATCH);
    assert(pl_pfl_add_constant(&graph, 2u, &other_unit, "MHz") ==
           PL_PFL_DUPLICATE_ID);
    assert(pl_pfl_add_constant(&graph, 3u, &invalid_bool, "") ==
           PL_PFL_INVALID_ARGUMENT);
    assert(pl_pfl_add_expression(&graph, 3u, PL_PFL_OP_ADD, 1u, 99u) ==
           PL_PFL_NODE_NOT_FOUND);
    assert(pl_pfl_add_constant(&graph, 3u, &other_unit, "bad unit") ==
           PL_PFL_INVALID_ARGUMENT);
    assert(graph.count == 2u);
    assert(pl_pfl_add_constant(&graph, 3u, &other_unit, "MHz") == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 4u, &other_unit, "MHz") ==
           PL_PFL_LIMIT_EXCEEDED);
    assert(graph.count == 3u);
}

static void test_atomic_failure_and_retry(void) {
    pl_pfl_node storage[8];
    pl_pfl_graph graph;
    pl_pfl_value scalar = number(2.0);
    pl_pfl_value value;
    uint64_t generation = 0u;
    pl_trace_record numerator = make_trace(8.0, "memory.bandwidth", "GB/s",
                                           "workload.copy", 'd', 300u);
    pl_trace_record denominator = make_trace(2.0, "memory.bandwidth", "GB/s",
                                             "workload.copy", 'e', 300u);
    pl_trace_record invalid_denominator = make_trace(0.0, "memory.bandwidth", "GB/s",
                                                      "workload.copy", 'f', 310u);

    assert(pl_pfl_graph_init(&graph, storage, 8u) == PL_PFL_OK);
    assert(pl_pfl_add_measurement(&graph, 10u, &numerator) == PL_PFL_OK);
    assert(pl_pfl_add_measurement(&graph, 11u, &denominator) == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 12u, &scalar, "") == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 13u, PL_PFL_OP_MULTIPLY, 10u, 12u) == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 14u, PL_PFL_OP_DIVIDE, 13u, 11u) == PL_PFL_OK);
    assert(pl_pfl_evaluate(&graph) == PL_PFL_OK);
    assert(pl_pfl_read(&graph, 13u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 16.0 && generation == 1u);
    assert(pl_pfl_read(&graph, 14u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 8.0 && generation == 1u);

    assert(pl_pfl_update_measurement(&graph, 11u, &invalid_denominator) == PL_PFL_OK);
    assert(pl_pfl_evaluate(&graph) == PL_PFL_DIVISION_BY_ZERO);

    /* Failed generations publish neither staged inputs nor partially computed nodes. */
    assert(pl_pfl_read(&graph, 11u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 2.0 && generation == 1u);
    assert(pl_pfl_read(&graph, 13u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 16.0 && generation == 1u);
    assert(pl_pfl_read(&graph, 14u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 8.0 && generation == 1u);

    /* Replace the staged invalid input and publish the next complete generation. */
    {
        pl_trace_record corrected = make_trace(4.0, "memory.bandwidth", "GB/s",
                                                "workload.copy", '1', 320u);
        assert(pl_pfl_update_measurement(&graph, 11u, &corrected) == PL_PFL_OK);
    }
    assert(pl_pfl_evaluate(&graph) == PL_PFL_OK);
    assert(pl_pfl_read(&graph, 11u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 4.0 && generation == 2u);
    assert(pl_pfl_read(&graph, 13u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 16.0 && generation == 1u);
    assert(pl_pfl_read(&graph, 14u, &value, &generation, NULL, NULL) == PL_PFL_OK);
    assert(value.as.number == 4.0 && generation == 2u);
}
static void test_boolean_invariants_and_watch_cursor(void) {
    pl_pfl_node storage[4];
    pl_pfl_graph graph;
    pl_pfl_value yes = boolean(1);
    pl_pfl_value no = boolean(0);
    pl_pfl_watch watch;
    pl_pfl_value value;
    int changed = 0;
    size_t written = 0u;
    uint64_t ids[4];

    assert(pl_pfl_graph_init(&graph, storage, 4u) == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 1u, &yes, "") == PL_PFL_OK);
    assert(pl_pfl_add_constant(&graph, 2u, &no, "") == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 3u, PL_PFL_OP_AND, 1u, 2u) == PL_PFL_OK);
    assert(pl_pfl_add_expression(&graph, 4u, PL_PFL_OP_NOT, 3u, 0u) == PL_PFL_OK);
    assert(pl_pfl_evaluate(&graph) == PL_PFL_OK);
    assert(pl_pfl_require_true(&graph, 4u) == PL_PFL_OK);
    assert(pl_pfl_watch_open(&graph, 4u, &watch) == PL_PFL_OK);
    assert(pl_pfl_watch_read(&graph, &watch, &value, NULL, &changed) == PL_PFL_OK);
    assert(changed == 0);
    assert(value.kind == PL_PFL_VALUE_BOOL && value.as.boolean == 1);
    assert(pl_pfl_dependents(&graph, 1u, ids, 4u, &written) == PL_PFL_OK);
    assert(written == 2u && ids[0] == 3u && ids[1] == 4u);
}

int main(void) {
    test_dependency_model_explain_plan_and_watch();
    test_types_units_and_bounded_graph();
    test_atomic_failure_and_retry();
    test_boolean_invariants_and_watch_cursor();
    puts("Pytyliki PFL dependency core tests passed");
    return 0;
}
