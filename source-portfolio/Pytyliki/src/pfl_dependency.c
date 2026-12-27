#include "pfl_dependency.h"

#include <math.h>
#include <string.h>

static size_t bounded_length(const char *text, size_t maximum) {
    size_t length = 0u;
    if (text == NULL) return 0u;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static int valid_unit(const char *unit) {
    size_t index;
    size_t length;
    if (unit == NULL) return 0;
    length = bounded_length(unit, PL_PFL_UNIT_MAX - 1u);
    if (length >= PL_PFL_UNIT_MAX) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)unit[index];
        if (!((ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
              (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
              (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
              ch == (unsigned char)'.' || ch == (unsigned char)'_' ||
              ch == (unsigned char)'-' || ch == (unsigned char)'/')) {
            return 0;
        }
    }
    return 1;
}

static int value_valid(const pl_pfl_value *value) {
    if (value == NULL) return 0;
    if (value->kind == PL_PFL_VALUE_NUMBER) return isfinite(value->as.number);
    if (value->kind == PL_PFL_VALUE_BOOL)
        return value->as.boolean == 0 || value->as.boolean == 1;
    return 0;
}

static size_t find_node_index(const pl_pfl_graph *graph, uint64_t id) {
    size_t index;
    if (graph == NULL || id == 0u) return SIZE_MAX;
    for (index = 0u; index < graph->count; ++index) {
        if (graph->nodes[index].id == id) return index;
    }
    return SIZE_MAX;
}

static pl_pfl_status prepare_node(pl_pfl_graph *graph, uint64_t id,
                                  pl_pfl_node **out_node) {
    size_t index;
    if (graph == NULL || out_node == NULL || graph->nodes == NULL || id == 0u)
        return PL_PFL_INVALID_ARGUMENT;
    if (graph->sealed) return PL_PFL_GRAPH_SEALED;
    if (graph->count >= graph->capacity || graph->count >= PL_PFL_MAX_NODES)
        return PL_PFL_LIMIT_EXCEEDED;
    index = find_node_index(graph, id);
    if (index != SIZE_MAX) return PL_PFL_DUPLICATE_ID;
    *out_node = &graph->nodes[graph->count];
    memset(*out_node, 0, sizeof(**out_node));
    (*out_node)->id = id;
    (*out_node)->generation = graph->generation;
    (*out_node)->evaluated = 1;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_graph_init(pl_pfl_graph *graph, pl_pfl_node *storage,
                                size_t capacity) {
    if (graph == NULL || storage == NULL || capacity == 0u ||
        capacity > PL_PFL_MAX_NODES) {
        return PL_PFL_INVALID_ARGUMENT;
    }
    memset(storage, 0, capacity * sizeof(*storage));
    graph->nodes = storage;
    graph->count = 0u;
    graph->capacity = capacity;
    graph->generation = 1u;
    graph->sealed = 0;
    graph->has_pending = 0;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_add_constant(pl_pfl_graph *graph, uint64_t id,
                                  const pl_pfl_value *value, const char *unit) {
    pl_pfl_node *node;
    pl_pfl_status status;
    const char *safe_unit = unit == NULL ? "" : unit;
    if (!value_valid(value) || !valid_unit(safe_unit)) return PL_PFL_INVALID_ARGUMENT;
    if (value->kind == PL_PFL_VALUE_BOOL && safe_unit[0] != '\0')
        return PL_PFL_UNIT_MISMATCH;
    status = prepare_node(graph, id, &node);
    if (status != PL_PFL_OK) return status;
    node->kind = PL_PFL_NODE_CONSTANT;
    node->value = *value;
    if (safe_unit[0] != '\0') {
        (void)memcpy(node->unit, safe_unit, strlen(safe_unit) + 1u);
    }
    ++graph->count;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_add_measurement(pl_pfl_graph *graph, uint64_t id,
                                     const pl_trace_record *record) {
    pl_pfl_node *node;
    pl_pfl_status status;
    if (record == NULL || pl_trace_validate(record) != 0)
        return PL_PFL_INVALID_ARGUMENT;
    status = prepare_node(graph, id, &node);
    if (status != PL_PFL_OK) return status;
    node->kind = PL_PFL_NODE_MEASUREMENT;
    node->value.kind = PL_PFL_VALUE_NUMBER;
    node->value.as.number = record->value;
    (void)memcpy(node->unit, record->unit, sizeof(node->unit));
    node->provenance = *record;
    node->has_provenance = 1;
    ++graph->count;
    return PL_PFL_OK;
}

static pl_pfl_status validate_expression(const pl_pfl_node *left,
                                         const pl_pfl_node *right,
                                         pl_pfl_operation operation,
                                         size_t *input_count,
                                         pl_pfl_value_kind *output_kind,
                                         char output_unit[PL_PFL_UNIT_MAX]) {
    const int unary = operation == PL_PFL_OP_NOT;
    if (left == NULL || input_count == NULL || output_kind == NULL ||
        output_unit == NULL) {
        return PL_PFL_INVALID_ARGUMENT;
    }
    output_unit[0] = '\0';
    *input_count = unary ? 1u : 2u;

    if (unary) {
        if (right != NULL || left->value.kind != PL_PFL_VALUE_BOOL)
            return PL_PFL_TYPE_MISMATCH;
        *output_kind = PL_PFL_VALUE_BOOL;
        return PL_PFL_OK;
    }
    if (right == NULL) return PL_PFL_NODE_NOT_FOUND;

    switch (operation) {
    case PL_PFL_OP_ADD:
    case PL_PFL_OP_SUBTRACT:
        if (left->value.kind != PL_PFL_VALUE_NUMBER ||
            right->value.kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        if (strcmp(left->unit, right->unit) != 0) return PL_PFL_UNIT_MISMATCH;
        (void)memcpy(output_unit, left->unit, sizeof(left->unit));
        *output_kind = PL_PFL_VALUE_NUMBER;
        return PL_PFL_OK;
    case PL_PFL_OP_MULTIPLY:
        if (left->value.kind != PL_PFL_VALUE_NUMBER ||
            right->value.kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        if (left->unit[0] == '\0') {
            (void)memcpy(output_unit, right->unit, sizeof(right->unit));
        } else if (right->unit[0] == '\0') {
            (void)memcpy(output_unit, left->unit, sizeof(left->unit));
        } else {
            return PL_PFL_UNIT_MISMATCH;
        }
        *output_kind = PL_PFL_VALUE_NUMBER;
        return PL_PFL_OK;
    case PL_PFL_OP_DIVIDE:
        if (left->value.kind != PL_PFL_VALUE_NUMBER ||
            right->value.kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        if (right->unit[0] == '\0') {
            (void)memcpy(output_unit, left->unit, sizeof(left->unit));
        } else if (strcmp(left->unit, right->unit) == 0) {
            output_unit[0] = '\0';
        } else {
            return PL_PFL_UNIT_MISMATCH;
        }
        *output_kind = PL_PFL_VALUE_NUMBER;
        return PL_PFL_OK;
    case PL_PFL_OP_GREATER:
    case PL_PFL_OP_GREATER_EQUAL:
    case PL_PFL_OP_LESS:
    case PL_PFL_OP_LESS_EQUAL:
        if (left->value.kind != PL_PFL_VALUE_NUMBER ||
            right->value.kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        if (strcmp(left->unit, right->unit) != 0) return PL_PFL_UNIT_MISMATCH;
        *output_kind = PL_PFL_VALUE_BOOL;
        return PL_PFL_OK;
    case PL_PFL_OP_EQUAL:
        if (left->value.kind != right->value.kind)
            return PL_PFL_TYPE_MISMATCH;
        if (left->value.kind == PL_PFL_VALUE_NUMBER &&
            strcmp(left->unit, right->unit) != 0)
            return PL_PFL_UNIT_MISMATCH;
        *output_kind = PL_PFL_VALUE_BOOL;
        return PL_PFL_OK;
    case PL_PFL_OP_AND:
    case PL_PFL_OP_OR:
        if (left->value.kind != PL_PFL_VALUE_BOOL ||
            right->value.kind != PL_PFL_VALUE_BOOL)
            return PL_PFL_TYPE_MISMATCH;
        *output_kind = PL_PFL_VALUE_BOOL;
        return PL_PFL_OK;
    default:
        return PL_PFL_INVALID_ARGUMENT;
    }
}

pl_pfl_status pl_pfl_add_expression(pl_pfl_graph *graph, uint64_t id,
                                    pl_pfl_operation operation,
                                    uint64_t input_a, uint64_t input_b) {
    pl_pfl_node *node;
    size_t left_index;
    size_t right_index = SIZE_MAX;
    size_t input_count = 0u;
    pl_pfl_value_kind output_kind;
    char output_unit[PL_PFL_UNIT_MAX];
    pl_pfl_status status;

    if (graph == NULL || graph->nodes == NULL || graph->sealed || id == 0u)
        return graph != NULL && graph->sealed
            ? PL_PFL_GRAPH_SEALED : PL_PFL_INVALID_ARGUMENT;
    left_index = find_node_index(graph, input_a);
    if (left_index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;

    if (operation == PL_PFL_OP_NOT) {
        if (input_b != 0u) return PL_PFL_INVALID_ARGUMENT;
    } else {
        right_index = find_node_index(graph, input_b);
        if (right_index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    }

    status = validate_expression(
        &graph->nodes[left_index],
        right_index == SIZE_MAX ? NULL : &graph->nodes[right_index],
        operation, &input_count, &output_kind, output_unit
    );
    if (status != PL_PFL_OK) return status;
    status = prepare_node(graph, id, &node);
    if (status != PL_PFL_OK) return status;

    node->kind = PL_PFL_NODE_EXPRESSION;
    node->operation = operation;
    node->input_count = input_count;
    node->inputs[0] = input_a;
    if (input_count == 2u) node->inputs[1] = input_b;
    node->value.kind = output_kind;
    if (output_unit[0] != '\0') {
        (void)memcpy(node->unit, output_unit, sizeof(node->unit));
    }
    node->evaluated = 0;
    node->generation = 0u;
    ++graph->count;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_update_measurement(pl_pfl_graph *graph, uint64_t id,
                                        const pl_trace_record *record) {
    size_t index;
    pl_pfl_node *node;
    if (graph == NULL || graph->nodes == NULL || record == NULL ||
        pl_trace_validate(record) != 0) {
        return PL_PFL_INVALID_ARGUMENT;
    }
    index = find_node_index(graph, id);
    if (index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    node = &graph->nodes[index];
    if (node->kind != PL_PFL_NODE_MEASUREMENT) return PL_PFL_TYPE_MISMATCH;
    if (strcmp(node->provenance.metric_key, record->metric_key) != 0 ||
        strcmp(node->provenance.unit, record->unit) != 0 ||
        strcmp(node->provenance.context_key, record->context_key) != 0) {
        return PL_PFL_PROVENANCE_MISMATCH;
    }
    node->pending_value.kind = PL_PFL_VALUE_NUMBER;
    node->pending_value.as.number = record->value;
    node->pending_provenance = *record;
    node->has_pending = 1;
    graph->has_pending = 1;
    return PL_PFL_OK;
}

static size_t find_staged_index(const pl_pfl_graph *graph, uint64_t id) {
    return find_node_index(graph, id);
}

static pl_pfl_status evaluate_operation(pl_pfl_operation operation,
                                        const pl_pfl_value *left,
                                        const pl_pfl_value *right,
                                        pl_pfl_value *output) {
    double number = 0.0;
    if (left == NULL || output == NULL) return PL_PFL_INVALID_ARGUMENT;
    memset(output, 0, sizeof(*output));
    switch (operation) {
    case PL_PFL_OP_ADD:
    case PL_PFL_OP_SUBTRACT:
    case PL_PFL_OP_MULTIPLY:
    case PL_PFL_OP_DIVIDE:
        if (right == NULL || left->kind != PL_PFL_VALUE_NUMBER ||
            right->kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        if (operation == PL_PFL_OP_ADD) number = left->as.number + right->as.number;
        else if (operation == PL_PFL_OP_SUBTRACT) number = left->as.number - right->as.number;
        else if (operation == PL_PFL_OP_MULTIPLY) number = left->as.number * right->as.number;
        else {
            if (right->as.number == 0.0) return PL_PFL_DIVISION_BY_ZERO;
            number = left->as.number / right->as.number;
        }
        if (!isfinite(number)) return PL_PFL_NONFINITE_RESULT;
        output->kind = PL_PFL_VALUE_NUMBER;
        output->as.number = number;
        return PL_PFL_OK;
    case PL_PFL_OP_GREATER:
    case PL_PFL_OP_GREATER_EQUAL:
    case PL_PFL_OP_LESS:
    case PL_PFL_OP_LESS_EQUAL:
        if (right == NULL || left->kind != PL_PFL_VALUE_NUMBER ||
            right->kind != PL_PFL_VALUE_NUMBER)
            return PL_PFL_TYPE_MISMATCH;
        output->kind = PL_PFL_VALUE_BOOL;
        if (operation == PL_PFL_OP_GREATER)
            output->as.boolean = left->as.number > right->as.number;
        else if (operation == PL_PFL_OP_GREATER_EQUAL)
            output->as.boolean = left->as.number >= right->as.number;
        else if (operation == PL_PFL_OP_LESS)
            output->as.boolean = left->as.number < right->as.number;
        else output->as.boolean = left->as.number <= right->as.number;
        return PL_PFL_OK;
    case PL_PFL_OP_EQUAL:
        if (right == NULL || left->kind != right->kind)
            return PL_PFL_TYPE_MISMATCH;
        output->kind = PL_PFL_VALUE_BOOL;
        output->as.boolean = left->kind == PL_PFL_VALUE_NUMBER
            ? left->as.number == right->as.number
            : left->as.boolean == right->as.boolean;
        return PL_PFL_OK;
    case PL_PFL_OP_AND:
    case PL_PFL_OP_OR:
        if (right == NULL || left->kind != PL_PFL_VALUE_BOOL ||
            right->kind != PL_PFL_VALUE_BOOL)
            return PL_PFL_TYPE_MISMATCH;
        output->kind = PL_PFL_VALUE_BOOL;
        output->as.boolean = operation == PL_PFL_OP_AND
            ? (left->as.boolean && right->as.boolean)
            : (left->as.boolean || right->as.boolean);
        return PL_PFL_OK;
    case PL_PFL_OP_NOT:
        if (left->kind != PL_PFL_VALUE_BOOL)
            return PL_PFL_TYPE_MISMATCH;
        output->kind = PL_PFL_VALUE_BOOL;
        output->as.boolean = !left->as.boolean;
        return PL_PFL_OK;
    default:
        return PL_PFL_INVALID_ARGUMENT;
    }
}

pl_pfl_status pl_pfl_evaluate(pl_pfl_graph *graph) {
    pl_pfl_value staged_values[PL_PFL_MAX_NODES];
    uint64_t staged_generations[PL_PFL_MAX_NODES];
    uint64_t staged_input_generations[PL_PFL_MAX_NODES][PL_PFL_MAX_INPUTS];
    unsigned char changed[PL_PFL_MAX_NODES];
    uint64_t next_generation;
    size_t index;

    if (graph == NULL || graph->nodes == NULL || graph->count == 0u ||
        graph->count > graph->capacity || graph->count > PL_PFL_MAX_NODES) {
        return PL_PFL_INVALID_ARGUMENT;
    }
    graph->sealed = 1;
    next_generation = graph->generation;
    if (graph->has_pending) {
        if (graph->generation == UINT64_MAX) return PL_PFL_GENERATION_OVERFLOW;
        next_generation = graph->generation + 1u;
    }
    memset(changed, 0, sizeof(changed));

    for (index = 0u; index < graph->count; ++index) {
        const pl_pfl_node *node = &graph->nodes[index];
        staged_values[index] = node->value;
        staged_generations[index] = node->generation;
        staged_input_generations[index][0] = node->input_generations[0];
        staged_input_generations[index][1] = node->input_generations[1];

        if (node->kind == PL_PFL_NODE_MEASUREMENT && node->has_pending) {
            staged_values[index] = node->pending_value;
            staged_generations[index] = next_generation;
            changed[index] = 1u;
        } else if (node->kind == PL_PFL_NODE_EXPRESSION) {
            size_t left_index;
            size_t right_index = SIZE_MAX;
            int inputs_changed;
            pl_pfl_value output;
            pl_pfl_status status;

            left_index = find_staged_index(graph, node->inputs[0]);
            if (left_index == SIZE_MAX || left_index >= index)
                return PL_PFL_INVALID_ARGUMENT;
            if (node->input_count == 2u) {
                right_index = find_staged_index(graph, node->inputs[1]);
                if (right_index == SIZE_MAX || right_index >= index)
                    return PL_PFL_INVALID_ARGUMENT;
            }
            inputs_changed = !node->evaluated ||
                node->input_generations[0] != staged_generations[left_index] ||
                (node->input_count == 2u &&
                 node->input_generations[1] != staged_generations[right_index]);
            if (inputs_changed) {
                status = evaluate_operation(
                    node->operation,
                    &staged_values[left_index],
                    right_index == SIZE_MAX ? NULL : &staged_values[right_index],
                    &output
                );
                if (status != PL_PFL_OK) return status;
                staged_values[index] = output;
                staged_generations[index] = next_generation;
                staged_input_generations[index][0] = staged_generations[left_index];
                if (node->input_count == 2u)
                    staged_input_generations[index][1] = staged_generations[right_index];
                changed[index] = 1u;
            }
        }
    }

    for (index = 0u; index < graph->count; ++index) {
        pl_pfl_node *node = &graph->nodes[index];
        if (node->kind == PL_PFL_NODE_MEASUREMENT && node->has_pending) {
            node->value = staged_values[index];
            node->generation = staged_generations[index];
            node->provenance = node->pending_provenance;
            node->has_pending = 0;
        } else if (node->kind == PL_PFL_NODE_EXPRESSION && changed[index] != 0u) {
            node->value = staged_values[index];
            node->generation = staged_generations[index];
            node->input_generations[0] = staged_input_generations[index][0];
            node->input_generations[1] = staged_input_generations[index][1];
            node->evaluated = 1;
        }
    }
    if (graph->has_pending) graph->generation = next_generation;
    graph->has_pending = 0;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_read(const pl_pfl_graph *graph, uint64_t id,
                          pl_pfl_value *value, uint64_t *generation,
                          pl_trace_record *provenance, int *has_provenance) {
    size_t index;
    const pl_pfl_node *node;
    if (graph == NULL || value == NULL) return PL_PFL_INVALID_ARGUMENT;
    index = find_node_index(graph, id);
    if (index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    node = &graph->nodes[index];
    if (!node->evaluated) return PL_PFL_NOT_READY;
    *value = node->value;
    if (generation != NULL) *generation = node->generation;
    if (has_provenance != NULL) *has_provenance = node->has_provenance;
    if (provenance != NULL) {
        if (node->has_provenance) *provenance = node->provenance;
        else memset(provenance, 0, sizeof(*provenance));
    }
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_explain(const pl_pfl_graph *graph, uint64_t target_id,
                             uint64_t *node_ids, size_t capacity,
                             size_t *written) {
    unsigned char required[PL_PFL_MAX_NODES];
    size_t target_index;
    size_t count = 0u;
    size_t index;
    if (graph == NULL || written == NULL || graph->nodes == NULL ||
        graph->count > PL_PFL_MAX_NODES) return PL_PFL_INVALID_ARGUMENT;
    target_index = find_node_index(graph, target_id);
    if (target_index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    memset(required, 0, sizeof(required));
    required[target_index] = 1u;
    for (index = graph->count; index > 0u; --index) {
        const size_t current = index - 1u;
        const pl_pfl_node *node = &graph->nodes[current];
        size_t input;
        if (required[current] == 0u) continue;
        for (input = 0u; input < node->input_count; ++input) {
            const size_t input_index = find_node_index(graph, node->inputs[input]);
            if (input_index == SIZE_MAX || input_index >= current)
                return PL_PFL_INVALID_ARGUMENT;
            required[input_index] = 1u;
        }
    }
    for (index = 0u; index < graph->count; ++index) {
        if (required[index] != 0u) ++count;
    }
    *written = count;
    if (capacity < count || (count != 0u && node_ids == NULL))
        return PL_PFL_BUFFER_TOO_SMALL;
    count = 0u;
    for (index = 0u; index < graph->count; ++index) {
        if (required[index] != 0u) node_ids[count++] = graph->nodes[index].id;
    }
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_dependents(const pl_pfl_graph *graph, uint64_t source_id,
                                uint64_t *node_ids, size_t capacity,
                                size_t *written) {
    unsigned char affected[PL_PFL_MAX_NODES];
    size_t source_index;
    size_t count = 0u;
    size_t index;
    if (graph == NULL || written == NULL || graph->nodes == NULL ||
        graph->count > PL_PFL_MAX_NODES) return PL_PFL_INVALID_ARGUMENT;
    source_index = find_node_index(graph, source_id);
    if (source_index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    memset(affected, 0, sizeof(affected));
    affected[source_index] = 1u;
    for (index = source_index + 1u; index < graph->count; ++index) {
        const pl_pfl_node *node = &graph->nodes[index];
        size_t input;
        for (input = 0u; input < node->input_count; ++input) {
            const size_t input_index = find_node_index(graph, node->inputs[input]);
            if (input_index == SIZE_MAX || input_index >= index)
                return PL_PFL_INVALID_ARGUMENT;
            if (affected[input_index] != 0u) {
                affected[index] = 1u;
                break;
            }
        }
    }
    for (index = 0u; index < graph->count; ++index) {
        if (index != source_index && affected[index] != 0u) ++count;
    }
    *written = count;
    if (capacity < count || (count != 0u && node_ids == NULL))
        return PL_PFL_BUFFER_TOO_SMALL;
    count = 0u;
    for (index = 0u; index < graph->count; ++index) {
        if (index != source_index && affected[index] != 0u)
            node_ids[count++] = graph->nodes[index].id;
    }
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_plan_layers(const pl_pfl_graph *graph,
                                 pl_pfl_plan_entry *entries, size_t capacity,
                                 size_t *written, size_t *layer_count) {
    size_t layers[PL_PFL_MAX_NODES];
    size_t maximum_layer = 0u;
    size_t index;
    if (graph == NULL || written == NULL || layer_count == NULL ||
        graph->nodes == NULL || graph->count > PL_PFL_MAX_NODES)
        return PL_PFL_INVALID_ARGUMENT;
    *written = graph->count;
    *layer_count = 0u;
    if (capacity < graph->count || (graph->count != 0u && entries == NULL))
        return PL_PFL_BUFFER_TOO_SMALL;

    for (index = 0u; index < graph->count; ++index) {
        const pl_pfl_node *node = &graph->nodes[index];
        size_t layer = 0u;
        size_t input;
        for (input = 0u; input < node->input_count; ++input) {
            const size_t input_index = find_node_index(graph, node->inputs[input]);
            if (input_index == SIZE_MAX || input_index >= index)
                return PL_PFL_INVALID_ARGUMENT;
            if (layers[input_index] + 1u > layer)
                layer = layers[input_index] + 1u;
        }
        layers[index] = layer;
        if (layer > maximum_layer) maximum_layer = layer;
        entries[index].node_id = node->id;
        entries[index].layer = layer;
        entries[index].kind = node->kind;
    }
    *layer_count = graph->count == 0u ? 0u : maximum_layer + 1u;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_watch_open(const pl_pfl_graph *graph, uint64_t node_id,
                                pl_pfl_watch *watch) {
    size_t index;
    if (graph == NULL || watch == NULL || !graph->sealed)
        return PL_PFL_INVALID_ARGUMENT;
    index = find_node_index(graph, node_id);
    if (index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    if (!graph->nodes[index].evaluated) return PL_PFL_NOT_READY;
    watch->node_id = node_id;
    watch->observed_generation = graph->nodes[index].generation;
    watch->active = 1;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_watch_read(const pl_pfl_graph *graph, pl_pfl_watch *watch,
                                pl_pfl_value *value, uint64_t *generation,
                                int *changed) {
    size_t index;
    const pl_pfl_node *node;
    int generation_changed;
    if (graph == NULL || watch == NULL || value == NULL ||
        !watch->active) return PL_PFL_INVALID_ARGUMENT;
    index = find_node_index(graph, watch->node_id);
    if (index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    node = &graph->nodes[index];
    if (!node->evaluated) return PL_PFL_NOT_READY;
    generation_changed = node->generation != watch->observed_generation;
    *value = node->value;
    if (generation != NULL) *generation = node->generation;
    if (changed != NULL) *changed = generation_changed;
    if (generation_changed) watch->observed_generation = node->generation;
    return PL_PFL_OK;
}

pl_pfl_status pl_pfl_require_true(const pl_pfl_graph *graph, uint64_t node_id) {
    size_t index;
    const pl_pfl_node *node;
    if (graph == NULL) return PL_PFL_INVALID_ARGUMENT;
    index = find_node_index(graph, node_id);
    if (index == SIZE_MAX) return PL_PFL_NODE_NOT_FOUND;
    node = &graph->nodes[index];
    if (!node->evaluated) return PL_PFL_NOT_READY;
    if (node->value.kind != PL_PFL_VALUE_BOOL) return PL_PFL_TYPE_MISMATCH;
    return node->value.as.boolean ? PL_PFL_OK : PL_PFL_INVARIANT_FAILED;
}

const char *pl_pfl_status_name(pl_pfl_status status) {
    switch (status) {
    case PL_PFL_OK: return "ok";
    case PL_PFL_INVALID_ARGUMENT: return "invalid-argument";
    case PL_PFL_LIMIT_EXCEEDED: return "limit-exceeded";
    case PL_PFL_DUPLICATE_ID: return "duplicate-id";
    case PL_PFL_NODE_NOT_FOUND: return "node-not-found";
    case PL_PFL_TYPE_MISMATCH: return "type-mismatch";
    case PL_PFL_UNIT_MISMATCH: return "unit-mismatch";
    case PL_PFL_GRAPH_SEALED: return "graph-sealed";
    case PL_PFL_NOT_READY: return "not-ready";
    case PL_PFL_DIVISION_BY_ZERO: return "division-by-zero";
    case PL_PFL_NONFINITE_RESULT: return "nonfinite-result";
    case PL_PFL_GENERATION_OVERFLOW: return "generation-overflow";
    case PL_PFL_INVARIANT_FAILED: return "invariant-failed";
    case PL_PFL_BUFFER_TOO_SMALL: return "buffer-too-small";
    case PL_PFL_PROVENANCE_MISMATCH: return "provenance-mismatch";
    default: return "unknown";
    }
}
